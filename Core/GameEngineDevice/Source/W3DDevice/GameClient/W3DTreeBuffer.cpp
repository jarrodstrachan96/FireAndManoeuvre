/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// FILE: W3DTreeBuffer.cpp ////////////////////////////////////////////////
//-----------------------------------------------------------------------------
//
//                       Westwood Studios Pacific.
//
//                       Confidential Information
//                Copyright (C) 2001 - All Rights Reserved
//
//-----------------------------------------------------------------------------
//
// Project:   RTS3
//
// File name: W3DTreeBuffer.cpp
//
// Created:   John Ahlquist, May 2001
//
// Desc:      Draw buffer to handle all the trees in a scene.
//
//-----------------------------------------------------------------------------

// ------------------------------------------------------------------------------------------------
/** Topple options */
// ------------------------------------------------------------------------------------------------
enum
{
	W3D_TOPPLE_OPTIONS_NONE			 = 0x00000000,
	W3D_TOPPLE_OPTIONS_NO_BOUNCE = 0x00000001,  ///< do not bounce when hit the ground
	W3D_TOPPLE_OPTIONS_NO_FX		 = 0x00000002	///< do not play any FX when hit the ground
};
//-----------------------------------------------------------------------------
//         Includes
//-----------------------------------------------------------------------------

#include "W3DDevice/GameClient/W3DTreeBuffer.h"

#include <WW3D2/assetmgr.h>
#include <WW3D2/texture.h>
#include <WW3D2/hlod.h>
#include "Common/FramePacer.h"
#include "Common/GameUtility.h"
#include "Common/MapReaderWriterInfo.h"
#include "Common/FileSystem.h"
#include "Common/file.h"
#include "Common/PerfTimer.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameLogic/ScriptEngine.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"
#include "GameClient/ClientRandomValue.h"
#include "GameClient/FXList.h"
#include "W3DDevice/GameClient/TerrainTex.h"
#include "W3DDevice/GameClient/HeightMap.h"
#include "W3DDevice/GameClient/W3DDynamicLight.h"
#include "W3DDevice/GameClient/Module/W3DTreeDraw.h"
#include "W3DDevice/GameClient/W3DShaderManager.h"
#include "W3DDevice/GameClient/W3DShadow.h"
#include "W3DDevice/GameClient/W3DShroud.h"
#include "W3DDevice/GameClient/W3DProjectedShadow.h"
#include "WW3D2/camera.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/Renderer.h"
#include "WW3D2/dx8renderer.h"
#include "WW3D2/matinfo.h"
#include "WW3D2/mesh.h"
#include "WW3D2/meshmdl.h"
#include "d3dx8tex.h"
#include "Common/GlobalData.h"
#include "Common/GraphicsStrength.h"
#include "GraphicsDriver/FamLogs.h"
#include "GraphicsDriver/PostFX.h"
#include "GraphicsDriver/FamLeaves.h"
#include "W3DDevice/GameClient/W3DEnvironment.h"
#include "W3DDevice/GameClient/W3DFireSources.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
// Fire & Manoeuvre: explosions waiting to push the trees (consumed by the next main draw).
struct FamTreeBlast { Real x, y, reach; };
std::vector<FamTreeBlast> s_famTreeBlasts;

// GeneralsX @feature Jarrod Strachan 24/12/2026 New trees with trunks, branches and leaves of their own
// kind stand in for the game's flat pictures (rendering only; see FamLeaves.h). One per tree type;
// where their pictures stand in the trees' texture, in pixels (-1: no need of it, or no room).
namespace FamLeaves = GeneralsX::Graphics::FamLeaves;
std::vector<FamLeaves::Crown> s_famCrowns;
ICoord2D s_famSheet[FamLeaves::kSheets] = { { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } };
Vector3 s_famLookDrawn(0.0f, 0.0f, 0.0f);   // where the camera looked when the leaves were placed
const UnsignedInt FAM_TREE_ALPHAREF = 0x60; // what the alpha test asks for
const Int FAM_MAX_CARDS = 12000;            // sprays in view at once; more trees than that get fewer each
const Int FAM_MAX_SOLID = 80000;            // the same of the corners of trunks and branches

Bool famFullerTrees() { return TheGlobalData && TheGlobalData->isFullerTrees(); }
std::string famTreeNames(const W3DTreeDrawModuleData *data) { return std::string(data->m_modelName.str()) + " " + data->m_textureName.str(); }
Real famFullness() { return TheGlobalData->m_graphicsStrength[GraphicsStrength::FULLER_TREES] / 100.0f; }

// trees.log: each kind of tree on the last map and what was grown on it (names on this machine only).
void famLogTree(FILE *file, const char *model, const char *texture, const FamLeaves::Crown &crown, FamLeaves::Kind asked)
{
	if (!file)
		return;
	fprintf(file, "%-20s %-24s %-9s leaves %3d%% of the picture, %2d sprays, %2d limbs, crown %.1f x %.1f x %.1f\n", model, texture,
		crown.limbs.empty() ? (asked == FamLeaves::Kind::Keep ? "kept" : "no leaves") : FamLeaves::kindName(crown.kind),
		(Int)(crown.leafShare * 100.0f + 0.5f), (Int)crown.cards.size(), (Int)crown.limbs.size(), crown.radius[0] * 2.0f, crown.radius[1] * 2.0f, crown.radius[2] * 2.0f);
}
}

void W3DTreeBuffer::addBlast(Real x, Real y, Real reach)
{
	if (!TheGlobalData || !(TheGlobalData->isWindSway() || TheGlobalData->isLivingFoliage()) || s_famTreeBlasts.size() >= 32u)
		return;
	s_famTreeBlasts.push_back({ x, y, reach });
}


// If TEST_AND_BLEND is defined, it will do an alpha test and blend.  Otherwise just alpha test. jba. [5/30/2003]
#define dontTEST_AND_BLEND 1

#define USE_STATIC 1

#define END_OF_PARTITION (-1)

#define DELETED_TREE_TYPE (-2)

/******************************************************************************
						W3DTreeTextureClass
******************************************************************************/
//-----------------------------------------------------------------------------
//         Public Functions
//-----------------------------------------------------------------------------

//=============================================================================
// W3DTreeBuffer::W3DTreeTextureClass::W3DTreeTextureClass
//=============================================================================
/** Constructor. Calls parent constructor to create a 16 bit per pixel D3D
texture of the desired height and mip level. */
//=============================================================================
W3DTreeBuffer::W3DTreeTextureClass::W3DTreeTextureClass(unsigned width, unsigned height) :
	TextureClass(width, height,
		WW3D_FORMAT_A8R8G8B8, MIP_LEVELS_ALL )
{
}

//=============================================================================
// W3DTreeBuffer::W3DTreeTextureClass::update
//=============================================================================
/** Sets the tile bitmap data into the texture.  The tiles are placed with 4
	pixel borders around them, so that when the tiles are scaled and bilinearly
	interpolated, you don't get seams between the tiles.  */
//=============================================================================
int W3DTreeBuffer::W3DTreeTextureClass::update(W3DTreeBuffer *buffer)
{

	//Set to clamp.
	Get_Filter().Set_U_Addr_Mode(TextureFilterClass::TEXTURE_ADDRESS_CLAMP);
	Get_Filter().Set_V_Addr_Mode(TextureFilterClass::TEXTURE_ADDRESS_CLAMP);

	IDirect3DSurface8 *surface_level;
	D3DSURFACE_DESC surface_desc;
	D3DLOCKED_RECT locked_rect;
	DX8_ErrorCode(Peek_D3D_Texture()->GetSurfaceLevel(0, &surface_level));
	DX8_ErrorCode(surface_level->GetDesc(&surface_desc));

	DX8_ErrorCode(surface_level->LockRect(&locked_rect, nullptr, 0));

	Int tilePixelExtent = TILE_PIXEL_EXTENT;
//	Int numRows = surface_desc.Height/(tilePixelExtent+TILE_OFFSET);
#ifdef RTS_DEBUG
	//DASSERT_MSG(tilesPerRow*numRows >= htMap->m_numBitmapTiles,Debug::Format ("Too many tiles."));
	//DEBUG_ASSERTCRASH((Int)surface_desc.Width >= tilePixelExtent*tilesPerRow, ("Bitmap too small."));
#endif
	if (surface_desc.Format == D3DFMT_A8R8G8B8) {
		Int tileNdx;
		Int pixelBytes = 4;
#if 0 // Fill unused texture for debug display.
		UnsignedInt cellX, cellY;
		for (cellX = 0; cellX < surface_desc.Width; cellX++) {
			for (cellY = 0; cellY < surface_desc.Height; cellY++) {
				UnsignedByte *pBGR = ((UnsignedByte *)locked_rect.pBits)+(cellY*surface_desc.Width+cellX)*pixelBytes;
				//*((Short*)pBGR) =  0x8000 + (((255-2*cellY)>>3)<<10) + ((4*cellX)>>4);
				*((Int*)pBGR) =  0xFF000000 | ( (((255-cellY))<<16) + ((cellX)) );

			}
		}
#endif
		for (tileNdx=0; tileNdx < buffer->getNumTiles(); tileNdx++) {
			TileData *pTile = buffer->getSourceTile(tileNdx);
			if (!pTile) continue;
			ICoord2D position = pTile->m_tileLocationInTexture;
			if (position.x<0) {
				continue;
			}
			Int i,j;
			for (j=0; j<tilePixelExtent; j++) {
				UnsignedByte *pBGR = pTile->getRGBDataForWidth(tilePixelExtent);
				pBGR += (tilePixelExtent-(1+j))*TILE_BYTES_PER_PIXEL*tilePixelExtent; // invert to match.
				Int row = position.y+j;
				UnsignedByte *pBGRA = ((UnsignedByte*)locked_rect.pBits) +
							(row)*surface_desc.Width*pixelBytes;

				Int column = position.x;
				pBGRA += column*pixelBytes;
				for (i=0; i<tilePixelExtent; i++) {
					// 15 bit color *((Short*)pBGRA) = 0x8000 + ((pBGR[2]>>3)<<10) + ((pBGR[1]>>3)<<5) + (pBGR[0]>>3);
					*((Int *)pBGRA) = (pBGR[3]<<24) + (pBGR[2]<<16) + (pBGR[1]<<8) + (pBGR[0]);
					pBGRA +=pixelBytes;
					pBGR +=TILE_BYTES_PER_PIXEL;
				}
			}
		}

	}
	if (surface_desc.Format == D3DFMT_A8R8G8B8) {
		buffer->famGrowCrowns((UnsignedByte *)locked_rect.pBits, locked_rect.Pitch, surface_desc.Width, surface_desc.Height);
	}
	DX8_ErrorCode(surface_level->UnlockRect());
	surface_level->Release();
	DX8_ErrorCode(D3DXFilterTexture(Peek_D3D_Texture(), nullptr, (UINT)0, D3DX_FILTER_BOX));
	buffer->famKeepCoverage(this);
	if (WW3D::Get_Texture_Reduction()) {
		DX8_ErrorCode(Peek_D3D_Texture()->SetLOD((DWORD)WW3D::Get_Texture_Reduction()));
	}
	return(surface_desc.Height);
}


//=============================================================================
// W3DTreeBuffer::W3DTreeTextureClass::setLOD
//=============================================================================
/** Sets the lod of the texture to be loaded into the video card.  */
//=============================================================================
void W3DTreeBuffer::W3DTreeTextureClass::setLOD(Int LOD) const
{
	if (Peek_D3D_Texture()) {
		DX8_ErrorCode(Peek_D3D_Texture()->SetLOD((DWORD)LOD));
	}
}
//=============================================================================
// W3DTreeBuffer::W3DTreeTextureClass::Apply
//=============================================================================
/** Sets the texture as the current D3D texture, and does some custom setup
(standard D3D setup, but beyond the scope of W3D).  */
//=============================================================================
void W3DTreeBuffer::W3DTreeTextureClass::Apply(unsigned int stage)
{
	// Do the base apply.
	TextureClass::Apply(stage);
}
//-----------------------------------------------------------------------------
//         Private Data
//-----------------------------------------------------------------------------

#ifdef TEST_AND_BLEND
// A W3D shader that does alpha, texturing, tests zbuffer, doesn't update zbuffer.
#define SC_ALPHA_DETAIL ( SHADE_CNST(ShaderClass::PASS_LEQUAL, ShaderClass::DEPTH_WRITE_ENABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_SRC_ALPHA, \
	ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE, ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, \
	ShaderClass::ALPHATEST_ENABLE, ShaderClass::CULL_MODE_ENABLE, \
	ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE) )

#define SC_ALPHA_DETAIL_2X ( SHADE_CNST(ShaderClass::PASS_LEQUAL, ShaderClass::DEPTH_WRITE_ENABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_SRC_ALPHA, \
	ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE2X, ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, \
	ShaderClass::ALPHATEST_ENABLE, ShaderClass::CULL_MODE_ENABLE, \
	ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE) )

#else
#define SC_ALPHA_DETAIL ( SHADE_CNST(ShaderClass::PASS_LEQUAL, ShaderClass::DEPTH_WRITE_ENABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_ONE, \
	ShaderClass::DSTBLEND_ZERO, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE, ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, \
	ShaderClass::ALPHATEST_ENABLE, ShaderClass::CULL_MODE_DISABLE, \
	ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE) )

#define SC_ALPHA_DETAIL_2X ( SHADE_CNST(ShaderClass::PASS_LEQUAL, ShaderClass::DEPTH_WRITE_ENABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_ONE, \
	ShaderClass::DSTBLEND_ZERO, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE2X, ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, \
	ShaderClass::ALPHATEST_ENABLE, ShaderClass::CULL_MODE_ENABLE, \
	ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE) )
#endif
static ShaderClass detailAlphaShader(SC_ALPHA_DETAIL);
static ShaderClass detailAlphaShader2X(SC_ALPHA_DETAIL_2X);


/*
#define SC_ALPHA_DETAIL ( SHADE_CNST(ShaderClass::PASS_LEQUAL, ShaderClass::DEPTH_WRITE_ENABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_ONE, \
	ShaderClass::DSTBLEND_ZERO, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE, ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, \
	ShaderClass::ALPHATEST_ENABLE, ShaderClass::CULL_MODE_DISABLE, \
	ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE) )

static ShaderClass detailAlphaShader(SC_ALPHA_DETAIL);
*/

/*
#define SC_ALPHA_DETAIL ( SHADE_CNST(ShaderClass::PASS_LEQUAL, ShaderClass::DEPTH_WRITE_DISABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_SRC_ALPHA, \
	ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE, ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, \
	ShaderClass::ALPHATEST_ENABLE, ShaderClass::CULL_MODE_ENABLE, \
	ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE) )

static ShaderClass detailAlphaShader(SC_ALPHA_DETAIL);
*/

// GeneralsX @feature Olcay Seygan / Ilyas Akin 08/10/2026 Model shadow handover to tree buffer
// The object trees' shadows carry their own colour on the vertex and their shape in the texture's
// alpha, so this one blends rather than tests: an alpha test would cut the soft edge of a frond off
// at whatever the reference happened to be.
#define SC_MODEL_SHADOW ( SHADE_CNST(ShaderClass::PASS_LEQUAL, ShaderClass::DEPTH_WRITE_DISABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_SRC_ALPHA, \
	ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE, ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, \
	ShaderClass::ALPHATEST_DISABLE, ShaderClass::CULL_MODE_DISABLE, \
	ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE) )

static ShaderClass modelShadowShader(SC_MODEL_SHADOW);

// GeneralsX @bugfix fbraz3 13/11/2026 Batched tree silhouette shadow shader and helpers
// Projected tree silhouette shadow pass: blend black by texture alpha, depth-tested against terrain, no Z write.
#define SC_TREE_SHADOW ( SHADE_CNST(ShaderClass::PASS_LEQUAL, ShaderClass::DEPTH_WRITE_DISABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_SRC_ALPHA, \
	ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE, ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, \
	ShaderClass::ALPHATEST_ENABLE, ShaderClass::CULL_MODE_DISABLE, \
	ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE) )

static ShaderClass treeShadowShader(SC_TREE_SHADOW);

#define TREE_SHADOW_ALPHA 90
#define TREE_SHADOW_ALPHAREF 12
#define TREE_SHADOW_LIFT 1.0f
#define TREE_SHADOW_MAX_STRETCH 3.0f

static Bool treeSilhouetteShadows(DWORD treeVertexShader)
{
	return TheGlobalData != nullptr
		&& (TheGlobalData->m_useShadowDecals || TheGlobalData->m_useShadowVolumes)
		&& TheGlobalData->isShadowsForProps()
		&& treeVertexShader != 0
		&& TheW3DShadowManager != nullptr;
}

static Bool treeShadowStretch(Real &stretchX, Real &stretchY)
{
	stretchX = 0.0f;
	stretchY = 0.0f;
	if (TheW3DShadowManager == nullptr) {
		return false;
	}
	Vector3 &sunPos = TheW3DShadowManager->getLightPosWorld(0);
	if (sunPos.Z <= 1.0f) {
		return false;
	}
	stretchX = -sunPos.X / sunPos.Z;
	stretchY = -sunPos.Y / sunPos.Z;
	Real stretchSq = stretchX*stretchX + stretchY*stretchY;
	if (stretchSq > TREE_SHADOW_MAX_STRETCH*TREE_SHADOW_MAX_STRETCH) {
		Real scale = TREE_SHADOW_MAX_STRETCH / sqrtf(stretchSq);
		stretchX *= scale;
		stretchY *= scale;
	}
	return true;
}

// GeneralsX @bugfix fbraz3 13/11/2026 Project a batched tree vertex onto the terrain heightmap for silhouette shadows
static void writeTreeShadowVertex(VertexFormatXYZNDUV1 *dst, const Vector3 &vLoc, Real baseZ,
	Real stretchX, Real stretchY, Bool castsShadow, Real swayType, Real u1, Real v1)
{
	if (!castsShadow) {
		dst->x = vLoc.X;
		dst->y = vLoc.Y;
		dst->z = baseZ - 1000.0f;
		dst->nx = swayType;
		dst->ny = 1.0f;
		dst->nz = baseZ - 1000.0f;
		dst->diffuse = 0;
	} else {
		Real height = vLoc.Z - baseZ;
		if (height < 0.0f) {
			height = 0.0f;
		}
		const Real landX = vLoc.X + height * stretchX;
		const Real landY = vLoc.Y + height * stretchY;
		const Real groundZ = TheTerrainRenderObject != nullptr
			? TheTerrainRenderObject->getHeightMapHeight(landX, landY, nullptr)
			: baseZ;
		const Real shadowZ = groundZ + TREE_SHADOW_LIFT;
		dst->x = landX;
		dst->y = landY;
		dst->z = shadowZ;
		dst->nx = swayType;
		dst->ny = 1.0f;
		dst->nz = shadowZ - height;
		dst->diffuse = (UnsignedInt)TREE_SHADOW_ALPHA << 24;
	}
	dst->u1 = u1;
	dst->v1 = v1;
}
// Fire & Manoeuvre: where a point of a tree's model stands in the world, turned, bent and toppled
// as the tree is (the same as for its own vertices).
static Vector3 famTreePoint(const TTree &tree, const TTreeType &type, const float p[3])
{
	const Real x = p[0] + type.m_offset.X, y = p[1] + type.m_offset.Y;
	Vector3 vLoc;
	vLoc.X = x*tree.scale*tree.cos - y*tree.scale*tree.sin;
	vLoc.Y = y*tree.scale*tree.cos + x*tree.scale*tree.sin;
	vLoc.Z = p[2]*tree.scale + type.m_offset.Z;
	if (tree.m_toppleState != TOPPLE_UPRIGHT) {
		Matrix3D::Transform_Vector(tree.m_mtx, vLoc, &vLoc);
		return vLoc;
	}
	if (tree.pushAside > 0.0f) {
		const Real out = p[2] * tree.pushAside * type.m_data->m_maxOutwardMovement;
		vLoc.X += out * tree.pushAsideCos;
		vLoc.Y += out * tree.pushAsideSin;
	}
	if (tree.blastActive) {
		const Real lean = p[2] * tree.scale * tree.blastLean;
		vLoc.X += lean * tree.blastCos;
		vLoc.Y += lean * tree.blastSin;
	}
	return vLoc + tree.location;
}
//-----------------------------------------------------------------------------
//         Private Functions
//-----------------------------------------------------------------------------

//=============================================================================
// W3DTreeBuffer::cull
//=============================================================================
/** Culls the trees, marking the visible flag.  If a tree becomes visible, it sets
it's sortKey */
//=============================================================================
void W3DTreeBuffer::cull(const CameraClass * camera)
{
	Int curTree;

	// Calculate the vector direction that the camera is looking at.
	const Matrix3D &camera_matrix = camera->Get_Transform();
	float zmod = -1;
	float x = zmod * camera_matrix[0][2] ;
	float y = zmod * camera_matrix[1][2] ;
	float z = zmod * camera_matrix[2][2] ;
	m_cameraLookAtVector.Set(x,y,z);

	const FrustumClass &cameraFrustum = camera->Get_Frustum();
	Real stretchX = 0.0f;
	Real stretchY = 0.0f;
	// GeneralsX @bugfix fbraz3 13/11/2026 Use clamped silhouette shadow stretch reach instead of unclamped volumeShadowCanReachView
	const Bool castsSilhouette = treeSilhouetteShadows(m_dwTreeVertexShader) && treeShadowStretch(stretchX, stretchY);

	for (curTree=0; curTree<m_numTrees; curTree++) {
		Bool doKey = false;	// We calculate the key when a tree becomes visible.
		Bool visible = !camera->Cull_Sphere(m_trees[curTree].bounds);
		if (!visible && castsSilhouette) {
			Int type = m_trees[curTree].treeType;
			if (type >= 0 && type < m_numTreeTypes && (m_treeTypes[type].m_doShadow || (TheGlobalData && TheGlobalData->isShadowsForProps()))) {
				if (shadowCanReachView(cameraFrustum, m_trees[curTree].bounds, m_trees[curTree].location.Z, stretchX, stretchY)) {
					visible = true;
				}
			}
		}
		if (visible != m_trees[curTree].visible) {
			m_trees[curTree].visible=visible;
			m_anythingChanged = true;
			if (visible) {
				doKey = true;
			}
		}
		// Also calculate sort key if a tree is visible, and the view changed setting m_updateAllKeys to true.
		if (doKey || (visible&&m_updateAllKeys)) {
			// The sort key is essentially the distance of location in the direction of the
			// camera look at.
			m_trees[curTree].sortKey = Vector3::Dot_Product(m_trees[curTree].location, m_cameraLookAtVector);
		}
	}
	m_updateAllKeys = false;
}
//=============================================================================
// W3DTreeBuffer::getPartitionBucket
//=============================================================================
/** Returns the bucket index into m_areaPartition for a given location. */
//=============================================================================
Int W3DTreeBuffer::getPartitionBucket(const Coord3D &pos) const
{
	Real x = pos.x;
	Real y = pos.y;
	if (x<m_bounds.lo.x) x = m_bounds.lo.x;
	if (y<m_bounds.lo.y) y = m_bounds.lo.y;
	if (x>m_bounds.hi.x) x = m_bounds.hi.x;
	if (y>m_bounds.hi.y) y = m_bounds.hi.y;
	Int xIndex = REAL_TO_INT_FLOOR ( (x/(m_bounds.hi.x-m_bounds.lo.x)) * (static_cast<float>(PARTITION_WIDTH_HEIGHT)-0.1f) );
	Int yIndex = REAL_TO_INT_FLOOR ( (y/(m_bounds.hi.y-m_bounds.lo.y)) * (static_cast<float>(PARTITION_WIDTH_HEIGHT)-0.1f) );
	DEBUG_ASSERTCRASH(xIndex>=0 && yIndex>=0 && xIndex<PARTITION_WIDTH_HEIGHT && yIndex<PARTITION_WIDTH_HEIGHT, ("Invalid range."));
	return yIndex*PARTITION_WIDTH_HEIGHT + xIndex;
}

//=============================================================================
// W3DTreeBuffer::updateSway
//=============================================================================
void W3DTreeBuffer::updateSway(const BreezeInfo& info)
{
	Int i;
	for	(i=0; i<NUM_SWAY_ENTRIES; i++) {
		Real factor = Cos(i*2.0f*PI/(static_cast<float>(NUM_SWAY_ENTRIES)+1.0f));
		Real angle = info.m_lean + (info.m_intensity  * factor);
		Real S = Sin(angle);
		Real C = Cos(angle);
		m_swayOffsets[i].X = info.m_directionVec.x * S;
		m_swayOffsets[i].Y = info.m_directionVec.y * S;
		m_swayOffsets[i].Z = C - 1.0f;
	}

	Real delta = info.m_randomness * 0.5f;

	for (i=0; i<MAX_SWAY_TYPES; i++) {
		m_curSwayStep[i] = static_cast<float>(NUM_SWAY_ENTRIES) / (Real)info.m_breezePeriod;
		m_curSwayStep[i]	*= GameClientRandomValueReal(1.0f-delta, 1.0f+delta);
		if (m_curSwayStep[i]<0.0f) {
			m_curSwayStep[i] = 0.0f;
		}
		m_curSwayOffset[i] = 0;
		m_curSwayFactor[i] = GameClientRandomValueReal(1.0f-delta, 1.0f+delta);
	}
	m_curSwayVersion = info.m_breezeVersion;
}

#if 0 // sort is not used, and messes up the order jba. [6/6/2003]
//=============================================================================
// W3DTreeBuffer::sort
//=============================================================================
/** Sorts the trees.  Does num_iterations of a bubble sort.  This is good because
it ends immediately if the trees are already sorted (which is most of the time)
and will perform a fixed amount of work each frame until it becomes sorted. */
//=============================================================================
void W3DTreeBuffer::sort(Int numIterations)
{
	// sort in descending order.
	Int iter;
	Bool swap = false;
	for (iter = 0; iter<numIterations; iter++) {
		Int cur = 0;
		// Note - only sorts the visible trees.
		while (cur<m_numTrees-iter && !m_trees[cur].visible) {
			cur++;
		}
		Int i;
		for (i=cur+1; i<m_numTrees-iter; i++) {
			if (m_trees[i].visible) {
				if (m_trees[cur].sortKey > m_trees[i].sortKey) {
					TTree tmp = m_trees[cur];
					m_trees[cur] = m_trees[i];
					m_trees[i] = tmp;
					swap = true;
				}
				cur = i;
			}
		}
		if (!swap) {
			return;
		}
		m_anythingChanged = true;
	}
}
#endif

/********** GDIFileStream2 class ****************************/
class GDIFileStream2 : public InputStream
{
protected:
	File* m_file;
public:
	GDIFileStream2():m_file(nullptr) {};
	GDIFileStream2(File* pFile):m_file(pFile) {};
	virtual Int read(void *pData, Int numBytes) override {
		return(m_file?m_file->read(pData, numBytes):0);
	};
};

//=============================================================================
// W3DTreeBuffer::updateTexture
//=============================================================================
/** Creates a new texture. */
//=============================================================================
void W3DTreeBuffer::updateTexture()
{

	// Fire & Manoeuvre: was 2048, which 65 tiles already overflow; used only when it is needed.
	const Int MAX_TEX_WIDTH = 4096;

	Int i, j;
	Int maxHeight = 0;
	const Int maxTilesPerRow = MAX_TEX_WIDTH/(TILE_PIXEL_EXTENT);

	REF_PTR_RELEASE(m_treeTexture);

	Bool availableGrid[maxTilesPerRow][maxTilesPerRow];
	Int row, column;
	for (row=0; row<maxTilesPerRow; row++) {
		for (column=0; column<maxTilesPerRow; column++) {
			availableGrid[row][column] = true;
		}
	}

	for (i=0; i<m_numTiles; i++) {
		REF_PTR_RELEASE (m_sourceTiles[i]);
	}
	m_numTiles = 0;
	File *theFile = nullptr;
	for (i=0; i<m_numTreeTypes; i++) {
		char texturePath[ _MAX_PATH ];
		m_treeTypes[i].m_numTiles = 0;
		snprintf( texturePath, ARRAY_SIZE(texturePath), "%s%s", TERRAIN_TGA_DIR_PATH, m_treeTypes[i].m_data->m_textureName.str() );
		theFile = TheFileSystem->openFile( texturePath, File::READ|File::BINARY);
		if (theFile==nullptr) {
			snprintf( texturePath, ARRAY_SIZE(texturePath), "%s%s", TGA_DIR_PATH, m_treeTypes[i].m_data->m_textureName.str() );
			theFile = TheFileSystem->openFile( texturePath, File::READ|File::BINARY);
		}
		if (theFile != nullptr) {
			GDIFileStream2 theStream(theFile);
			InputStream *pStr = &theStream;
			Bool halfTile;
			Bool isLegacyGrid = false;
			Int numTiles = WorldHeightMap::countTiles(pStr, &halfTile, 0, &isLegacyGrid);
			Int width;
			for (width = 10; width >= 1; width--) {
				if (numTiles >= width*width) {
					numTiles = width*width;
					break;
				}
			}
			Bool texFound = false;
			for	(j=0; j<i; j++) {
				if (m_treeTypes[j].m_data->m_textureName.compareNoCase(m_treeTypes[i].m_data->m_textureName)==0) {
					m_treeTypes[i].m_firstTile = 0;
					m_treeTypes[i].m_tileWidth = width;
					m_treeTypes[i].m_numTiles = 0;
					texFound = true;
					break;
				}
			}
			if (texFound) {
				theFile->close();
				continue;
			}
			if (m_numTiles+numTiles<=MAX_TILES) {
				theFile->seek(0, File::START);
				m_treeTypes[i].m_firstTile = m_numTiles;
				m_treeTypes[i].m_tileWidth = width;
				m_treeTypes[i].m_numTiles = numTiles;
				m_treeTypes[i].m_halfTile = halfTile;
				WorldHeightMap::readTiles(pStr, m_sourceTiles+m_treeTypes[i].m_firstTile, width, isLegacyGrid, WorldHeightMap::ENLARGE_SINGLE);
				m_numTiles += numTiles;
			} else {
				m_treeTypes[i].m_firstTile = 0;
				m_treeTypes[i].m_tileWidth = 0;
				m_treeTypes[i].m_numTiles = 0;
			}
			theFile->close();
		} else {
			DEBUG_CRASH(("Could not find texture %s", m_treeTypes[i].m_data->m_textureName.str()));
			m_treeTypes[i].m_firstTile = 0;
			m_treeTypes[i].m_tileWidth = 0;
			m_treeTypes[i].m_numTiles = 0;
		}
	}

	Int tmpWidth = 8;
	Int famSheets = 0; // the pictures of the new trees, as many as the kinds on this map need
	Bool famNeeds[FamLeaves::kSheets] = {};
	for (i=0; i<m_numTreeTypes && famFullerTrees(); i++) {
		if (m_treeTypes[i].m_data == nullptr) {
			continue;
		}
		for (Int sheet=0; sheet<(Int)FamLeaves::kSheets; sheet++) {
			if (!famNeeds[sheet] && FamLeaves::uses(FamLeaves::kindFromName(famTreeNames(m_treeTypes[i].m_data)), (FamLeaves::Sheet)sheet)) {
				famNeeds[sheet] = true;
				famSheets++;
			}
		}
	}
	while (tmpWidth*tmpWidth<m_numTiles+famSheets) {
		tmpWidth*=2;
	}
	Int tilesPerRow = tmpWidth;
	m_textureWidth = tmpWidth*TILE_PIXEL_EXTENT;

	if (m_textureWidth>MAX_TEX_WIDTH) {
		m_textureWidth = 64;
		m_textureHeight = 64;
		if (m_treeTexture==nullptr) {
			m_treeTexture = new TextureClass("missing.tga");
		}
		DEBUG_CRASH(("Too many trees in a scene."));
		return;
	}

	for (i=0; i<m_numTiles; i++) {
		if (m_sourceTiles[i]) {
			m_sourceTiles[i]->m_tileLocationInTexture.x = -1;
			m_sourceTiles[i]->m_tileLocationInTexture.y = -1;
		}
	}

	/* put the tree tiles into the texture */
	Int texClass;
	Int tileWidth;
	for (tileWidth = tilesPerRow; tileWidth>0; tileWidth--) {
		for (texClass=0; texClass<m_numTreeTypes; texClass++) {
			Int width = m_treeTypes[texClass].m_tileWidth;
			if (width != tileWidth) continue;
			Bool texFound = false;
			for	(i=0; i<texClass; i++) {
				if (m_treeTypes[i].m_data->m_textureName.compareNoCase(m_treeTypes[texClass].m_data->m_textureName)==0) {
					m_treeTypes[texClass].m_textureOrigin.x = m_treeTypes[i].m_textureOrigin.x;
					m_treeTypes[texClass].m_textureOrigin.y = m_treeTypes[i].m_textureOrigin.y;
					texFound = true;
					break;
				}
			}
			if (texFound) {
				continue;
			}

			// Find an available block of space.
			Bool found = false;
			for (row=0; row<(tilesPerRow-width)+1 && !found; row++) {
				for (column=0; column<(tilesPerRow-width)+1 && !found; column++) {
					if (availableGrid[row][column]) {
						Bool open = true;
						for (i=0; i<width && open; i++) {
							for (j=0; j<width&&open; j++) {
								if (!availableGrid[row+j][column+i]) {
									open = false;
								}
							}
						}
						if (open) found = true;
						break;
					}
				}
				if (found) break;
			}
			if (!found) {
				m_treeTypes[texClass].m_textureOrigin.x = 0;
				m_treeTypes[texClass].m_textureOrigin.y = 0;
				continue;
			}

			Int xOrigin = column*(TILE_PIXEL_EXTENT);
			Int yOrigin = row*(TILE_PIXEL_EXTENT);
			m_treeTypes[texClass].m_textureOrigin.x = xOrigin;
			m_treeTypes[texClass].m_textureOrigin.y = yOrigin;
			Int classHeight = yOrigin + width*TILE_PIXEL_EXTENT;
			if (maxHeight < classHeight) maxHeight = classHeight;

			for (i=0; i<width; i++) {
				for (j=0; j<width; j++) {
					availableGrid[row+j][column+i] = false;
					Int baseNdx = m_treeTypes[texClass].m_firstTile + i + j*width;
					Int x = xOrigin + i*TILE_PIXEL_EXTENT;
					Int y = yOrigin + ((width-j)-1)*TILE_PIXEL_EXTENT;
					m_sourceTiles[baseNdx]->m_tileLocationInTexture.x = x;
					m_sourceTiles[baseNdx]->m_tileLocationInTexture.y = y;
				}
			}
		}
	}
	// Fire & Manoeuvre: the pictures of the new trees go where there is room left.
	s_famCrowns.clear();
	for (Int sheet=0; sheet<(Int)FamLeaves::kSheets; sheet++) {
		s_famSheet[sheet].x = s_famSheet[sheet].y = -1;
		for (row=0; famNeeds[sheet] && row<tilesPerRow && s_famSheet[sheet].x<0; row++) {
			for (column=0; column<tilesPerRow; column++) {
				if (availableGrid[row][column]) {
					availableGrid[row][column] = false;
					s_famSheet[sheet].x = column*TILE_PIXEL_EXTENT;
					s_famSheet[sheet].y = row*TILE_PIXEL_EXTENT;
					break;
				}
			}
		}
	}
	DEBUG_ASSERTCRASH(maxHeight<=m_textureWidth, ("Bad max height."));
	W3DTreeTextureClass *tex = new W3DTreeTextureClass((DWORD)m_textureWidth, (DWORD)m_textureWidth);
	m_textureHeight = tex->update(this);
	GeneralsX::Graphics::keepTextureSize(tex->Peek_D3D_Texture());

	m_treeTexture = tex;

	for (i=0; i<m_numTiles; i++) {
		REF_PTR_RELEASE (m_sourceTiles[i]);
	}
	//	m_treeTexture = NEW_REF (TextureClass, (m_treeTypes[0].m_textureName.str()));

}

//=============================================================================
// W3DTreeBuffer::famGrowCrowns
//=============================================================================
/** Fire & Manoeuvre: writes the pictures of the new trees into the texture and grows one of them
for every kind of tree on the map, from the picture and the shape of the game's own. */
//=============================================================================
void W3DTreeBuffer::famGrowCrowns(UnsignedByte *bits, Int pitch, Int width, Int height)
{
	if (!famFullerTrees() || bits == nullptr) {
		return;
	}
	static_assert(FamLeaves::kSheetPixels == TILE_PIXEL_EXTENT, "a leaf picture fills one tile");
	std::vector<uint8_t> sheet;
	for (Int s=0; s<(Int)FamLeaves::kSheets; s++) {
		if (s_famSheet[s].x < 0 || s_famSheet[s].x + TILE_PIXEL_EXTENT > width || s_famSheet[s].y + TILE_PIXEL_EXTENT > height) {
			continue;
		}
		FamLeaves::makeSheet((FamLeaves::Sheet)s, sheet);
		for (Int y=0; y<TILE_PIXEL_EXTENT; y++) {
			memcpy(bits + (s_famSheet[s].y + y)*pitch + s_famSheet[s].x*4, &sheet[(size_t)y*TILE_PIXEL_EXTENT*4], TILE_PIXEL_EXTENT*4);
		}
	}

	FILE *log = nullptr;
	if (const std::string &logs = GeneralsX::Graphics::logFolder(); !logs.empty()) {
		const std::string path = logs + "/trees.log";
		log = fopen(path.c_str(), "w");
	}
	s_famCrowns.assign(m_numTreeTypes, FamLeaves::Crown());
	for (Int type=0; type<m_numTreeTypes; type++) {
		TTreeType &tt = m_treeTypes[type];
		if (tt.m_mesh == nullptr || tt.m_data == nullptr || tt.m_tileWidth <= 0) {
			continue;
		}
		MeshModelClass *model = tt.m_mesh->Peek_Model();
		const Int numVertex = model->Get_Vertex_Count();
		const Vector3 *vert = model->Get_Vertex_Array();
		const Vector2 *uvs = model->Get_UV_Array_By_Index(0);
		const TriIndex *poly = model->Get_Polygon_Array();
		if (numVertex <= 0 || vert == nullptr || uvs == nullptr || poly == nullptr) {
			continue;
		}
		// The same places in the texture as loadTreesInVertexAndIndexBuffers gives them.
		Real uScale = tt.m_tileWidth * (Real)TILE_PIXEL_EXTENT / (Real)width;
		Real vScale = tt.m_tileWidth * (Real)TILE_PIXEL_EXTENT / (Real)height;
		const Real uOffset = tt.m_textureOrigin.x / (Real)width;
		Real vOffset = tt.m_textureOrigin.y / (Real)height;
		if (tt.m_halfTile) {
			uScale *= 0.5f;
			vScale *= 0.5f;
			vOffset += (TILE_PIXEL_EXTENT/2) / (Real)height;
		}
		std::vector<float> position, uv;
		for (Int i=0; i<numVertex; i++) {
			position.push_back(vert[i].X);
			position.push_back(vert[i].Y);
			position.push_back(vert[i].Z);
			uv.push_back(std::clamp(uvs[i].U, 0.0f, 1.0f)*uScale + uOffset);
			uv.push_back(std::clamp(uvs[i].V, 0.0f, 1.0f)*vScale + vOffset);
		}
		FamLeaves::Mesh mesh;
		mesh.position = position.data();
		mesh.uv = uv.data();
		mesh.vertexCount = numVertex;
		for (Int i=0; i<model->Get_Polygon_Count(); i++) {
			mesh.index.push_back(poly[i].I);
			mesh.index.push_back(poly[i].J);
			mesh.index.push_back(poly[i].K);
		}
		FamLeaves::Picture picture;
		picture.bgra = bits;
		picture.width = width;
		picture.height = height;
		picture.pitch = pitch;
		picture.reach = tt.m_tileWidth*TILE_PIXEL_EXTENT;
		const std::string names = famTreeNames(tt.m_data);
		const FamLeaves::Kind kind = FamLeaves::kindFromName(names);
		Bool room = kind != FamLeaves::Kind::Keep;
		for (Int s=0; s<(Int)FamLeaves::kSheets; s++) {
			room = room && (s_famSheet[s].x >= 0 || !FamLeaves::uses(kind, (FamLeaves::Sheet)s));
		}
		if (room && !FamLeaves::grow(kind, mesh, picture, s_famCrowns[type]) &&
				(!FamLeaves::isTreeByName(names) || !FamLeaves::uses(kind, FamLeaves::Sheet::Twig) || !FamLeaves::grow(FamLeaves::Kind::Bare, mesh, picture, s_famCrowns[type]))) {
			s_famCrowns[type] = FamLeaves::Crown();
		}
		famLogTree(log, tt.m_data->m_modelName.str(), tt.m_data->m_textureName.str(), s_famCrowns[type], kind);
	}
	if (log) {
		fclose(log);
	}
	m_anythingChanged = true;
}

//=============================================================================
// W3DTreeBuffer::famKeepCoverage
//=============================================================================
/** Fire & Manoeuvre: Fuller Trees. The smaller versions of the pictures keep as much leaf as the
full ones, so trees stay full when seen from far away. */
//=============================================================================
void W3DTreeBuffer::famKeepCoverage(TextureClass *texture) const
{
	if (!famFullerTrees() || texture == nullptr || texture->Peek_D3D_Texture() == nullptr) {
		return;
	}
	struct Block { Int x, y, size; float wanted; };
	std::vector<Block> blocks;
	for (Int type=0; type<m_numTreeTypes; type++) {
		Bool shared = m_treeTypes[type].m_tileWidth <= 0 || m_treeTypes[type].m_numTiles <= 0;
		if (!shared) {
			blocks.push_back({ m_treeTypes[type].m_textureOrigin.x, m_treeTypes[type].m_textureOrigin.y, m_treeTypes[type].m_tileWidth*TILE_PIXEL_EXTENT, 0.0f });
		}
	}
	for (Int s=0; s<(Int)FamLeaves::kSheets; s++) {
		if (s_famSheet[s].x >= 0) {
			blocks.push_back({ s_famSheet[s].x, s_famSheet[s].y, TILE_PIXEL_EXTENT, 0.0f });
		}
	}
	IDirect3DTexture8 *tex = texture->Peek_D3D_Texture();
	const Int levels = std::min((Int)tex->GetLevelCount(), 7); // down to 4 pixels a tile
	for (Int level=0; level<levels; level++) {
		D3DSURFACE_DESC desc;
		D3DLOCKED_RECT rect;
		if (FAILED(tex->GetLevelDesc(level, &desc)) || desc.Format != D3DFMT_A8R8G8B8 || FAILED(tex->LockRect(level, &rect, nullptr, level == 0 ? D3DLOCK_READONLY : 0))) {
			return;
		}
		for (Block &b : blocks) {
			const Int x = b.x >> level, y = b.y >> level, size = b.size >> level;
			if (x + size > (Int)desc.Width || y + size > (Int)desc.Height) {
				continue;
			}
			UnsignedByte *at = (UnsignedByte *)rect.pBits + y*rect.Pitch + x*4;
			if (level == 0) {
				b.wanted = FamLeaves::coverage(at, rect.Pitch, size, size, FAM_TREE_ALPHAREF);
			} else {
				FamLeaves::matchCoverage(at, rect.Pitch, size, size, FAM_TREE_ALPHAREF, b.wanted);
			}
		}
		tex->UnlockRect(level);
	}
}

/**Adjust the resolution of tree texture uploaded to the video card.  The system memory
version always remains at full resolution.  Someone should probably optimize this at
some point since it wastes a lot of system memory on low-end systems. -MW
*/
void W3DTreeBuffer::setTextureLOD(Int lod)
{
	if (m_treeTexture)
		((W3DTreeTextureClass*)m_treeTexture)->setLOD(lod);
}

//=============================================================================
// W3DTreeBuffer::doLighting
//=============================================================================
/** Calculates the diffuse lighting as affected by dynamic lighting. */
//=============================================================================
UnsignedInt W3DTreeBuffer::doLighting(const Vector3 *normal,
															const GlobalData::TerrainLighting	*objectLighting,
															const Vector3 *emissive, UnsignedInt vertDiffuse, Real scale) const
{

	Real shadeR, shadeG, shadeB;
	Real shade;
	shadeR = objectLighting[0].ambient.red+emissive->X;	//only the first light contributes to ambient
	shadeG = objectLighting[0].ambient.green+emissive->Y;
	shadeB = objectLighting[0].ambient.blue+emissive->Z;

	Int i;
	for	(i=0; i<MAX_GLOBAL_LIGHTS; i++) {
		Vector3 lightDirection(objectLighting[i].lightPos.x, objectLighting[i].lightPos.y, objectLighting[i].lightPos.z);
		lightDirection.Normalize();
		Vector3 lightRay(-lightDirection.X, -lightDirection.Y, -lightDirection.Z);
		shade = Vector3::Dot_Product(lightRay, *normal);

		if (shade > 1.0) shade = 1.0;
		if(shade < 0.0f) shade = 0.0f;
		shadeR += shade*objectLighting[i].diffuse.red;
		shadeG += shade*objectLighting[i].diffuse.green;
		shadeB += shade*objectLighting[i].diffuse.blue;
	}

	shadeR *= scale;
	shadeG *= scale;
	shadeB *= scale;

	if (shadeR > 1.0) shadeR = 1.0;
	if(shadeR < 0.0f) shadeR = 0.0f;
	if (shadeG > 1.0) shadeG = 1.0;
	if(shadeG < 0.0f) shadeG = 0.0f;
	if (shadeB > 1.0) shadeB = 1.0;
	if(shadeB < 0.0f) shadeB = 0.0f;

	if (vertDiffuse!=0xFFFFFFFF) {
		shade = vertDiffuse&0xff; //blue;
		shadeB *= shade/255.0f;
		shade = (vertDiffuse>>8)&0xFF; // green;
		shadeG *= shade/255.0f;
		shade = (vertDiffuse>>16)&0xFF; // red;
		shadeR *= shade/255.0f;
	}

	shadeR*=255.0f;
	shadeG*=255.0f;
	shadeB*=255.0f;
	const Real alpha = 255.0;
	return REAL_TO_UNSIGNEDINT(shadeB) | (REAL_TO_INT(shadeG) << 8) | (REAL_TO_INT(shadeR) << 16) | ((Int)alpha << 24);

}

//=============================================================================
// W3DTreeBuffer::loadTreesInVertexAndIndexBuffers
//=============================================================================
/** Loads the trees into the vertex buffer for drawing. */
//=============================================================================
Bool W3DTreeBuffer::loadTreesInVertexAndIndexBuffers(RefRenderObjListIterator *pDynamicLightsIterator)
{
	if (!m_indexTree[0] || !m_vertexTree[0] || !m_vertexTreeShadow[0] || !m_initialized) {
		return false;
	}
	if (!m_anythingChanged) {
		return true;
	}

	if (m_shadow == nullptr && TheW3DProjectedShadowManager) {
		Shadow::ShadowTypeInfo shadowInfo;
		shadowInfo.allowUpdates=FALSE;	//shadow image will never update
		shadowInfo.allowWorldAlign=TRUE;	//shadow image will wrap around world objects
		shadowInfo.m_type = (ShadowType)SHADOW_DECAL;
		shadowInfo.m_sizeX=20;
		shadowInfo.m_sizeY=20;
		m_shadow = TheW3DProjectedShadowManager->createDecalShadow(&shadowInfo);
	}

	// TheSuperHackers @bugfix Reset bufferNdx so updateVertexBuffer skips trees absent from this rebuild.
	for (Int t = 0; t < m_numTrees; t++) {
		m_trees[t].bufferNdx = -1;
	}
	Real stretchX = 0.0f;
	Real stretchY = 0.0f;
	const Bool haveSun = treeShadowStretch(stretchX, stretchY);
	m_lastShadowStretchX = stretchX;
	m_lastShadowStretchY = stretchY;
	m_lastShadowHaveSun = haveSun;

	Int curTree=0;
	Int bNdx;
	static std::vector<Int> famQuads; // first vertex of each of a tree's sprays
	famQuads.clear();
	const Bool famLivingTint = TheGlobalData && TheGlobalData->isLivingFoliage();
	const Real famLivingK = famLivingTint ? std::min(TheGlobalData->m_graphicsStrength[GraphicsStrength::LIVING_FOLIAGE] / 100.0f, 2.0f) : 0.0f;
	const GlobalData::TerrainLighting *objectLighting = TheGlobalData->m_terrainObjectsLighting[TheGlobalData->m_timeOfDay];

	// Fire & Manoeuvre: Fuller Trees. How many sprays of leaves each tree shows: as many as the
	// slider asks, fewer when very many trees are in view (changed in steps, so that they do not
	// come and go with every tree at the edge of the view), and the light they stand in.
	const Bool famFuller = famFullerTrees() && (Int)s_famCrowns.size() == m_numTreeTypes;
	const Bool famWindOn = TheGlobalData->isWindSway();
	static Real s_famShare = 1.0f, s_famSolidShare = 1.0f;
	Vector3 famAmbient(0.0f, 0.0f, 0.0f), famSun(0.0f, 0.0f, 0.0f), famToSun(0.0f, 0.0f, 1.0f);
	if (famFuller) {
		Int cards = 0, corners = 0, indices = 0, ownCorners = 0, ownIndices = 0;
		for (Int t = 0; t < m_numTrees; t++) {
			const Int type = m_trees[t].treeType;
			if (type >= 0 && type < m_numTreeTypes && m_treeTypes[type].m_mesh != nullptr && m_trees[t].visible) {
				ownCorners += m_treeTypes[type].m_mesh->Peek_Model()->Get_Vertex_Count();
				ownIndices += m_treeTypes[type].m_mesh->Peek_Model()->Get_Polygon_Count() * 3;
				indices += (Int)s_famCrowns[type].index.size();
				cards += FamLeaves::cardCount(s_famCrowns[type], famFullness());
				corners += (Int)s_famCrowns[type].solid.size();
			}
		}
		const auto settle = [](Real &held, Int most, Int asked) {
			const Real share = (asked > most) ? (Real)most / (Real)asked : 1.0f;
			if (share < held || share > held * 1.3f || share == 1.0f) {
				held = (share < 1.0f) ? share * 0.88f : 1.0f;
			}
		};
		settle(s_famShare, FAM_MAX_CARDS, cards);
		// What the buffers have left for trunks, less a little for what stays empty at the end of each.
		const Int shown = std::min(cards, FAM_MAX_CARDS);
		const Real room = std::min((MAX_BUFFERS * MAX_TREE_VERTEX * 0.94f - ownCorners - 4 * shown) / std::max(corners, 1),
			(MAX_BUFFERS * MAX_TREE_INDEX * 0.94f - ownIndices - 6 * shown) / std::max(indices, 1));
		settle(s_famSolidShare, std::clamp((Int)(std::min(room, 1.0f) * corners), 0, FAM_MAX_SOLID), corners);
		s_famLookDrawn = m_cameraLookAtVector;
		famAmbient.Set(objectLighting[0].ambient.red, objectLighting[0].ambient.green, objectLighting[0].ambient.blue);
		famSun.Set(objectLighting[0].diffuse.red, objectLighting[0].diffuse.green, objectLighting[0].diffuse.blue);
		famToSun.Set(-objectLighting[0].lightPos.x, -objectLighting[0].lightPos.y, -objectLighting[0].lightPos.z);
		famToSun.Normalize();
		for (Int l = 1; l < MAX_GLOBAL_LIGHTS; l++) { // the fill lights reach all round
			famAmbient += Vector3(objectLighting[l].diffuse.red, objectLighting[l].diffuse.green, objectLighting[l].diffuse.blue) * 0.35f;
		}
	}
	for (bNdx=0; bNdx<MAX_BUFFERS; bNdx++) {
		m_curNumTreeVertices[bNdx] = 0;
		m_curNumTreeIndices[bNdx] = 0;
		if (curTree >= m_numTrees) {
			break;
		}
		if (!m_indexTree[bNdx] || !m_vertexTree[bNdx] || !m_vertexTreeShadow[bNdx]) {
			return false;
		}
		VertexFormatXYZNDUV1 *vb;
		VertexFormatXYZNDUV1 *shadowVb;
		UnsignedShort *ib;
		// Lock the buffers.
	#ifdef USE_STATIC
		DX8IndexBufferClass::WriteLockClass lockIdxBuffer(m_indexTree[bNdx], 0);
		DX8VertexBufferClass::WriteLockClass lockVtxBuffer(m_vertexTree[bNdx], 0);
		DX8VertexBufferClass::WriteLockClass lockVtxShadowBuffer(m_vertexTreeShadow[bNdx], 0);
	#else
		DX8IndexBufferClass::WriteLockClass lockIdxBuffer(m_indexTree[bNdx], D3DLOCK_DISCARD);
		DX8VertexBufferClass::WriteLockClass lockVtxBuffer(m_vertexTree[bNdx], D3DLOCK_DISCARD);
		DX8VertexBufferClass::WriteLockClass lockVtxShadowBuffer(m_vertexTreeShadow[bNdx], D3DLOCK_DISCARD);
	#endif
		vb=(VertexFormatXYZNDUV1*)lockVtxBuffer.Get_Vertex_Array();
		shadowVb=(VertexFormatXYZNDUV1*)lockVtxShadowBuffer.Get_Vertex_Array();
		ib = lockIdxBuffer.Get_Index_Array();
		// GeneralsX @bugfix fbraz3 13/11/2026 Guard against null vertex/index lock pointers and keep rebuild pending on failure
		if (vb == nullptr || shadowVb == nullptr || ib == nullptr) {
			return false;
		}
		// Add to the index buffer & vertex buffer.
		Vector2 lookAtVector(m_cameraLookAtVector.X, m_cameraLookAtVector.Y);
		lookAtVector.Normalize();
		// We draw from back to front, so we put the indexes in the buffer
		// from back to front.
		UnsignedShort *curIb = ib;

		VertexFormatXYZNDUV1 *curVb = vb;
		VertexFormatXYZNDUV1 *curShadowVb = shadowVb;




		for ( ;curTree<m_numTrees;curTree++) {
			Int type = m_trees[curTree].treeType;
			// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Bounds check type and validate m_mesh and m_data
			if (type<0 || type>=m_numTreeTypes || m_treeTypes[type].m_mesh == nullptr || m_treeTypes[type].m_data == nullptr) {
				continue; // Deleted tree, invalid type, missing mesh or missing data. [6/9/2003]
			}
			if (!m_trees[curTree].visible) continue;
			Real scale = m_trees[curTree].scale;
			Vector3 loc = m_trees[curTree].location;
			Real theSin = m_trees[curTree].sin;
			Real theCos = m_trees[curTree].cos;

			Bool doVertexLighting = true;

	#if 0 // no dynamic lighting.
			for (pDynamicLightsIterator->First(); !pDynamicLightsIterator->Is_Done(); pDynamicLightsIterator->Next())
			{
				W3DDynamicLight *pLight = (W3DDynamicLight*)pDynamicLightsIterator->Peek_Obj();
				if (!pLight->isEnabled()) {
					continue; // he is turned off.
				}
				if (CollisionMath::Overlap_Test(m_trees[curTree].bounds, pLight->Get_Bounding_Sphere()) == CollisionMath::OUTSIDE) {
					continue; // this tree is outside of the light's influence.
				}
				doVertexLighting = true;
			}
	#endif
			Vector3 emissive(0.0f,0.0f,0.0f);
			MaterialInfoClass * matInfo = m_treeTypes[type].m_mesh->Get_Material_Info();
			if (matInfo) {
				VertexMaterialClass *vertMat = matInfo->Peek_Vertex_Material(0);
				if (vertMat) {
					vertMat->Get_Emissive(&emissive);
				}
			}
			REF_PTR_RELEASE(matInfo);


			Int startVertex = m_curNumTreeVertices[bNdx];
			Int i;
			Int numVertex = m_treeTypes[type].m_mesh->Peek_Model()->Get_Vertex_Count();
			Vector3 *pVert = m_treeTypes[type].m_mesh->Peek_Model()->Get_Vertex_Array();



			// Fire & Manoeuvre: ours stands in for the game's tree; what burns loses its leaves.
			// (Where thousands are in view even their trunks are too much: then some stay as they were.)
			const FamLeaves::Crown *crown = (famFuller && !s_famCrowns[type].limbs.empty()) ? &s_famCrowns[type] : nullptr;
			if (crown && s_famSolidShare * crown->solid.size() < (m_trees[curTree].famShade - 0.88f) / 0.24f * crown->limbs[0].vertices) {
				crown = nullptr;
			}
			Int famCards = 0, famSolid = 0, famSolidIndices = 0, famSolidFirst = 0;
			FamLeaves::Light famLight = {};
			if (crown) {
				famCards = REAL_TO_INT(FamLeaves::cardCount(*crown, famFullness()) * s_famShare *
					(famLivingTint ? 1.0f - 0.8f * m_trees[curTree].famChar : 1.0f));
				size_t limbs = crown->limbs.size();
				while (limbs > 1 && crown->limbs[limbs - 1].vertices > s_famSolidShare * crown->solid.size() + 0.5f) {
					limbs--;
				}
				const FamLeaves::Crown::Limb &limb = crown->limbs[limbs - 1];
				famSolid = limb.vertices;
				famSolidIndices = limb.indices;
				const Vector3 look = m_cameraLookAtVector;
				for (i=0; i<3; i++) {
					famLight.ambient[i] = famAmbient[i] + emissive[i];
					famLight.sun[i] = famSun[i];
				}
				famLight.toSun[0] = famToSun.X*theCos + famToSun.Y*theSin;
				famLight.toSun[1] = famToSun.Y*theCos - famToSun.X*theSin;
				famLight.toSun[2] = famToSun.Z;
				famLight.look[0] = look.X*theCos + look.Y*theSin;
				famLight.look[1] = look.Y*theCos - look.X*theSin;
				famLight.look[2] = look.Z;
			}

			// If we happen to have too many trees, stop.
			if (m_curNumTreeVertices[bNdx]+numVertex+famSolid+4*famCards+2>= MAX_TREE_VERTEX) {
				break;
			}
			Int numIndex = m_treeTypes[type].m_mesh->Peek_Model()->Get_Polygon_Count();
			const TriIndex *pPoly = m_treeTypes[type].m_mesh->Peek_Model()->Get_Polygon_Array();
			if (m_curNumTreeIndices[bNdx]+3*numIndex+famSolidIndices+6*famCards+6 >= MAX_TREE_INDEX) {
				break;
			}
			// GeneralsX @bugfix fbraz3 13/11/2026 Record bufferNdx and firstIndex only after confirming capacity
			m_trees[curTree].firstIndex = startVertex;
			m_trees[curTree].bufferNdx = bNdx;
			m_trees[curTree].famCards = famCards;
			m_trees[curTree].famSolid = famSolid;

			const Vector2*uvs=m_treeTypes[type].m_mesh->Peek_Model()->Get_UV_Array_By_Index(0);

			const Vector3*normals = m_treeTypes[type].m_mesh->Peek_Model()->Get_Vertex_Normal_Array();
			const unsigned *vecDiffuse = m_treeTypes[type].m_mesh->Peek_Model()->Get_Color_Array(0, false);

			Int diffuse = 0;
			if (normals == nullptr) {
				doVertexLighting = false;
				Vector3 normal(0.0f,0.0f,1.0f);
				diffuse = doLighting(&normal, objectLighting, &emissive, 0xFFFFFFFF, 1.0f);
			}

			Real Uscale = m_treeTypes[type].m_tileWidth * (Real)TILE_PIXEL_EXTENT / (Real)m_textureWidth;
			Real Vscale = m_treeTypes[type].m_tileWidth * (Real)TILE_PIXEL_EXTENT / (Real)m_textureHeight;
			Real UOffset = m_treeTypes[type].m_textureOrigin.x/(Real)m_textureWidth;
			Real VOffset = m_treeTypes[type].m_textureOrigin.y/(Real)m_textureHeight;
			if (m_treeTypes[type].m_halfTile) {
				Uscale *= 0.5f;
				Vscale *= 0.5f;
				VOffset += (TILE_PIXEL_EXTENT/2) / (Real)m_textureHeight;
			}
			const Bool castsShadow = haveSun && (m_treeTypes[type].m_doShadow || (TheGlobalData && TheGlobalData->isShadowsForProps()));
			for (i=0; i<numVertex; i++) {
				if (m_curNumTreeVertices[bNdx] >= MAX_TREE_VERTEX)
					break;

				// Update the uv values.  The W3D models each have their own texture, and
				// we use one texture with all images in one, so we have to change the uvs to
				// match.
				Real U, V;
				U = uvs[i].U;
				V = uvs[i].V;

				if (U>1.0f) U=1.0f;
				if (U<0.0f) U=0.0f;
				if (V>1.0f) V=1.0f;
				if (V<0.0f) V=0.0f;

				curVb->u1 = U*Uscale + UOffset;
				curVb->v1 = V*Vscale + VOffset;
				Real x = pVert[i].X;
				Real y = pVert[i].Y;


				Vector3 vLoc;
				x += m_treeTypes[type].m_offset.X;
				y += m_treeTypes[type].m_offset.Y;
				vLoc.X = x*scale*theCos - y*scale*theSin;
				vLoc.Y = y*scale*theCos + x*scale*theSin;
				vLoc.Z = pVert[i].Z*scale;
				vLoc.Z += m_treeTypes[type].m_offset.Z;

				if (m_trees[curTree].m_toppleState != TOPPLE_UPRIGHT) {
					Matrix3D::Transform_Vector(m_trees[curTree].m_mtx, vLoc, &vLoc);
				} else {
					if (m_trees[curTree].pushAside>0.0f) {
						vLoc.X += pVert[i].Z * m_trees[curTree].pushAside * m_trees[curTree].pushAsideCos * m_treeTypes[type].m_data->m_maxOutwardMovement;
						vLoc.Y += pVert[i].Z * m_trees[curTree].pushAside * m_trees[curTree].pushAsideSin* m_treeTypes[type].m_data->m_maxOutwardMovement;
					}
					if (m_trees[curTree].blastActive) {
						const Real lean = pVert[i].Z * scale * m_trees[curTree].blastLean;
						vLoc.X += lean * m_trees[curTree].blastCos;
						vLoc.Y += lean * m_trees[curTree].blastSin;
					}
					vLoc.X += loc.X;
					vLoc.Y += loc.Y;
					vLoc.Z += loc.Z;
				}


				curVb->x = vLoc.X;
				curVb->y = vLoc.Y;
				curVb->z = vLoc.Z;
				curVb->nx = m_trees[curTree].swayType;
				curVb->ny = 1.0f - m_treeTypes[type].m_data->m_darkening*m_trees[curTree].pushAside;
				curVb->nz = loc.Z;
				if (doVertexLighting) {
					Vector3 normal(0.0f, 0.0f, 1.0f);
					if (normals) {
						normal.X = normals[i].X*theCos - normals[i].Y*theSin;
						normal.Y = normals[i].Y*theCos + normals[i].X*theSin;
						normal.Z = normals[i].Z;
					}
					UnsignedInt vertexDiffuse;
					if (vecDiffuse) {
						vertexDiffuse = vecDiffuse[i];
					} else {
						vertexDiffuse = 0xffffffff;
					}
					curVb->diffuse = doLighting(&normal, objectLighting, &emissive,
														vertexDiffuse, 1.0f);
				} else {
					curVb->diffuse = diffuse;
				}
				if (famLivingTint) {
					// Fire & Manoeuvre: Living Foliage. A shade of its own, and burnt black by fire.
					const TTree &t = m_trees[curTree];
					const UnsignedInt c = curVb->diffuse;
					Real rgb[3] = { (Real)((c >> 16) & 0xff), (Real)((c >> 8) & 0xff), (Real)(c & 0xff) };
					const Real charcoal[3] = { 30.0f, 26.0f, 22.0f };
					const Real ch = t.famChar;
					for (Int ci = 0; ci < 3; ++ci) {
						Real v = rgb[ci] * (1.0f + (t.famShade - 1.0f) * famLivingK);
						v = v + (charcoal[ci] + v * 0.12f - v) * ch;
						rgb[ci] = std::clamp(v, 0.0f, 255.0f);
					}
					curVb->diffuse = (c & 0xff000000u) | ((UnsignedInt)rgb[0] << 16) | ((UnsignedInt)rgb[1] << 8) | (UnsignedInt)rgb[2];
				}
				writeTreeShadowVertex(curShadowVb, vLoc, loc.Z, stretchX, stretchY, castsShadow,
					m_trees[curTree].swayType, curVb->u1, curVb->v1);
				if (crown) { // only its shadow is left of the game's own: all in one point it shows nothing
					curVb->x = loc.X;
					curVb->y = loc.Y;
					curVb->z = loc.Z;
				}
				curVb++;
				curShadowVb++;
				m_curNumTreeVertices[bNdx]++;
			}
			// Fire & Manoeuvre: trunk and branches, then the sprays of leaves in the tree's own colours.
			if (crown) {
				const TTree &t = m_trees[curTree];
				const Real sheetW = TILE_PIXEL_EXTENT / (Real)m_textureWidth, sheetH = TILE_PIXEL_EXTENT / (Real)m_textureHeight;
				const Real shadeOwn = famLivingTint ? 1.0f + (t.famShade - 1.0f) * famLivingK : 1.0f;
				const Real ch = famLivingTint ? t.famChar : 0.0f;
				const Real darkening = 1.0f - m_treeTypes[type].m_data->m_darkening*t.pushAside;
				const auto put = [&](const float at[3], const float lit[3], const uint8_t color[3], Real bright, const float uv[2], FamLeaves::Sheet sheet, Int sway) {
					const Vector3 vLoc = famTreePoint(t, m_treeTypes[type], at);
					static const Real charcoal[3] = { 30.0f, 26.0f, 22.0f };
					UnsignedInt c = 0xff000000u;
					for (Int ci = 0; ci < 3; ++ci) {
						Real v = lit[ci] * bright * (Real)color[ci] * (shadeOwn / FamLeaves::kSheetMean);
						v = v + (charcoal[ci] + v * 0.12f - v) * ch;
						c |= (UnsignedInt)std::clamp(v, 0.0f, 255.0f) << (16 - ci*8);
					}
					const ICoord2D &origin = s_famSheet[(Int)sheet];
					curVb->x = vLoc.X;
					curVb->y = vLoc.Y;
					curVb->z = vLoc.Z;
					curVb->nx = sway;
					curVb->ny = darkening;
					curVb->nz = loc.Z;
					curVb->diffuse = c;
					curVb->u1 = origin.x / (Real)m_textureWidth + uv[0]*sheetW;
					curVb->v1 = origin.y / (Real)m_textureHeight + uv[1]*sheetH;
					// Its shadow is that of the game's own tree; many sprays would only blacken it.
					writeTreeShadowVertex(curShadowVb, loc, loc.Z, 0.0f, 0.0f, false, sway, 0.0f, 0.0f);
					curVb++;
					curShadowVb++;
					m_curNumTreeVertices[bNdx]++;
				};
				famSolidFirst = m_curNumTreeVertices[bNdx];
				for (i=0; i<famSolid; i++) {
					const FamLeaves::Solid &solid = crown->solid[i];
					float lit[3];
					FamLeaves::shadeSolid(*crown, famLight, solid, lit);
					put(solid.position, lit, solid.color, 1.0f, solid.uv, solid.sheet, t.swayType);
				}
				for (Int cardNdx=0; cardNdx<famCards; cardNdx++) {
					const FamLeaves::Card &card = crown->cards[cardNdx];
					FamLeaves::Corner corner[4];
					FamLeaves::corners(card, famLight.look, corner);
					// In the wind some sprays move a little out of step with the rest.
					Int sway = t.swayType;
					if (famWindOn && (cardNdx & 3) == 3) {
						sway = 1 + (sway + (cardNdx >> 2) % 3) % MAX_SWAY_TYPES;
					}
					const Int first = m_curNumTreeVertices[bNdx];
					for (i=0; i<4; i++) {
						float lit[3];
						FamLeaves::shade(*crown, famLight, corner[i].position, card.round, lit);
						put(corner[i].position, lit, card.color, corner[i].bright, corner[i].uv, card.sheet, sway);
					}
					famQuads.push_back(first);
				}
			}
			m_trees[curTree].pushAsideDirty = false;
			m_trees[curTree].famCharDrawn = famLivingTint ? m_trees[curTree].famChar : 0.0f;

			for (i=0; i<numIndex; i++) {
				if (m_curNumTreeIndices[bNdx]+4 > MAX_TREE_INDEX)
					break;
				*curIb++ = startVertex + pPoly[i].I;
				*curIb++ = startVertex + pPoly[i].J;
				*curIb++ = startVertex + pPoly[i].K;
				m_curNumTreeIndices[bNdx]+=3;
			}
			for (i=0; i<famSolidIndices; i++) {
				*curIb++ = famSolidFirst + crown->index[i];
			}
			m_curNumTreeIndices[bNdx]+=famSolidIndices;
			for (const Int first : famQuads) {
				static const Int quad[6] = { 0, 1, 2, 0, 2, 3 };
				for (i=0; i<6; i++) {
					*curIb++ = first + quad[i];
				}
				m_curNumTreeIndices[bNdx]+=6;
			}
			famQuads.clear();
		}
	}

	m_anythingChanged = false;
	return true;
}
//=============================================================================
// W3DTreeBuffer::updateVertexBuffer
//=============================================================================
/** Updates the push aside offset in vertex buffer. */
//=============================================================================
void W3DTreeBuffer::updateVertexBuffer()
{
	if (!m_indexTree[0] || !m_vertexTree[0] || !m_vertexTreeShadow[0] || !m_initialized) {
		return;
	}
	Real stretchX = 0.0f;
	Real stretchY = 0.0f;
	const Bool haveSun = treeShadowStretch(stretchX, stretchY);
	Int bNdx;
	for	(bNdx = 0; bNdx<MAX_BUFFERS; bNdx++) {
		if (m_curNumTreeIndices[bNdx]==0) {
			break;
		}
		if (!m_vertexTree[bNdx] || !m_vertexTreeShadow[bNdx]) {
			m_anyPushChanged = true;
			continue;
		}
		VertexFormatXYZNDUV1 *vb;
		VertexFormatXYZNDUV1 *shadowVb;
		// Lock the buffers.
	#ifdef USE_STATIC
		DX8VertexBufferClass::WriteLockClass lockVtxBuffer(m_vertexTree[bNdx], 0);
		DX8VertexBufferClass::WriteLockClass lockVtxShadowBuffer(m_vertexTreeShadow[bNdx], 0);
	#else
		DX8VertexBufferClass::WriteLockClass lockVtxBuffer(m_vertexTree[bNdx], D3DLOCK_DISCARD);
		DX8VertexBufferClass::WriteLockClass lockVtxShadowBuffer(m_vertexTreeShadow[bNdx], D3DLOCK_DISCARD);
	#endif
		vb=(VertexFormatXYZNDUV1*)lockVtxBuffer.Get_Vertex_Array();
		shadowVb=(VertexFormatXYZNDUV1*)lockVtxShadowBuffer.Get_Vertex_Array();
		if (!vb || !shadowVb) {
			m_anyPushChanged = true;
			continue;
		}

		VertexFormatXYZNDUV1 *curVb;
		VertexFormatXYZNDUV1 *curShadowVb;

		Int curTree;
		for (curTree=0; curTree<m_numTrees; curTree++) {
			if (m_trees[curTree].bufferNdx!=bNdx) {
				continue;
			}
			Int type = m_trees[curTree].treeType;
			// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Bounds check type and validate m_mesh and m_data
			if (type<0 || type>=m_numTreeTypes || m_treeTypes[type].m_mesh == nullptr || m_treeTypes[type].m_data == nullptr) {
				continue;
			}
			if (m_trees[curTree].pushAsideDelta==0.0f && !m_trees[curTree].pushAsideDirty && m_trees[curTree].m_toppleState == TOPPLE_UPRIGHT) {
				continue; // not toppling or pushed, no need to update. jba [7/11/2003]
			}
			if (m_trees[curTree].pushAsideDelta!=0.0f || m_trees[curTree].m_toppleState != TOPPLE_UPRIGHT) {
				m_anyPushChanged = true;
			}
			if (!m_trees[curTree].visible) continue;
			Real scale = m_trees[curTree].scale;
			Vector3 loc = m_trees[curTree].location;
			Real theSin = m_trees[curTree].sin;
			Real theCos = m_trees[curTree].cos;
			DEBUG_ASSERTCRASH(type>=0 && m_treeTypes[type].m_mesh!=nullptr, ("Invalid tree type or mesh."));

			const Bool castsShadow = haveSun && (m_treeTypes[type].m_doShadow || (TheGlobalData && TheGlobalData->isShadowsForProps()));
			Int startVertex = m_trees[curTree].firstIndex;
			curVb = vb+startVertex;
			curShadowVb = shadowVb+startVertex;
			Int i;
			Int numVertex = m_treeTypes[type].m_mesh->Peek_Model()->Get_Vertex_Count();
			Vector3 *pVert = m_treeTypes[type].m_mesh->Peek_Model()->Get_Vertex_Array();

			const Bool famOurs = m_trees[curTree].famSolid > 0 && type < (Int)s_famCrowns.size();
			for (i=0; i<numVertex; i++) {
				Real x = pVert[i].X;
				Real y = pVert[i].Y;


				Vector3 vLoc;
				x += m_treeTypes[type].m_offset.X;
				y += m_treeTypes[type].m_offset.Y;
				vLoc.X = x*scale*theCos - y*scale*theSin;
				vLoc.Y = y*scale*theCos + x*scale*theSin;
				vLoc.Z = pVert[i].Z*scale;
				vLoc.Z += m_treeTypes[type].m_offset.Z;

				if (m_trees[curTree].m_toppleState != TOPPLE_UPRIGHT) {
					m_trees[curTree].m_mtx.Transform_Vector(m_trees[curTree].m_mtx, vLoc, &vLoc);
				} else {
					if (m_trees[curTree].pushAside>0.0f) {
						vLoc.X += pVert[i].Z * m_trees[curTree].pushAside * m_trees[curTree].pushAsideCos * m_treeTypes[type].m_data->m_maxOutwardMovement;
						vLoc.Y += pVert[i].Z * m_trees[curTree].pushAside * m_trees[curTree].pushAsideSin* m_treeTypes[type].m_data->m_maxOutwardMovement;
					}
					if (m_trees[curTree].blastActive) {
						const Real lean = pVert[i].Z * scale * m_trees[curTree].blastLean;
						vLoc.X += lean * m_trees[curTree].blastCos;
						vLoc.Y += lean * m_trees[curTree].blastSin;
					}
					vLoc.X += loc.X;
					vLoc.Y += loc.Y;
					vLoc.Z += loc.Z;
				}

				curVb->x = vLoc.X;
				curVb->y = vLoc.Y;
				curVb->z = vLoc.Z;
				curVb->ny = 1.0f - m_treeTypes[type].m_data->m_darkening*m_trees[curTree].pushAside;
				if (famOurs) {
					curVb->x = loc.X;
					curVb->y = loc.Y;
					curVb->z = loc.Z;
				}
				writeTreeShadowVertex(curShadowVb, vLoc, loc.Z, stretchX, stretchY, castsShadow,
					m_trees[curTree].swayType, curShadowVb->u1, curShadowVb->v1);
				curVb++;
				curShadowVb++;
			}
			// Fire & Manoeuvre: ours goes with it.
			if (famOurs) {
				const TTree &t = m_trees[curTree];
				const FamLeaves::Crown &crown = s_famCrowns[type];
				const Real darkening = 1.0f - m_treeTypes[type].m_data->m_darkening*t.pushAside;
				const auto move = [&](const float at[3]) {
					const Vector3 vLoc = famTreePoint(t, m_treeTypes[type], at);
					curVb->x = vLoc.X;
					curVb->y = vLoc.Y;
					curVb->z = vLoc.Z;
					curVb->ny = darkening;
					curVb++;
				};
				const Int corners = std::min(t.famSolid, (Int)crown.solid.size()), cards = std::min(t.famCards, (Int)crown.cards.size());
				for (i=0; i<corners; i++) {
					move(crown.solid[i].position);
				}
				const float look[3] = { s_famLookDrawn.X*theCos + s_famLookDrawn.Y*theSin, s_famLookDrawn.Y*theCos - s_famLookDrawn.X*theSin, s_famLookDrawn.Z };
				for (Int cardNdx=0; cardNdx<cards; cardNdx++) {
					FamLeaves::Corner corner[4];
					FamLeaves::corners(crown.cards[cardNdx], look, corner);
					for (i=0; i<4; i++) {
						move(corner[i].position);
					}
				}
			}
			m_trees[curTree].pushAsideDirty = false;
		}
	}
}

//-----------------------------------------------------------------------------
//         Public Functions
//-----------------------------------------------------------------------------

//=============================================================================
// W3DTreeBuffer::~W3DTreeBuffer
//=============================================================================
/** Destructor. Releases w3d assets. */
//=============================================================================
W3DTreeBuffer::~W3DTreeBuffer()
{
	freeTreeBuffers();
	releaseModelShadows();
	REF_PTR_RELEASE(m_treeTexture);
	Int i;
	for (i=0; i<MAX_TYPES; i++) {
		REF_PTR_RELEASE(m_treeTypes[i].m_mesh);
	}

	delete m_shadow;
	m_shadow = nullptr;
}

//=============================================================================
// W3DTreeBuffer::W3DTreeBuffer
//=============================================================================
/** Constructor. Sets m_initialized to true if it finds the w3d models it needs
for the trees. */
//=============================================================================
W3DTreeBuffer::W3DTreeBuffer()
{
	m_initialized = false;
	Int i;
	for	(i=0; i<MAX_BUFFERS; i++) {
		m_vertexTree[i] = nullptr;
		m_vertexTreeShadow[i] = nullptr;
		m_indexTree[i] = nullptr;
		m_curNumTreeVertices[i]=0;
		m_curNumTreeIndices[i]=0;
	}
	m_lastShadowStretchX = 0.0f;
	m_lastShadowStretchY = 0.0f;
	m_lastShadowHaveSun = false;
	m_treeTexture = nullptr;
	m_dwTreeVertexShader = 0;
	m_dwTreePixelShader = 0;
	m_numModelShadows = 0;
	m_numShadowTextures = 0;
	for (Int msIdx = 0; msIdx < MAX_MODEL_SHADOWS; ++msIdx) {
		m_modelShadows[msIdx].drawableID = INVALID_DRAWABLE_ID;
		m_modelShadows[msIdx].numMesh = 0;
		m_modelShadows[msIdx].visible = false;
		m_modelShadows[msIdx].baseZ = 0.0f;
		for (Int k = 0; k < 4; ++k) {
			m_modelShadows[msIdx].mesh[k] = nullptr;
			m_modelShadows[msIdx].texNdx[k] = -1;
		}
	}
	for (Int stIdx = 0; stIdx < MAX_SHADOW_TEXTURES; ++stIdx) {
		m_shadowTextures[stIdx] = nullptr;
	}
	clearAllTrees();
	allocateTreeBuffers();
	m_initialized = true;
	m_curSwayVersion = -1;
	// GeneralsX @bugfix fbraz3 14/11/2026 Initialize sway state so early mirror passes never read indeterminate values
	for (i = 0; i < MAX_SWAY_TYPES; i++) {
		m_curSwayOffset[i] = 0.0f;
		m_curSwayStep[i] = 0.0f;
		m_curSwayFactor[i] = 0.0f;
	}
	for (i = 0; i < NUM_SWAY_ENTRIES; i++) {
		m_swayOffsets[i].Set(0.0f, 0.0f, 0.0f);
	}

	m_shadow = nullptr;

}


//=============================================================================
// W3DTreeBuffer::freeTreeBuffers
//=============================================================================
/** Frees the index and vertex buffers. */
//=============================================================================
void W3DTreeBuffer::freeTreeBuffers()
{
	Int i;
	for	(i=0; i<MAX_BUFFERS; i++) {
		REF_PTR_RELEASE(m_vertexTree[i]);
		REF_PTR_RELEASE(m_vertexTreeShadow[i]);
		REF_PTR_RELEASE(m_indexTree[i]);
	}

	if (m_dwTreePixelShader)
		DX8Wrapper::_Get_D3D_Device8()->DeletePixelShader(m_dwTreePixelShader);
	m_dwTreePixelShader = 0;

	if (m_dwTreeVertexShader)
		DX8Wrapper::_Get_D3D_Device8()->DeleteVertexShader(m_dwTreeVertexShader);
	m_dwTreeVertexShader = 0;
}

//=============================================================================
// W3DTreeBuffer::unitMoved
//=============================================================================
/** Check to see if a unit collided with a tree/grass/bush. */
//=============================================================================
void W3DTreeBuffer::unitMoved(Object *unit)
{
	if (unit->isKindOf(KINDOF_IMMOBILE)) {
		// This is the initial positioning of the object, and we don't care. jba. [6/5/2003]
		return;
	}
	Real radius = unit->getGeometryInfo().getMajorRadius();
	if (unit->getGeometryInfo().getGeomType()==GEOMETRY_BOX) {
		if (radius>unit->getGeometryInfo().getMinorRadius()) {
			radius = unit->getGeometryInfo().getMinorRadius();
		}
	}
	// Value to assume for the tree radius.
#define TREE_RADIUS_APPROX 7.0f
	radius += TREE_RADIUS_APPROX;

	Coord3D pos = *unit->getPosition();
	Real x = pos.x-radius;
	Real y = pos.y-radius;
	if (x<m_bounds.lo.x) x = m_bounds.lo.x;
	if (y<m_bounds.lo.y) y = m_bounds.lo.y;
	if (x>m_bounds.hi.x) x = m_bounds.hi.x;
	if (y>m_bounds.hi.y) y = m_bounds.hi.y;
	Int xIndex = REAL_TO_INT_FLOOR ( (x/(m_bounds.hi.x-m_bounds.lo.x)) * (static_cast<float>(PARTITION_WIDTH_HEIGHT)-0.1f) );
	Int yIndex = REAL_TO_INT_FLOOR ( (y/(m_bounds.hi.y-m_bounds.lo.y)) * (static_cast<float>(PARTITION_WIDTH_HEIGHT)-0.1f) );
	DEBUG_ASSERTCRASH(xIndex>=0 && yIndex>=0 && xIndex<PARTITION_WIDTH_HEIGHT && yIndex<PARTITION_WIDTH_HEIGHT, ("Invalid range."));

	x = pos.x+radius;
	y = pos.y+radius;
	if (x<m_bounds.lo.x) x = m_bounds.lo.x;
	if (y<m_bounds.lo.y) y = m_bounds.lo.y;
	if (x>m_bounds.hi.x) x = m_bounds.hi.x;
	if (y>m_bounds.hi.y) y = m_bounds.hi.y;
	Int xMax = REAL_TO_INT_CEIL ( (x/(m_bounds.hi.x-m_bounds.lo.x)) * (static_cast<float>(PARTITION_WIDTH_HEIGHT)-0.1f) );
	Int yMax = REAL_TO_INT_CEIL ( (y/(m_bounds.hi.y-m_bounds.lo.y)) * (static_cast<float>(PARTITION_WIDTH_HEIGHT)-0.1f) );
	DEBUG_ASSERTCRASH(xMax>=0 && yMax>=0 && xMax<=PARTITION_WIDTH_HEIGHT && yMax<=PARTITION_WIDTH_HEIGHT, ("Invalid range."));
	Int i, j;
	for (i=xIndex; i<xMax; i++) {
		for (j=yIndex; j<yMax; j++) {
			Int treeNdx = m_areaPartition[i + PARTITION_WIDTH_HEIGHT*j];
			while (treeNdx != END_OF_PARTITION) {
				// paranoia [7/7/2003]
				if (treeNdx<0 || treeNdx>=m_numTrees) {
					DEBUG_CRASH(("Invalid index."));
					break;
				}
				// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Bounds check treeType and null check m_data to prevent SIGSEGV
				Int treeType = m_trees[treeNdx].treeType;
				if (treeType < 0 || treeType >= m_numTreeTypes) {
					treeNdx = m_trees[treeNdx].nextInPartition;
					continue;	//  Tree is deleted or invalid. [7/11/2003]
				}
				const W3DTreeDrawModuleData *treeData = m_treeTypes[treeType].m_data;
				if (treeData == nullptr) {
					treeNdx = m_trees[treeNdx].nextInPartition;
					continue;
				}
				Coord3D delta;
				delta.set(m_trees[treeNdx].location.X, m_trees[treeNdx].location.Y, m_trees[treeNdx].location.Z );
				delta.sub(pos);
				if (radius*radius>delta.lengthSqr()) {
					bool canTopple = unit->getCrusherLevel() > 1;
					if (canTopple && treeData->m_doTopple) {
						// Give a vector with direction to thing.
						Coord3D toppleVector;
						toppleVector.set(m_trees[treeNdx].location.X, m_trees[treeNdx].location.Y, 0);
						toppleVector.x -= unit->getPosition()->x;
						toppleVector.y -= unit->getPosition()->y;
						applyTopplingForce(m_trees+treeNdx, &toppleVector, 0, W3D_TOPPLE_OPTIONS_NONE);
					} else if (treeData->m_framesToMoveOutward>1) {
						pushAsideTree(m_trees[treeNdx], unit, radius);
					} else if (TheGlobalData && TheGlobalData->isLivingFoliage() && unit->isKindOf(KINDOF_VEHICLE) &&
						m_trees[treeNdx].m_toppleState == TOPPLE_UPRIGHT) {
						// Fire & Manoeuvre: a vehicle brushing past bends the tree away, and it springs back.
						TTree &t = m_trees[treeNdx];
						const Real k = TheGlobalData->m_graphicsStrength[GraphicsStrength::LIVING_FOLIAGE] / 100.0f;
						const Real amount = 0.07f * k;
						if (!t.blastActive || t.blastAmount * expf(-t.blastAge * 2.4f) < amount * 0.6f) {
							const Real d = sqrtf(delta.x*delta.x + delta.y*delta.y);
							t.blastActive = true;
							t.blastAmount = amount;
							t.blastAge = 0.0f;
							t.blastCos = (d > 0.01f) ? delta.x / d : 1.0f;
							t.blastSin = (d > 0.01f) ? delta.y / d : 0.0f;
						}
					}
				}
				treeNdx = m_trees[treeNdx].nextInPartition;
			}
		}
	}


}

//=============================================================================
// W3DTreeBuffer::allocateTreeBuffers
//=============================================================================
/** Allocates the index and vertex buffers. */
//=============================================================================
void W3DTreeBuffer::allocateTreeBuffers()
{
	Int i;
	for	(i=0; i<MAX_BUFFERS; i++) {
	#ifdef USE_STATIC
		m_vertexTree[i]=NEW_REF(DX8VertexBufferClass,(DX8_FVF_XYZNDUV1,MAX_TREE_VERTEX+4,DX8VertexBufferClass::USAGE_DEFAULT));
		m_vertexTreeShadow[i]=NEW_REF(DX8VertexBufferClass,(DX8_FVF_XYZNDUV1,MAX_TREE_VERTEX+4,DX8VertexBufferClass::USAGE_DEFAULT));
		m_indexTree[i]=NEW_REF(DX8IndexBufferClass,(MAX_TREE_INDEX+4, DX8IndexBufferClass::USAGE_DEFAULT));
	#else
		m_vertexTree[i]=NEW_REF(DX8VertexBufferClass,(DX8_FVF_XYZNDUV1,MAX_TREE_VERTEX+4,DX8VertexBufferClass::USAGE_DYNAMIC));
		m_vertexTreeShadow[i]=NEW_REF(DX8VertexBufferClass,(DX8_FVF_XYZNDUV1,MAX_TREE_VERTEX+4,DX8VertexBufferClass::USAGE_DYNAMIC));
		m_indexTree[i]=NEW_REF(DX8IndexBufferClass,(MAX_TREE_INDEX+4, DX8IndexBufferClass::USAGE_DYNAMIC));
	#endif
		m_curNumTreeVertices[i]=0;
		m_curNumTreeIndices[i]=0;
	}
	// TheSuperHackers @bugfix arcticdolphin 09/10/2026 Refill the new buffers after a device reset.
	m_anythingChanged = true;

		//shader decleration
	// DX8_FVF_XYZNDUV1
	DWORD Declaration[] =
	{
		D3DVSD_STREAM( 0 ),
		D3DVSD_REG( 0, D3DVSDT_FLOAT3 ),  // Position
		D3DVSD_REG( 1, D3DVSDT_FLOAT3 ),  // Normal
		D3DVSD_REG( 2, D3DVSDT_D3DCOLOR), // Diffuse color
		D3DVSD_REG( 7, D3DVSDT_FLOAT2 ),  // Tex coord
		D3DVSD_END()
	};

	HRESULT hr;
	hr = W3DShaderManager::LoadAndCreateD3DShader("shaders\\Trees.vso", &Declaration[0], 0, true, &m_dwTreeVertexShader);
	if (FAILED(hr))
		return;

	hr = W3DShaderManager::LoadAndCreateD3DShader("shaders\\Trees.pso", &Declaration[0], 0, false, &m_dwTreePixelShader);
	if (FAILED(hr))
		return;
}

//=============================================================================
// W3DTreeBuffer::clearAllTrees
//=============================================================================
//=============================================================================
// W3DTreeBuffer::releaseModelShadows
//=============================================================================
/** Releases model shadow mesh and texture references. */
//=============================================================================
void W3DTreeBuffer::releaseModelShadows()
{
	for (Int j = 0; j < m_numModelShadows; j++) {
		for (Int k = 0; k < m_modelShadows[j].numMesh; k++) {
			REF_PTR_RELEASE(m_modelShadows[j].mesh[k]);
		}
	}
	m_numModelShadows = 0;
	for (Int j = 0; j < m_numShadowTextures; j++) {
		REF_PTR_RELEASE(m_shadowTextures[j]);
	}
	m_numShadowTextures = 0;
}

//=============================================================================
// W3DTreeBuffer::clearAllTrees
//=============================================================================
/** Removes all trees. */
//=============================================================================
void W3DTreeBuffer::clearAllTrees()
{
	releaseModelShadows();
	s_famTreeBlasts.clear(); // (of the last map)

	m_numTrees=0;
	m_bounds.lo.x = m_bounds.lo.y = 0;
	m_bounds.hi.x = m_bounds.hi.y = 1;
	REF_PTR_RELEASE(m_treeTexture);
	m_curNumTreeIndices[0]=0;
	m_anythingChanged = true;
	Int i;
	for (i=0; i<MAX_TYPES; i++) {
		REF_PTR_RELEASE(m_treeTypes[i].m_mesh);
	}
	for (i=0; i<PARTITION_WIDTH_HEIGHT*PARTITION_WIDTH_HEIGHT; i++) {
		m_areaPartition[i] = END_OF_PARTITION;
	}
	m_numTreeTypes = 0;
}

//=============================================================================
// W3DTreeBuffer::removeTree
//=============================================================================
/** Removes a tree.  */
//=============================================================================
void W3DTreeBuffer::removeTree(DrawableID id)
{
	Int i;
	for (i=0; i<m_numTrees; i++) {
		if (m_trees[i].drawableID == id) {
			m_trees[i].location = Vector3(0,0,0);
			m_trees[i].treeType = DELETED_TREE_TYPE;
			// Translate the bounding sphere of the model.
			m_trees[i].bounds.Center = Vector3(0,0,0);
			m_trees[i].bounds.Radius = 1;
			m_anythingChanged = true;
		}
	}
}

//=============================================================================
// W3DTreeBuffer::removeTree
//=============================================================================
/** Removes any trees that would be under a building.  */
//=============================================================================
void W3DTreeBuffer::removeTreesForConstruction(const Coord3D* pos, const GeometryInfo& geom, Real angle )
{
	// Just iterate all trees, as even non-collidable ones get removed. jba. [7/11/2003]
	Int i;
	for (i=0; i<m_numTrees; i++) {
		// small, height,							radius,									minor radius
		if (m_trees[i].treeType < 0) {
			continue; // already deleted. jba [7/11/2003]
		}
		GeometryInfo info(GEOMETRY_CYLINDER, false, 5*TREE_RADIUS_APPROX, 2*TREE_RADIUS_APPROX, 2*TREE_RADIUS_APPROX);
		Coord3D treePos;
		treePos.set(m_trees[i].location.X, m_trees[i].location.Y, m_trees[i].location.Z);
		if (ThePartitionManager->geomCollidesWithGeom( pos, geom, angle, &treePos, info, 0.0f)) {
			// remove it [7/11/2003]
			m_trees[i].treeType = DELETED_TREE_TYPE;
			m_anythingChanged = true;
		}
	}
}


//=============================================================================
// W3DTreeBuffer::addTreeTypes
//=============================================================================
/** Adds a type of tree (model & texture). */
//=============================================================================
// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Return -1 on error so caller knows addTreeType failed
Int W3DTreeBuffer::addTreeType(const W3DTreeDrawModuleData *data)
{
	if (data == nullptr) {
		return -1;
	}
	if (m_numTreeTypes>=MAX_TYPES) {
		DEBUG_CRASH(("Too many kinds of trees in map.  Reduce kinds of trees, or raise tree limit. jba."));
		return -1;
	}
	m_needToUpdateTexture = true;

	m_treeTypes[m_numTreeTypes].m_mesh = nullptr;

	const Int fallbackTreeType = m_numTreeTypes > 0 ? 0 : DELETED_TREE_TYPE;

	RenderObjClass *robj=WW3DAssetManager::Get_Instance()->Create_Render_Obj(data->m_modelName.str());

	if (robj==nullptr) {
		DEBUG_CRASH(("Unable to find model for tree %s", data->m_modelName.str()));
		return fallbackTreeType;
	}
	AABoxClass box;

	robj->Get_Obj_Space_Bounding_Box(box);
	Vector3 offset(0,0,0);
	if (robj->Class_ID() == RenderObjClass::CLASSID_HLOD) {
		RenderObjClass *hlod = robj;
		robj = hlod->Get_Sub_Object(0);
		const Matrix3D& xfm = robj->Get_Bone_Transform(0);
		xfm.Get_Translation(&offset);
		REF_PTR_RELEASE(hlod);
	}

	if (robj->Class_ID() == RenderObjClass::CLASSID_MESH)
		m_treeTypes[m_numTreeTypes].m_mesh = (MeshClass*)robj;

	if (m_treeTypes[m_numTreeTypes].m_mesh==nullptr) {
		DEBUG_CRASH(("Tree %s is not simple mesh. Tell artist to re-export. Don't Ignore!!!", data->m_modelName.str()));
		return fallbackTreeType;
	}

	Int numVertex = m_treeTypes[m_numTreeTypes].m_mesh->Peek_Model()->Get_Vertex_Count();
	Vector3 *pVert = m_treeTypes[m_numTreeTypes].m_mesh->Peek_Model()->Get_Vertex_Array();

	SphereClass bounds(pVert, numVertex);
	bounds.Center += offset;
	m_treeTypes[m_numTreeTypes].m_bounds = bounds;
	m_treeTypes[m_numTreeTypes].m_textureOrigin.x = 0;
	m_treeTypes[m_numTreeTypes].m_textureOrigin.y = 0;
	m_treeTypes[m_numTreeTypes].m_data = data;
	m_treeTypes[m_numTreeTypes].m_offset = offset;
	m_treeTypes[m_numTreeTypes].m_shadowSize = (box.Extent.X + box.Extent.Y); // Average extent * 2. jba.
	m_treeTypes[m_numTreeTypes].m_doShadow = data->m_doShadow;
	m_numTreeTypes++;
	return m_numTreeTypes-1;
}

//=============================================================================
// W3DTreeBuffer::addTree
//=============================================================================
/** Adds a tree.  Name is the W3D model name, supported models are
ALPINE, DECIDUOUS and SHRUB. */
//=============================================================================
void W3DTreeBuffer::addTree(DrawableID id, Coord3D location, Real scale, Real angle,
								Real randomScaleAmount, const W3DTreeDrawModuleData *data)
{
	if (m_numTrees >= MAX_TREES) {
		return;
	}
	// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Guard data != nullptr
	if (!m_initialized || data == nullptr) {
		return;
	}
	Int treeType = DELETED_TREE_TYPE;
	Int i;
	for (i=0; i<m_numTreeTypes; i++) {
		if (m_treeTypes[i].m_data &&
				m_treeTypes[i].m_data->m_modelName.compareNoCase(data->m_modelName)==0 &&
				m_treeTypes[i].m_data->m_textureName.compareNoCase(data->m_textureName)==0) {
			treeType = i;
			break;
		}
	}
	if (treeType<0) {
		treeType = addTreeType(data);
		if (treeType<0) {
			return;
		}
		m_needToUpdateTexture = true;
	}
	// Fire & Manoeuvre: every tree is in the area partition, so passing vehicles can brush any of
	// them (Living Foliage); originally only those that topple or are pushed aside.
	if (true) {
		// Trees/grass that topples or gets pushed aside (outward) gets put in the area partition. jba [7/7/2003]
		Short bucket = getPartitionBucket(location);
		m_trees[m_numTrees].nextInPartition = m_areaPartition[bucket];
		m_areaPartition[bucket] = m_numTrees;
	} else {
		m_trees[m_numTrees].nextInPartition = END_OF_PARTITION;
	}

	Real randomScale = GameClientRandomValueReal( 1.0f - randomScaleAmount, 1.0f+ randomScaleAmount );
	m_trees[m_numTrees].sin = WWMath::Sinf_Legacy(angle);
	m_trees[m_numTrees].cos = WWMath::Cosf_Legacy(angle);
	if (randomScaleAmount>0.0f) {
		// Randomizes the scale and orientation of trees.
		m_trees[m_numTrees].scale = scale*randomScale;
	} else {
		// Don't randomly scale & orient
		m_trees[m_numTrees].scale = scale;
	}
	m_trees[m_numTrees].location = Vector3(location.x, location.y, location.z);
	m_trees[m_numTrees].treeType = treeType;
	// Translate the bounding sphere of the model.
	m_trees[m_numTrees].bounds = m_treeTypes[treeType].m_bounds;
	m_trees[m_numTrees].bounds.Center *= m_trees[m_numTrees].scale;
	m_trees[m_numTrees].bounds.Radius *= m_trees[m_numTrees].scale;
	m_trees[m_numTrees].bounds.Center += m_trees[m_numTrees].location;
	// Initially set it invisible.  cull will update it's visibility flag.
	m_trees[m_numTrees].visible = false;
	m_trees[m_numTrees].drawableID = id;

	m_trees[m_numTrees].firstIndex = 0;
	m_trees[m_numTrees].bufferNdx = -1;

	m_trees[m_numTrees].swayType = GameClientRandomValue(1, MAX_SWAY_TYPES);
	m_trees[m_numTrees].pushAside = 0;
	m_trees[m_numTrees].lastFrameUpdated = 0;
	m_trees[m_numTrees].pushAsideSource = INVALID_ID;
	m_trees[m_numTrees].pushAsideDelta = 0;
	m_trees[m_numTrees].pushAsideDirty = false;
	m_trees[m_numTrees].famPushX = 0;
	m_trees[m_numTrees].famPushY = 0;
	m_trees[m_numTrees].pushAsideCos = 1;
	m_trees[m_numTrees].pushAsideSin = 1;
	m_trees[m_numTrees].blastActive = false;
	m_trees[m_numTrees].blastAmount = 0;
	m_trees[m_numTrees].blastLean = 0;
	m_trees[m_numTrees].blastAge = 0;
	m_trees[m_numTrees].blastCos = 1;
	m_trees[m_numTrees].blastSin = 0;
	{
		// A shade of its own, from where it stands (no random draw).
		Real h = sinf(location.x * 12.9898f + location.y * 78.233f) * 43758.5453f;
		h -= floorf(h);
		m_trees[m_numTrees].famShade = 0.88f + 0.24f * h;
	}
	m_trees[m_numTrees].famChar = 0;
	m_trees[m_numTrees].famCharDrawn = 0;
	m_trees[m_numTrees].famSolid = 0;
	m_trees[m_numTrees].famCards = 0;
	m_trees[m_numTrees].m_toppleState = TOPPLE_UPRIGHT;
	m_numTrees++;
}

//=============================================================================
// W3DTreeBuffer::updateTreePosition
//=============================================================================
/** Updates a tree's position */
//=============================================================================
Bool W3DTreeBuffer::updateTreePosition(DrawableID id, Coord3D location, Real angle)
{
	Int i;
	for (i=0; i<m_numTrees; i++) {
		if (m_trees[i].drawableID == id) {
			m_trees[i].location = Vector3(location.x, location.y, location.z);
			m_trees[i].sin = WWMath::Sinf_Legacy(angle);
			m_trees[i].cos = WWMath::Cosf_Legacy(angle);
			// Translate the bounding sphere of the model.
			m_trees[i].bounds = m_treeTypes[m_trees[i].treeType].m_bounds;
			m_trees[i].bounds.Center *= m_trees[i].scale;
			m_trees[i].bounds.Radius *= m_trees[i].scale;
			m_trees[i].bounds.Center += m_trees[i].location;
			m_anythingChanged = true;
			return true;
		}
	}
	return false;
}

//=============================================================================
// W3DTreeBuffer::pushAsideTree
//=============================================================================
/** Push sideways tree or grass.
	GeneralsX @bugfix Jarrod Strachan 25/12/2026 One unit at a time used to throw it all the way over, and the
	next one the other way as soon as it was back: beside a squad it thrashed from side to side. Now it leans
	away from all of them together, the more the nearer they are, and drawTreeBuffers eases it there. */
//=============================================================================
void W3DTreeBuffer::pushAsideTree(TTree &tree, Object *pusher, Real reach)
{
	const UnsignedInt now = TheGameLogic->getFrame();
	if (tree.lastFrameUpdated != now) {
		tree.lastFrameUpdated = now;
		tree.famPushX = tree.famPushY = 0.0f;
	}
	const Real dx = tree.location.X - pusher->getPosition()->x, dy = tree.location.Y - pusher->getPosition()->y;
	const Real nearness = 1.0f - std::min(sqrtf(dx*dx + dy*dy) / reach, 1.0f);
	const Real weight = std::min(nearness * 2.0f, 1.0f) * (pusher->isKindOf(KINDOF_INFANTRY) ? 0.5f : 1.0f); // a man only brushes it
	// Out of the way to the side it is on, and ahead of whoever comes.
	const Coord3D *way = pusher->getUnitDirectionVector2D();
	const Real aside = (way->x*dy - way->y*dx) / reach;
	const Real side = std::clamp(aside * 6.0f, -1.0f, 1.0f);
	tree.famPushX += weight * (dx / reach - way->y * side);
	tree.famPushY += weight * (dy / reach + way->x * side);
	tree.pushAsideSource = pusher->getID();
}

//=============================================================================
// W3DTreeBuffer::drawTreeBuffers
//=============================================================================
/** Draws every buffer that has anything in it, either as the terrain-draped
silhouette shadow pass or the normal upright foliage pass. */
//=============================================================================
// GeneralsX @bugfix fbraz3 13/11/2026 Batched silhouette shadow pass & upright foliage pass
void W3DTreeBuffer::drawTreeBuffers(Bool shadowPass)
{
	Renderer::Set_Shader(shadowPass ? treeShadowShader : detailAlphaShader);
	Renderer::Set_Texture(0, m_treeTexture);
	Renderer::Set_Texture(1, nullptr);
	DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_TEXCOORDINDEX, 0);
	DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_TEXCOORDINDEX, 1);
	Renderer::Apply_Render_State_Changes();

	if (shadowPass) {
		// Override ALPHAREF and texture stage ops after Apply_Render_State_Changes() so ShaderClass::Apply() (0x60) does not clobber them.
		DX8Wrapper::Set_DX8_Render_State(D3DRS_TEXTUREFACTOR, (D3DCOLOR)(TREE_SHADOW_ALPHA << 24));
		DX8Wrapper::Set_DX8_Render_State(D3DRS_ALPHAREF, TREE_SHADOW_ALPHAREF);
		DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
		DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		DX8Wrapper::Set_DX8_Texture_Stage_State(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		DX8Wrapper::Set_DX8_Texture_Stage_State(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	} else {
		W3DShaderManager::setShroudTex(1);
		Renderer::Apply_Render_State_Changes();
	}

	for (Int bNdx = 0; bNdx < MAX_BUFFERS; bNdx++) {
		if (m_curNumTreeIndices[bNdx] == 0) {
			break;
		}
		DX8VertexBufferClass *vb = shadowPass ? m_vertexTreeShadow[bNdx] : m_vertexTree[bNdx];
		DX8IndexBufferClass *ib = m_indexTree[bNdx];
		if (vb == nullptr || ib == nullptr) {
			break;
		}
		Renderer::Set_Index_Buffer(ib, 0);
		Renderer::Set_Vertex_Buffer(vb);
		// Render the waving grass or terrain-draped shadow silhouette
		Renderer::Apply_Render_State_Changes();
		if (m_dwTreeVertexShader) {
			DX8Wrapper::_Get_D3D_Device8()->SetVertexShader(m_dwTreeVertexShader);
			DX8Wrapper::_Get_D3D_Device8()->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
			DX8Wrapper::_Get_D3D_Device8()->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
			DX8Wrapper::_Get_D3D_Device8()->SetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
		}
		Renderer::Draw_Triangles(0, m_curNumTreeIndices[bNdx] / 3, 0, m_curNumTreeVertices[bNdx]);
	}

	if (shadowPass) {
		// Restore ShaderClass and stage state tracking cleanly before the upright foliage pass.
		DX8Wrapper::Invalidate_Cached_Render_States();
	}
}

DECLARE_PERF_TIMER(Tree_Render)

//=============================================================================
// W3DTreeBuffer::drawTrees
//=============================================================================
/** Draws the trees.  Uses camera to cull. */
//=============================================================================
void W3DTreeBuffer::drawTrees(CameraClass * camera, RefRenderObjListIterator *pDynamicLightsIterator)
{
	USE_PERF_TIMER(Tree_Render)
	if (!m_isTerrainPass) {
		return;
	}

	// GeneralsX @bugfix fbraz3 13/11/2026 Do not let water mirror reflection pass advance sway/toppling, consume m_updateAllKeys, or draw decals into the reflection target
	const Bool isMirrorPass = ShaderClass::Is_Backface_Culling_Inverted();

	// if breeze changes, always process the full update, even if not visible,
	// so that things offscreen won't 'pop' when first viewed
	const BreezeInfo& info = TheScriptEngine->getBreezeInfo();
	if (!isMirrorPass && info.m_breezeVersion != m_curSwayVersion)
	{
		updateSway(info);
	}

	// TheSuperHackers @tweak The tree sway, topple and sink time steps are now decoupled from the render update.
	const Real timeScale = TheFramePacer->getActualLogicTimeScaleOverFpsRatio();
	Vector3 swayFactor[MAX_SWAY_TYPES];
	Int i;
	for (i=0; i<MAX_SWAY_TYPES; i++)
	{
		if (!isMirrorPass) {
			m_curSwayOffset[i] += m_curSwayStep[i] * timeScale;
			if (m_curSwayOffset[i] > NUM_SWAY_ENTRIES-1) {
				m_curSwayOffset[i] -= NUM_SWAY_ENTRIES-1;
			}
		}
		Int minOffset = REAL_TO_INT_FLOOR(m_curSwayOffset[i]);
		if (minOffset>=0 && minOffset+1<NUM_SWAY_ENTRIES) {
			Real f2 = m_curSwayOffset[i] - minOffset;
			Real f1 = 1.0f - f2;
			swayFactor[i] = f1*m_swayOffsets[minOffset] + f2*m_swayOffsets[minOffset+1];
			swayFactor[i] *= m_curSwayFactor[i];
		}
	}

	// Fire & Manoeuvre: Wind & Blast Sway. The weather's wind bends the trees (leaning with
	// it, swaying in gusts) in place of the map's scripted breeze; rendering only.
	static const auto s_famSwayStart = std::chrono::steady_clock::now();
	static auto s_famLastDraw = std::chrono::steady_clock::now();
	const auto famNow = std::chrono::steady_clock::now();
	const Real famTime = std::chrono::duration<Real>(famNow - s_famSwayStart).count();
	Real famDt = 0.0f;
	if (!isMirrorPass) {
		famDt = std::min(0.1f, std::chrono::duration<Real>(famNow - s_famLastDraw).count());
		s_famLastDraw = famNow;
	}
	const Bool famWind = TheGlobalData && TheGlobalData->isWindSway();
	if (famWind) {
		const FamEnvironment::State &env = FamEnvironment::state();
		const Real k = TheGlobalData->m_graphicsStrength[GraphicsStrength::WIND_SWAY] / 100.0f;
		const Real wind = env.active ? env.wind : 0.4f;
		const Real gust = 0.75f + 0.25f * sinf(famTime * 0.37f) * sinf(famTime * 0.11f + 1.3f);
		const Real lean = (0.008f + 0.04f * wind) * k * gust;
		const Real swing = (0.006f + 0.028f * wind) * k * (0.6f + 0.4f * gust);
		const Real period = 3.4f - 1.3f * std::min(wind, 1.0f);
		for (i=0; i<MAX_SWAY_TYPES; i++) {
			const Real rate = 0.85f + 0.3f * (Real)((i * 37) % 11) / 10.0f;
			const Real angle = lean + swing * cosf(famTime * 6.2831853f / period * rate + i * 1.9f);
			const Real S = sinf(angle);
			swayFactor[i].Set(env.windX * S, env.windY * S, cosf(angle) - 1.0f);
		}
	}

	m_isTerrainPass = false;

	// Fire & Manoeuvre: Fuller Trees turned on or off, or the slider moved.
	if (!isMirrorPass) {
		static Bool s_famFullerWas = famFullerTrees();
		static Real s_famFullnessWas = famFullness();
		if (famFullerTrees() != s_famFullerWas) {
			s_famFullerWas = famFullerTrees();
			m_needToUpdateTexture = m_numTreeTypes > 0;
			m_anythingChanged = true;
		}
		if (famFullness() != s_famFullnessWas) {
			s_famFullnessWas = famFullness();
			m_anythingChanged = true;
		}
	}

	if (m_needToUpdateTexture) {
		m_needToUpdateTexture = false;
		updateTexture();
	}

	const Bool drawShadows = !isMirrorPass && TheGlobalData && (TheGlobalData->m_useShadowDecals || TheGlobalData->m_useShadowVolumes);
	const Bool silhouetteShadows = drawShadows && treeSilhouetteShadows(m_dwTreeVertexShader);
	Real stretchX = 0.0f;
	Real stretchY = 0.0f;
	const Bool haveSun = (drawShadows && (silhouetteShadows || TheGlobalData->isShadowsForProps())) ? treeShadowStretch(stretchX, stretchY) : FALSE;

	if (m_treeTexture==nullptr) {
		if (TheW3DProjectedShadowManager && drawShadows && TheGlobalData->isShadowsForProps() && haveSun) {
			drawModelShadows(camera, stretchX, stretchY);
		}
		return;
	}
	if (m_updateAllKeys && !isMirrorPass) {
		cull(camera);
		// Fire & Manoeuvre: Fuller Trees. The leaves face the camera; they follow when it turns.
		if (famFullerTrees() && Vector3::Dot_Product(m_cameraLookAtVector, s_famLookDrawn) < 0.998f) {
			m_anythingChanged = true;
		}
	}

	Int curTree;
	// Draw fallback circular tree shadows only when projected silhouette shadows are inactive.
	if (m_shadow && TheW3DProjectedShadowManager && drawShadows && !silhouetteShadows) {
		for (curTree=0; curTree<m_numTrees; curTree++) {
			Int type = m_trees[curTree].treeType;
			// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Bounds check type
			if (type<0 || type>=m_numTreeTypes) {
				// deleted.
				continue;
			}
			if (!m_trees[curTree].visible || !m_treeTypes[type].m_doShadow) {
				continue;
			}

			if (m_trees[curTree].m_toppleState == TOPPLE_FALLING ||
					m_trees[curTree].m_toppleState == TOPPLE_DOWN) {
				continue;
			}
			m_shadow->setSize(m_treeTypes[type].m_shadowSize, m_treeTypes[type].m_shadowSize);
			m_shadow->setPosition(m_trees[curTree].location.X, m_trees[curTree].location.Y, m_trees[curTree].location.Z);
			TheW3DProjectedShadowManager->queueDecal(m_shadow);
		}
		TheW3DProjectedShadowManager->flushDecals(m_shadow->getTexture(0), SHADOW_DECAL);
	}

	// Update pushed aside and toppling trees (main pass only).
	if (!isMirrorPass) {
		const UnsignedInt famLogicNow = TheGameLogic ? TheGameLogic->getFrame() : 0;
		const UnsignedInt famPushHeld = std::max(2, LOGICFRAMES_PER_SECOND / 10); // whoever stands still pushes no more
		for (curTree=0; curTree<m_numTrees; curTree++) {
			Int type = m_trees[curTree].treeType;
			// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Bounds check type and null check moduleData
			if (type<0 || type>=m_numTreeTypes) {
				// deleted or invalid.
				continue;
			}
			const W3DTreeDrawModuleData *moduleData = m_treeTypes[type].m_data;
			if (moduleData == nullptr) {
				continue;
			}
			if(m_trees[curTree].m_toppleState == TOPPLE_FALLING ||
				 m_trees[curTree].m_toppleState == TOPPLE_FOGGED) {
				updateTopplingTree(m_trees+curTree, timeScale);
			} else if(m_trees[curTree].m_toppleState == TOPPLE_DOWN) {
				if (moduleData->m_killWhenToppled) {
					if (m_trees[curTree].m_sinkFramesLeft <= 0.0f) {
						m_trees[curTree].treeType = DELETED_TREE_TYPE; // delete it. [7/11/2003]
						m_anythingChanged = true; // need to regenerate trees. [7/11/2003]
					}
					const Real sinkDistancePerFrame = (moduleData->m_sinkFrames > 0) ? (moduleData->m_sinkDistance / moduleData->m_sinkFrames) : 0.0f;
					m_trees[curTree].m_sinkFramesLeft -= timeScale;
					m_trees[curTree].location.Z -= sinkDistancePerFrame * timeScale;
					m_trees[curTree].m_mtx.Set_Translation(m_trees[curTree].location);
				}
			} else if (moduleData->m_framesToMoveOutward>1) {
				TTree &t = m_trees[curTree];
				Real wantX = 0.0f, wantY = 0.0f;
				if (famLogicNow - t.lastFrameUpdated <= famPushHeld) {
					// (what is taller than whoever pushes it gives way only a little)
					const Real give = std::min(1.0f, 12.0f / std::max(t.bounds.Radius * 2.0f, 1.0f));
					const Real most = std::max(sqrtf(t.famPushX*t.famPushX + t.famPushY*t.famPushY), 1.0f);
					wantX = t.famPushX / most * give;
					wantY = t.famPushY / most * give;
				}
				const Bool rests = wantX == 0.0f && wantY == 0.0f;
				if (rests && t.pushAside == 0.0f) {
					continue;
				}
				const Real ease = 1.0f - expf(-famDt / (rests ? 0.4f : 0.22f));
				const Real x = t.pushAside*t.pushAsideCos + (wantX - t.pushAside*t.pushAsideCos) * ease;
				const Real y = t.pushAside*t.pushAsideSin + (wantY - t.pushAside*t.pushAsideSin) * ease;
				t.pushAside = sqrtf(x*x + y*y);
				if (rests && t.pushAside < 0.004f) {
					t.pushAside = 0.0f;
				} else if (t.pushAside > 0.0f) {
					t.pushAsideCos = x / t.pushAside;
					t.pushAsideSin = y / t.pushAside;
				}
				t.pushAsideDelta = 0.0f;
				t.pushAsideDirty = true;
				m_anyPushChanged = true;
			}
		}

		// Fire & Manoeuvre: trees lean away from explosions and wobble back upright; with Living
		// Foliage, blasts and fires char them and passing vehicles brush them.
		const Bool famLiving = TheGlobalData && TheGlobalData->isLivingFoliage();
		if (famWind || famLiving || !s_famTreeBlasts.empty()) {
			const Real k = famWind ? TheGlobalData->m_graphicsStrength[GraphicsStrength::WIND_SWAY] / 100.0f : 0.0f;
			const Real kLiving = famLiving ? TheGlobalData->m_graphicsStrength[GraphicsStrength::LIVING_FOLIAGE] / 100.0f : 0.0f;
			for (const FamTreeBlast &b : s_famTreeBlasts) {
				if (famLiving && b.reach >= 35.0f) {
					// Scorched by the blast: the nearer, the blacker.
					const Real burn = b.reach * 0.55f;
					for (curTree=0; curTree<m_numTrees; curTree++) {
						TTree &t = m_trees[curTree];
						if (t.treeType<0 || t.treeType>=m_numTreeTypes) {
							continue;
						}
						const Real dx = t.location.X - b.x, dy = t.location.Y - b.y;
						const Real d2 = dx*dx + dy*dy;
						if (d2 < burn*burn) {
							t.famChar = std::max(t.famChar, std::min(1.0f, (1.0f - sqrtf(d2) / burn) * 0.85f * std::max(kLiving, 0.3f)));
						}
					}
				}
				if (!famWind) {
					continue;
				}
				const Real reach = b.reach * 1.3f;
				for (curTree=0; curTree<m_numTrees; curTree++) {
					TTree &t = m_trees[curTree];
					if (t.treeType<0 || t.treeType>=m_numTreeTypes || t.m_toppleState != TOPPLE_UPRIGHT) {
						continue;
					}
					const Real dx = t.location.X - b.x, dy = t.location.Y - b.y;
					const Real d2 = dx*dx + dy*dy;
					if (d2 >= reach*reach) {
						continue;
					}
					const Real d = sqrtf(d2);
					const Real amount = (1.0f - d / reach) * std::clamp(b.reach / 100.0f, 0.4f, 1.5f) * 0.16f * k;
					if (t.blastActive && t.blastAmount * expf(-t.blastAge * 2.4f) > amount) {
						continue; // already bent further by an earlier blast
					}
					t.blastActive = true;
					t.blastAmount = amount;
					t.blastAge = 0.0f;
					t.blastCos = (d > 0.01f) ? dx / d : 1.0f;
					t.blastSin = (d > 0.01f) ? dy / d : 0.0f;
				}
			}
			s_famTreeBlasts.clear();
			for (curTree=0; curTree<m_numTrees; curTree++) {
				TTree &t = m_trees[curTree];
				if (!t.blastActive) {
					continue;
				}
				t.blastAge += famDt;
				if (t.blastAge > 2.6f || !(famWind || famLiving)) {
					t.blastActive = false;
					t.blastLean = 0.0f;
				} else {
					// Snaps over, then springs back past upright a few times.
					t.blastLean = t.blastAmount * expf(-t.blastAge * 2.4f) * cosf(t.blastAge * 8.5f);
				}
				t.pushAsideDirty = true;
				m_anyPushChanged = true;
			}
		}

		// Fire & Manoeuvre: Living Foliage. Trees in or beside a fire char over a few seconds
		// and stay burnt; the vertex colours are rewritten when the char has moved on enough.
		static Bool s_famLivingWas = false;
		if (famLiving != s_famLivingWas) {
			s_famLivingWas = famLiving;
			m_anythingChanged = true;   // turned on or off: shades and char come and go
		}
		if (famLiving) {
			static Real s_charTimer = 0.0f;
			static Real s_sinceRebuild = 0.0f;
			s_charTimer += famDt;
			s_sinceRebuild += famDt;
			if (s_charTimer >= 0.5f) {
				const Real dtc = s_charTimer;
				s_charTimer = 0.0f;
				for (const FamFireSources::Source &src : FamFireSources::sources()) {
					if (src.fire < 0.15f) {
						continue;
					}
					const Real r = 18.0f + src.spread * 1.2f + 10.0f * sqrtf(std::min(src.fire, 4.0f));
					for (curTree=0; curTree<m_numTrees; curTree++) {
						TTree &t = m_trees[curTree];
						if (t.treeType<0 || t.treeType>=m_numTreeTypes || t.famChar >= 1.0f) {
							continue;
						}
						const Real dx = t.location.X - src.x, dy = t.location.Y - src.y;
						const Real d2 = dx*dx + dy*dy;
						if (d2 < r*r) {
							t.famChar = std::min(1.0f, t.famChar + dtc * 0.3f * std::min(src.fire, 2.0f) * (1.0f - sqrtf(d2) / r));
						}
					}
				}
				if (s_sinceRebuild > 1.5f) {
					Bool redraw = false;
					for (curTree=0; curTree<m_numTrees && !redraw; curTree++) {
						redraw = fabsf(m_trees[curTree].famChar - m_trees[curTree].famCharDrawn) > 0.06f;
					}
					if (redraw) {
						s_sinceRebuild = 0.0f;
						m_anythingChanged = true;
					}
				}
			}
		}

		if (silhouetteShadows &&
			(haveSun != m_lastShadowHaveSun ||
			 (haveSun && (fabsf(stretchX - m_lastShadowStretchX) > 1e-4f ||
			              fabsf(stretchY - m_lastShadowStretchY) > 1e-4f)))) {
			m_anythingChanged = true;
			m_updateAllKeys = true;
		}
		if (m_anythingChanged) {
			if (loadTreesInVertexAndIndexBuffers(pDynamicLightsIterator)) {
				m_anythingChanged = false;
			}
		} else if (m_anyPushChanged) {
			m_anyPushChanged = false;
			updateVertexBuffer();
		}
	}

//#define DEBUG_TEXTURE 1
#ifdef DEBUG_TEXTURE // Draw the combined texture for debugging. jba. [4/21/2003]
	// Setup the vertex buffer, shader & texture.
	Renderer::Set_Shader(detailAlphaShader);
	Renderer::Set_Texture(0,m_treeTexture);
	DynamicIBAccessClass ib_access(BUFFER_TYPE_DYNAMIC_DX8, 6);
	//draw an infinite sky plane
	DynamicVBAccessClass vb_access(BUFFER_TYPE_DYNAMIC_DX8, DX8_FVF_XYZNDUV2, 4);
	{
		DynamicIBAccessClass::WriteLockClass ibLock(&ib_access);
		UnsignedShort *ndx = ibLock.Get_Index_Array();

		if (ndx) {
			ndx[0] = 0;
			ndx[1] = 1;
			ndx[2] = 2;
			ndx[3] = 1;
			ndx[4] = 3;
			ndx[5] = 2;
		}
		DynamicVBAccessClass::WriteLockClass lock(&vb_access);
		VertexFormatXYZNDUV2* verts=lock.Get_Formatted_Vertex_Array();
		if(verts)
		{
			Real width = 300;
			Real origin = 40;
			verts[0].x=origin;
			verts[0].y=origin;
			verts[0].z=15;
			verts[0].u1=0;
			verts[0].v1=0;
			verts[0].diffuse=0xffffffff;

			verts[1].x=origin+width;
			verts[1].y=origin;
			verts[1].z=15;
			verts[1].u1=1;
			verts[1].v1=0;
			verts[1].diffuse=0xffffffff;

			verts[2].x=origin;
			verts[2].y=origin+width;
			verts[2].z=15;
			verts[2].u1=0;
			verts[2].v1=1;
			verts[2].diffuse=0xffffffff;

			verts[3].x=origin+width;
			verts[3].y=origin+width;
			verts[3].z=15;
			verts[3].u1=1;
			verts[3].v1=1;
			verts[3].diffuse=0xffffffff;
		}
	}

	Renderer::Set_Index_Buffer(ib_access,0);
	Renderer::Set_Vertex_Buffer(vb_access);

	Matrix3D tm(1);
	Renderer::Set_Transform(RenderTransform_World,tm);

	Renderer::Draw_Triangles(	0,2, 0,	4);	//draw a quad, 2 triangles, 4 verts
#endif


	if (m_curNumTreeIndices[0] == 0) {
		if (TheW3DProjectedShadowManager && drawShadows && TheGlobalData->isShadowsForProps() && haveSun) {
			drawModelShadows(camera, stretchX, stretchY);
		}
		return;
	}

	Matrix4x4 mat;
	if (m_dwTreeVertexShader) {
		// Flush deferred world/view/projection transforms before reading them from the device.
		DX8Wrapper::Apply_Render_State_Changes();
		// GeneralsX @bugfix BenderAI 13/02/2026 Matrix4x4 for GLM compatibility (fighter19 pattern)
		Matrix4x4 matProj, matView, matWorld;
		DX8Wrapper::_Get_DX8_Transform(D3DTS_WORLD, matWorld);
		DX8Wrapper::_Get_DX8_Transform(D3DTS_VIEW, matView);
		DX8Wrapper::_Get_DX8_Transform(D3DTS_PROJECTION, matProj);
		D3DXMatrixMultiply( (D3DXMATRIX*)&mat, (D3DXMATRIX*)&matView, (D3DXMATRIX*)&matProj );
		D3DXMatrixMultiply( (D3DXMATRIX*)&mat, (D3DXMATRIX*)&matWorld, (D3DXMATRIX*)&mat );
		D3DXMatrixTranspose( (D3DXMATRIX*)&mat, (D3DXMATRIX*)&mat );

		// c4  - Composite World-View-Projection Matrix
		DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  4, &mat,  4 );

		W3DShroud *shroud;
		if ((shroud=TheTerrainRenderObject->getShroud()) != nullptr) {
			// Setup shroud texture info [6/6/2003]
			float xoffset = 0;
			float yoffset = 0;
			Real width=shroud->getCellWidth();
			Real height=shroud->getCellHeight();

			xoffset = -(float)shroud->getDrawOriginX() + width;
			yoffset = -(float)shroud->getDrawOriginY() + height;
			Vector4 offset(xoffset, yoffset, 0, 0);
			DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  32, &offset,  1 );
			width = 1.0f/(width*shroud->getTextureWidth());
			height = 1.0f/(height*shroud->getTextureHeight());
			offset.Set(width, height, 1, 1);
			DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  33, &offset,  1 );

		} else {
			Vector4 offset(0,0,0,0);
			DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  32, &offset,  1 );
			DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  33, &offset,  1 );
		}

		// Projected silhouette shadow pass for batched trees (terrain-draped in m_vertexTreeShadow with horizontal sway).
		if (silhouetteShadows && haveSun) {
			Vector4 noSwayShadow(0.0f, 0.0f, 0.0f, 0.0f);
			DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  8, &noSwayShadow,  1 );
			for (i=0; i<MAX_SWAY_TYPES; i++) {
				Vector4 swayShadow(swayFactor[i].X, swayFactor[i].Y, 0.0f, 0.0f);
				DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  9+i, &swayShadow,  1 );
			}

			drawTreeBuffers(true);

			DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  4, &mat,  4 );
		}

		Vector4 noSway(0,0,0,0);
		DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  8, &noSway,  1 );

		// c8 - c8+MAX_SWAY_TYPES - the sway amount.
		for	(i=0; i<MAX_SWAY_TYPES; i++) {
			Vector4 sway4(swayFactor[i].X, swayFactor[i].Y, swayFactor[i].Z, 0);
			DX8Wrapper::_Get_D3D_Device8()->SetVertexShaderConstant(  9+i, &sway4,  1 );
		}

		DX8Wrapper::Set_Vertex_Shader(m_dwTreeVertexShader);
#if 0
		DX8Wrapper::Set_Pixel_Shader(m_dwTreePixelShader);
		// a.c. 6/16 - allow switching between normal and 2X mode for terrain
		Real mulTwoX = 0.5f;
		if(TheGlobalData && TheGlobalData->m_useOverbright)
			mulTwoX = 1.0f;
		DX8Wrapper::_Get_D3D_Device8()->SetPixelShaderConstant(1, D3DXVECTOR4(mulTwoX, mulTwoX, mulTwoX, mulTwoX), 1);
#endif

	} else {
		DX8Wrapper::Set_Vertex_Shader(DX8_FVF_XYZNDUV1);
	}

	drawTreeBuffers(false);

	DX8Wrapper::Set_Vertex_Shader(DX8_FVF_XYZNDUV1);
	DX8Wrapper::Set_Pixel_Shader(0);
	Renderer::Invalidate_Cached_Render_States();	//code above mucks around with W3D states so make sure we reset

	// GeneralsX @feature Olcay Seygan / Ilyas Akin 08/10/2026 Draw object-tree model shadows
	if (TheW3DProjectedShadowManager && drawShadows && TheGlobalData->isShadowsForProps() && haveSun) {
		drawModelShadows(camera, stretchX, stretchY);
	}

}

//-------------------------------------------------------------------------------------------------
///< Start the toppling process by giving a force vector
//-------------------------------------------------------------------------------------------------
void W3DTreeBuffer::applyTopplingForce( TTree *tree, const Coord3D* toppleDirection, Real toppleSpeed,
																			 UnsignedInt options )
{
	// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Null/bounds check tree and treeData
	if (!tree || tree->m_toppleState != TOPPLE_UPRIGHT) {
		return;
	}
	if (tree->treeType < 0 || tree->treeType >= m_numTreeTypes) {
		return;
	}
	const W3DTreeDrawModuleData* d = m_treeTypes[tree->treeType].m_data;
	if (d == nullptr) {
		return;
	}
  // Having a low toppleSpeed is BAD. In particular, if the toppleSpeed is exactly 0, the
  // tree will stay upright forever, frozen in place (because the sway update is dead)
  // but never dying
  if ( toppleSpeed < d->m_minimumToppleSpeed )
  {
    toppleSpeed = d->m_minimumToppleSpeed;
  }

	tree->m_toppleDirection = *toppleDirection;
	tree->m_toppleDirection.normalize();
	tree->m_angularAccumulation = 0;

	tree->m_angularVelocity = toppleSpeed * d->m_initialVelocityPercent;
	tree->m_angularAcceleration = toppleSpeed * d->m_initialAccelPercent;
	tree->m_toppleState = TOPPLE_FALLING;
	tree->m_options = options;
	Coord3D pos;
	pos.set(tree->location.X, tree->location.Y, tree->location.Z);
	FXList::doFXPos(d->m_toppleFX, &pos);
	m_anyPushChanged = true;
	tree->m_mtx.Make_Identity();
	tree->m_mtx.Set_Translation(tree->location);

}

// this is our "bounce" limit -- slightly less that 90 degrees, to account for slop.
static const Real ANGULAR_LIMIT = PI/2 - PI/64;

//-------------------------------------------------------------------------------------------------
///< Keep track of rotational fall distance, bounce and/or stop when needed.
//-------------------------------------------------------------------------------------------------
void W3DTreeBuffer::updateTopplingTree(TTree *tree, Real timeScale)
{
	//DLOG(Debug::Format("updating W3DTreeBuffer %08lx\n",this));
	// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Null/bounds check tree and treeData
	if (!tree) return;
	DEBUG_ASSERTCRASH(tree->m_toppleState != TOPPLE_UPRIGHT, ("hmm, we should be sleeping here"));
	if ( (tree->m_toppleState == TOPPLE_UPRIGHT)  ||  (tree->m_toppleState == TOPPLE_DOWN) )
		return;

	if (tree->treeType < 0 || tree->treeType >= m_numTreeTypes) {
		return;
	}
	const W3DTreeDrawModuleData* d = m_treeTypes[tree->treeType].m_data;
	if (d == nullptr) {
		return;
	}
	const Int localPlayerIndex = rts::getObservedOrLocalPlayerIndex_Safe();
	Coord3D pos;
	pos.set(tree->location.X, tree->location.Y, tree->location.Z);
	ObjectShroudStatus ss = ThePartitionManager->getPropShroudStatusForPlayer(localPlayerIndex, &pos);
	if (ss==OBJECTSHROUD_FOGGED) {
		// Don't update fogged trees. [8/11/2003]
		tree->m_toppleState = TOPPLE_FOGGED;
		return;
	} else if (tree->m_toppleState == TOPPLE_FOGGED) {
		// was fogged, now isn't.
		tree->m_angularVelocity = 0;
		tree->m_toppleState = TOPPLE_DOWN;
		tree->m_mtx.In_Place_Pre_Rotate_X(-ANGULAR_LIMIT * tree->m_toppleDirection.y);
		tree->m_mtx.In_Place_Pre_Rotate_Y(ANGULAR_LIMIT * tree->m_toppleDirection.x);
		if (d->m_killWhenToppled) {
			// If got killed in the fog, just remove. jba [8/11/2003]
			tree->m_sinkFramesLeft = 0.0f;
		}
		return;
	}
	const Real VELOCITY_BOUNCE_LIMIT = 0.01f;				// if the velocity after a bounce will be this or lower, just stop at zero
	const Real VELOCITY_BOUNCE_SOUND_LIMIT = 0.03f;	// and if this low, then skip the bounce sound

	Real curVelToUse = tree->m_angularVelocity * timeScale;
	if (tree->m_angularAccumulation + curVelToUse > ANGULAR_LIMIT)
		curVelToUse = ANGULAR_LIMIT - tree->m_angularAccumulation;

	tree->m_mtx.In_Place_Pre_Rotate_X(-curVelToUse * tree->m_toppleDirection.y);
	tree->m_mtx.In_Place_Pre_Rotate_Y(curVelToUse * tree->m_toppleDirection.x);

	tree->m_angularAccumulation += curVelToUse;
	if ((tree->m_angularAccumulation >= ANGULAR_LIMIT) && (tree->m_angularVelocity > 0))
	{
		// Hit so either bounce or stop if too little remaining velocity.
		tree->m_angularVelocity *= -d->m_bounceVelocityPercent;

		if( BitIsSet( tree->m_options, W3D_TOPPLE_OPTIONS_NO_BOUNCE ) == TRUE ||
				fabs(tree->m_angularVelocity) < VELOCITY_BOUNCE_LIMIT )
		{
			// too slow, just stop
			tree->m_angularVelocity = 0;
			tree->m_toppleState = TOPPLE_DOWN;
			if (d->m_killWhenToppled) {
				tree->m_sinkFramesLeft = d->m_sinkFrames;
			}
		}
		else if( fabs(tree->m_angularVelocity) >= VELOCITY_BOUNCE_SOUND_LIMIT )
		{
			// fast enough bounce to warrant the bounce fx
			if( BitIsSet( tree->m_options, W3D_TOPPLE_OPTIONS_NO_FX ) == FALSE ) {
				Vector3 loc(0, 0, 3*TREE_RADIUS_APPROX); // Kinda towards the top of the tree. jba. [7/11/2003]
				Vector3 xloc;
				tree->m_mtx.Transform_Vector(tree->m_mtx, loc, &xloc);
				Coord3D pos;
				pos.set(xloc.X, xloc.Y, xloc.Z);
				FXList::doFXPos(d->m_bounceFX, &pos);
			}
		}
	}
	else
	{
		tree->m_angularVelocity += tree->m_angularAcceleration * timeScale;
	}

}

// ------------------------------------------------------------------------------------------------
/** CRC */
// ------------------------------------------------------------------------------------------------
void W3DTreeBuffer::crc( Xfer *xfer )
{
	// empty. jba [8/11/2003]
}

// ------------------------------------------------------------------------------------------------
/** Xfer
	* Version Info:
	* 1: Initial version
	* 2: TheSuperHackers @tweak Serialize sink frames as float instead of integer
	*/
// ------------------------------------------------------------------------------------------------
void W3DTreeBuffer::xfer( Xfer *xfer )
{

	// version
#if RETAIL_COMPATIBLE_XFER_SAVE
	XferVersion currentVersion = 1;
#else
	XferVersion currentVersion = 2;
#endif
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );

	Int i;
	Int numTrees = m_numTrees;
	xfer->xferInt(&numTrees);
	if (xfer->getXferMode() == XFER_LOAD)	{
		m_numTrees = 0;
		for (i=0; i<PARTITION_WIDTH_HEIGHT*PARTITION_WIDTH_HEIGHT; i++) {
			m_areaPartition[i] = END_OF_PARTITION;
		}
	}

	// Save trees. [8/11/2003]
	for	(i=0; i<numTrees; i++) {
		TTree tree;
		memset(&tree, 0, sizeof(tree));
		AsciiString modelName;
		AsciiString modelTexture;
		Int treeType = DELETED_TREE_TYPE;
		if (xfer->getXferMode() != XFER_LOAD) {
			tree = m_trees[i];
			treeType = m_trees[i].treeType;
			// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Bounds check treeType and null check m_data
			if (treeType >= 0 && treeType < m_numTreeTypes && m_treeTypes[treeType].m_data) {
				modelName = m_treeTypes[treeType].m_data->m_modelName;
				modelTexture = m_treeTypes[treeType].m_data->m_textureName;
			}
		}
		xfer->xferAsciiString(&modelName);
		xfer->xferAsciiString(&modelTexture);
		if (xfer->getXferMode() == XFER_LOAD) {
			Int j;
			for (j=0; j<m_numTreeTypes; j++) {
				if (m_treeTypes[j].m_data &&
						m_treeTypes[j].m_data->m_modelName.compareNoCase(modelName)==0 &&
						m_treeTypes[j].m_data->m_textureName.compareNoCase(modelTexture)==0) {
					treeType = j;
					break;
				}
			}
		}

		xfer->xferReal(&tree.location.X);
		xfer->xferReal(&tree.location.Y);
		xfer->xferReal(&tree.location.Z);

		xfer->xferReal(&tree.scale);	///< Scale at location.
		xfer->xferReal(&tree.sin);	///< Sine of the rotation angle at location.
		xfer->xferReal(&tree.cos);	///< Cosine of the rotation angle at location.

		xfer->xferDrawableID(&tree.drawableID);	///< Drawable this tree corresponds to.

		// Topple parameters. [7/7/2003]
		xfer->xferReal(&tree.m_angularVelocity);	///< Velocity in degrees per frame (or is it radians per frame?)
		xfer->xferReal(&tree.m_angularAcceleration);	///< Acceleration angularVelocity is increasing
		xfer->xferCoord3D(&tree.m_toppleDirection);	///< Z-less direction we are toppling
		xfer->xferUser(&tree.m_toppleState, sizeof(tree.m_toppleState));	///< Stage this module is in.
		xfer->xferReal(&tree.m_angularAccumulation);	///< How much have I rotated so I know when to bounce.
		xfer->xferUnsignedInt(&tree.m_options);	///< topple options
		xfer->xferMatrix3D(&tree.m_mtx);

		if (version <= 1)
		{
			UnsignedInt sinkFramesLeft = (UnsignedInt)tree.m_sinkFramesLeft;
			xfer->xferUnsignedInt(&sinkFramesLeft);	///< Toppled trees sink into the terrain & disappear, how many frames left.
			tree.m_sinkFramesLeft = (Real)sinkFramesLeft;
		}
		else
		{
			xfer->xferReal(&tree.m_sinkFramesLeft);	///< Toppled trees sink into the terrain & disappear, how many frames left.
		}

		// GeneralsX @bugfix fbraz3 01/10/2026 Issue #347: Bounds check treeType and null check m_data
		if (xfer->getXferMode() == XFER_LOAD && treeType != DELETED_TREE_TYPE && treeType >= 0 && treeType < m_numTreeTypes && m_treeTypes[treeType].m_data) {
			Coord3D pos;
			pos.set(tree.location.X, tree.location.Y, tree.location.Z);
			Real angle = 0;
			addTree(tree.drawableID, pos, tree.scale, angle, 0, m_treeTypes[treeType].m_data);
			if (m_numTrees) {
				TTree *curTree = &m_trees[m_numTrees-1];
				curTree->m_angularAcceleration = tree.m_angularAcceleration;
				curTree->m_angularVelocity = tree.m_angularVelocity;
				curTree->m_toppleDirection = tree.m_toppleDirection;
				curTree->m_toppleState = tree.m_toppleState;
				curTree->m_options = tree.m_options;
				curTree->m_mtx = tree.m_mtx;
				curTree->m_sinkFramesLeft = tree.m_sinkFramesLeft;
			}
		}
	}

}

// ------------------------------------------------------------------------------------------------
/** Load post process */
// ------------------------------------------------------------------------------------------------
void W3DTreeBuffer::loadPostProcess()
{
	// empty. jba [8/11/2003]
}

// GeneralsX @feature Olcay Seygan / Ilyas Akin 08/10/2026 Model shadow handover to tree buffer
//=============================================================================
// W3DTreeBuffer::addShadowTexture
//=============================================================================
/** Finds this texture in the shadow list, adding it if it is new. */
//=============================================================================
Int W3DTreeBuffer::addShadowTexture(TextureClass *tex)
{
	Int i;
	for (i=0; i<m_numShadowTextures; i++) {
		if (m_shadowTextures[i] == tex) {
			return i;
		}
	}
	if (m_numShadowTextures >= MAX_SHADOW_TEXTURES) {
		return -1;
	}
	m_shadowTextures[m_numShadowTextures] = nullptr;
	REF_PTR_SET(m_shadowTextures[m_numShadowTextures], tex);
	return m_numShadowTextures++;
}

//=============================================================================
// W3DTreeBuffer::addModelShadow
//=============================================================================
/** Takes over the shadow of a tree the map placed as a real object. */
//=============================================================================
Bool W3DTreeBuffer::addModelShadow(DrawableID id, RenderObjClass *robj)
{
	if (!m_initialized || robj == nullptr || m_numModelShadows >= MAX_MODEL_SHADOWS) {
		return false;
	}

	TModelShadow &ms = m_modelShadows[m_numModelShadows];
	ms.drawableID = id;
	ms.numMesh = 0;
	ms.visible = false;

	Int subCount = 1;
	Bool isHLod = robj->Class_ID() == RenderObjClass::CLASSID_HLOD;
	if (isHLod) {
		subCount = ((HLodClass *)robj)->Get_Lod_Model_Count(0);
	}

	Int i;
	for (i=0; i<subCount && ms.numMesh<4; i++) {
		RenderObjClass *sub = isHLod ? ((HLodClass *)robj)->Peek_Lod_Model(0, i) : robj;
		if (sub == nullptr || sub->Class_ID() != RenderObjClass::CLASSID_MESH) {
			continue;
		}
		MeshClass *mesh = (MeshClass *)sub;
		if (mesh->Peek_Model() == nullptr || mesh->Peek_Model()->Get_Flag(MeshGeometryClass::SKIN)) {
			continue;
		}
		if (_strnicmp(mesh->Get_Name(), "FMT", 3) == 0) {
			continue; // Fire & Manoeuvre: a new model; the shadow is that of the tree it stands in for
		}
		if (mesh->Peek_Model()->Get_Vertex_Count() < 3) {
			continue;
		}

		TextureClass *tex = nullptr;
		MaterialInfoClass *matInfo = mesh->Get_Material_Info();
		if (matInfo) {
			if (matInfo->Texture_Count() > 0) {
				tex = matInfo->Peek_Texture(0);
			}
			REF_PTR_RELEASE(matInfo);
		}
		if (tex == nullptr) {
			continue;
		}
		Int texNdx = addShadowTexture(tex);
		if (texNdx < 0) {
			continue;
		}

		ms.mesh[ms.numMesh] = nullptr;
		REF_PTR_SET(ms.mesh[ms.numMesh], mesh);
		ms.texNdx[ms.numMesh] = texNdx;
		ms.numMesh++;
	}

	if (ms.numMesh == 0) {
		return false;
	}

	ms.baseZ = 0.0f;
	ms.visible = false;
	m_numModelShadows++;
	return true;
}

//=============================================================================
// W3DTreeBuffer::removeModelShadow
//=============================================================================
/** Forgets a model shadow. */
//=============================================================================
void W3DTreeBuffer::removeModelShadow(DrawableID id)
{
	Int i;
	for (i=0; i<m_numModelShadows; i++) {
		if (m_modelShadows[i].drawableID != id) {
			continue;
		}
		Int k;
		for (k=0; k<m_modelShadows[i].numMesh; k++) {
			REF_PTR_RELEASE(m_modelShadows[i].mesh[k]);
		}
		m_numModelShadows--;
		if (i != m_numModelShadows) {
			m_modelShadows[i] = m_modelShadows[m_numModelShadows];
		}
		m_modelShadows[m_numModelShadows].numMesh = 0;
		m_modelShadows[m_numModelShadows].drawableID = INVALID_DRAWABLE_ID;
		return;
	}
}

//=============================================================================
// W3DTreeBuffer::drawModelShadows
//=============================================================================
/** Lays the object trees' triangles on the ground. */
//=============================================================================
void W3DTreeBuffer::drawModelShadows(CameraClass *camera, Real stretchX, Real stretchY)
{
	if (m_numModelShadows == 0 || m_numShadowTextures == 0) {
		return;
	}

	Int i, t;
	Int numVisible = 0;
	for (i=0; i<m_numModelShadows; i++) {
		TModelShadow &ms = m_modelShadows[i];
		ms.visible = false;
		ms.baseZ = 0.0f;
		Int k;
		for (k=0; k<ms.numMesh; k++) {
			const AABoxClass &box = ms.mesh[k]->Get_Bounding_Box();
			Real bottom = box.Center.Z - box.Extent.Z;
			if (k == 0 || bottom < ms.baseZ) {
				ms.baseZ = bottom;
			}
			if (!ms.visible && (camera == nullptr || !camera->Cull_Sphere(ms.mesh[k]->Get_Bounding_Sphere()))) {
				ms.visible = true;
			}
		}
		for (k=0; k<ms.numMesh && !ms.visible; k++) {
			ms.visible = shadowCanReachView(camera->Get_Frustum(), ms.mesh[k]->Get_Bounding_Sphere(), ms.baseZ,
				stretchX, stretchY);
		}
		if (ms.visible) {
			numVisible++;
		}
	}
	if (numVisible == 0) {
		return;
	}

	const UnsignedInt shadowDiffuse = (UnsignedInt)TREE_SHADOW_ALPHA << 24;

	VertexMaterialClass *vmat = VertexMaterialClass::Get_Preset(VertexMaterialClass::PRELIT_DIFFUSE);
	DX8Wrapper::Set_Material(vmat);
	REF_PTR_RELEASE(vmat);
	DX8Wrapper::Set_Shader(modelShadowShader);
	DX8Wrapper::Set_Texture(1, nullptr);

	for (t=0; t<m_numShadowTextures; t++) {
		Int numVertex = 0;
		Int numIndex = 0;
		for (i=0; i<m_numModelShadows; i++) {
			if (!m_modelShadows[i].visible) {
				continue;
			}
			Int k;
			for (k=0; k<m_modelShadows[i].numMesh; k++) {
				if (m_modelShadows[i].texNdx[k] != t) {
					continue;
				}
				MeshModelClass *model = m_modelShadows[i].mesh[k]->Peek_Model();
				if (numVertex + model->Get_Vertex_Count() > MAX_SHADOW_BATCH_VERTEX) {
					continue;
				}
				numVertex += model->Get_Vertex_Count();
				numIndex += 3*model->Get_Polygon_Count();
			}
		}
		if (numVertex == 0 || numIndex == 0) {
			continue;
		}

		DynamicVBAccessClass vbAccess(BUFFER_TYPE_DYNAMIC_DX8, DX8_FVF_XYZNDUV2, numVertex);
		DynamicIBAccessClass ibAccess(BUFFER_TYPE_DYNAMIC_DX8, numIndex);
		{
			DynamicVBAccessClass::WriteLockClass vbLock(&vbAccess);
			DynamicIBAccessClass::WriteLockClass ibLock(&ibAccess);
			VertexFormatXYZNDUV2 *vb = vbLock.Get_Formatted_Vertex_Array();
			UnsignedShort *ib = ibLock.Get_Index_Array();
			if (vb == nullptr || ib == nullptr) {
				continue;
			}

			Int curVertex = 0;
			Int curIndex = 0;
			for (i=0; i<m_numModelShadows; i++) {
				if (!m_modelShadows[i].visible) {
					continue;
				}
				Int k;
				for (k=0; k<m_modelShadows[i].numMesh; k++) {
					if (m_modelShadows[i].texNdx[k] != t) {
						continue;
					}
					MeshModelClass *model = m_modelShadows[i].mesh[k]->Peek_Model();
					Int meshVerts = model->Get_Vertex_Count();
					Int meshPolys = model->Get_Polygon_Count();
					if (curVertex + meshVerts > numVertex || curIndex + 3*meshPolys > numIndex) {
						continue;
					}
					const Vector3 *pVert = model->Get_Vertex_Array();
					const Vector2 *uvs = model->Get_UV_Array_By_Index(0);
					const TriIndex *pPoly = model->Get_Polygon_Array();
					if (pVert == nullptr || uvs == nullptr || pPoly == nullptr) {
						continue;
					}
					const Matrix3D &xform = m_modelShadows[i].mesh[k]->Get_Transform();
					Real baseZ = m_modelShadows[i].baseZ;

					Int v;
					Int startVertex = curVertex;
					for (v=0; v<meshVerts; v++) {
						Vector3 world;
						Matrix3D::Transform_Vector(xform, pVert[v], &world);
						Real height = world.Z - baseZ;
						if (height < 0.0f) {
							height = 0.0f;
						}
						Real landX = world.X + height*stretchX;
						Real landY = world.Y + height*stretchY;
						Real groundZ = TheTerrainRenderObject != nullptr
														? TheTerrainRenderObject->getHeightMapHeight(landX, landY, nullptr)
														: baseZ;
						vb[curVertex].x = landX;
						vb[curVertex].y = landY;
						vb[curVertex].z = groundZ + TREE_SHADOW_LIFT;
						vb[curVertex].nx = 0.0f;
						vb[curVertex].ny = 0.0f;
						vb[curVertex].nz = 1.0f;
						vb[curVertex].diffuse = shadowDiffuse;
						vb[curVertex].u1 = uvs[v].U;
						vb[curVertex].v1 = uvs[v].V;
						vb[curVertex].u2 = 0.0f;
						vb[curVertex].v2 = 0.0f;
						curVertex++;
					}
					for (v=0; v<meshPolys; v++) {
						ib[curIndex++] = startVertex + pPoly[v].I;
						ib[curIndex++] = startVertex + pPoly[v].J;
						ib[curIndex++] = startVertex + pPoly[v].K;
					}
				}
			}
			numVertex = curVertex;
			numIndex = curIndex;
		}
		if (numIndex == 0) {
			continue;
		}

		DX8Wrapper::Set_Texture(0, m_shadowTextures[t]);
		DX8Wrapper::Set_Index_Buffer(ibAccess, 0);
		DX8Wrapper::Set_Vertex_Buffer(vbAccess);
		DX8Wrapper::Draw_Triangles(0, numIndex/3, 0, numVertex);
	}

	DX8Wrapper::Invalidate_Cached_Render_States();
}




