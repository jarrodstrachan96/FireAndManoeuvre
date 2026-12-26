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

// FILE: W3DRadar.cpp /////////////////////////////////////////////////////////////////////////////
// Author: Colin Day, January 2002
// Desc:   W3D radar implementation, this has the necessary device dependent drawing
//				 necessary for the radar
///////////////////////////////////////////////////////////////////////////////////////////////////

// INCLUDES ///////////////////////////////////////////////////////////////////////////////////////
#include "Common/AudioEventRTS.h"
#include "Common/Debug.h"
#include "Common/GlobalData.h"
#include "Common/GameUtility.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"

#include "GameLogic/TerrainLogic.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Object.h"

#include "GameClient/Color.h"
#include "GameClient/ControlBar.h"
#include "GameClient/Display.h"
#include "GameClient/GameClient.h"
#include "GameClient/GameWindow.h"
#include "GameClient/Image.h"
#include "GameClient/TerrainRoads.h"
#include "GameClient/TerrainVisual.h"
#include "GameClient/Water.h"
#include "W3DDevice/Common/W3DMapPicture.h"
#include "W3DDevice/Common/W3DRadar.h"
#include "W3DDevice/GameClient/HeightMap.h"
#include "W3DDevice/GameClient/W3DRoadBuffer.h"
#include "W3DDevice/GameClient/W3DShroud.h"
#include "W3DDevice/GameClient/WorldHeightMap.h"
#include "WW3D2/dx8fvf.h"
#include "WW3D2/render2d.h"
#include "WW3D2/texture.h"
#include "WW3D2/Renderer.h"
#include "WWMath/vector2i.h"

#include <algorithm>
#include <map>
#include <string>



// PRIVATE DATA ///////////////////////////////////////////////////////////////////////////////////
enum
{
	TERRAIN_PIXELS = 512, ///< across and along the picture of the terrain
	SHROUD_PIXELS = 256   ///< the same for the shroud, which is soft
};

//-------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
static WW3DFormat findFormat(const WW3DFormat formats[], WW3DFormat fallback = WW3D_FORMAT_X8R8G8B8)
{
	for( Int i = 0; formats[ i ] != WW3D_FORMAT_UNKNOWN; i++ )
	{

		if( Renderer::Supports_Texture_Format( formats[ i ] ) )
		{

			return formats[ i ];

		}

	}
	// GeneralsX @bugfix W3DRadar: When DXVK/MoltenVK caps query returns no supported
	// format (e.g. CheckDeviceFormat fails on macOS for R8G8B8/R5G6B5), fall back to 
	// the provided fallback which is guaranteed to be supported on any modern Vulkan-capable GPU. 
	// Without this, texture creation silently produces a null D3D texture and crashes later in buildTerrainTexture.
#if !defined(_WIN32)
	fprintf(stderr, "W3DRadar: findFormat: no supported format found in caps query - falling back to %d\n", fallback);
	fflush(stderr);
#endif
	DEBUG_CRASH(("WW3DRadar: No appropriate texture format") );
	return fallback;
}

//-------------------------------------------------------------------------------------------------
/** Find the texture format we're going to use for the radar.  The texture format must
	* be supported by the hardware.  The "more preferred" formats appear at the top of
	* the format tables in order from most preferred to least preferred */
//-------------------------------------------------------------------------------------------------
void W3DRadar::initializeTextureFormats()
{
	const WW3DFormat terrainFormats[] =
	{
		WW3D_FORMAT_R8G8B8,
		WW3D_FORMAT_X8R8G8B8,
		WW3D_FORMAT_R5G6B5,
		WW3D_FORMAT_X1R5G5B5,
		WW3D_FORMAT_UNKNOWN				// keep this one last
	};
	const WW3DFormat shroudFormats[] =
	{
		WW3D_FORMAT_A8R8G8B8,
		WW3D_FORMAT_A4R4G4B4,
		WW3D_FORMAT_UNKNOWN				// keep this one last
	};

	// find a format for the terrain texture
	m_terrainTextureFormat = findFormat(terrainFormats, WW3D_FORMAT_X8R8G8B8);

	// find a format for the shroud texture
	m_shroudTextureFormat = findFormat(shroudFormats, WW3D_FORMAT_A8R8G8B8);

}

//-------------------------------------------------------------------------------------------------
/** Delete resources used specifically in this W3D radar implementation */
//-------------------------------------------------------------------------------------------------
void W3DRadar::deleteResources()
{

	REF_PTR_RELEASE( m_terrainTexture );
	deleteInstance(m_terrainImage);
	m_terrainImage = nullptr;

	REF_PTR_RELEASE( m_shroudTexture );
	deleteInstance(m_shroudImage);
	m_shroudImage = nullptr;

	delete m_shapes;
	m_shapes = nullptr;
	REF_PTR_RELEASE( m_shapesTexture );

}

//-------------------------------------------------------------------------------------------------
/** A texture, and the image that draws it with its first row at the bottom, for that is how the
	* world lies: positive X to the right and positive Y up */
//-------------------------------------------------------------------------------------------------
TextureClass *W3DRadar::makeTexture( Int width, Int height, WW3DFormat format, Image **image )
{
	TextureClass *texture = MSGNEW("TextureClass") TextureClass( width, height, format, MIP_LEVELS_1 );
	DEBUG_ASSERTCRASH( texture, ("W3DRadar: Unable to allocate a texture") );
	texture->Get_Filter().Set_U_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_CLAMP );
	texture->Get_Filter().Set_V_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_CLAMP );
	if( image != nullptr )
	{
		Region2D uv;
		uv.lo.x = 0.0f;
		uv.lo.y = 1.0f;
		uv.hi.x = 1.0f;
		uv.hi.y = 0.0f;
		ICoord2D size;
		size.x = width;
		size.y = height;
		*image = newInstance(Image);
		(*image)->setStatus( IMAGE_STATUS_RAW_TEXTURE );
		(*image)->setRawTextureData( texture );
		(*image)->setUV( &uv );
		(*image)->setTextureWidth( width );
		(*image)->setTextureHeight( height );
		(*image)->setImageSize( &size );
	}
	return texture;
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void W3DRadar::fillTexture( TextureClass *texture, const std::vector<uint32_t> &argb, Int width, Int height, Int level )
{
	// GeneralsX @bugfix BenderAI 24/02/2026 W3DRadar: Guard against null surface level — can occur
	// when texture creation silently fails (e.g. DXVK format fallback still not supported).
	SurfaceClass *surface = texture != nullptr ? texture->Get_Surface_Level( level ) : nullptr;
	if( surface == nullptr )
		return;
	SurfaceClass::SurfaceDescription description;
	surface->Get_Description( description );
	const unsigned int bytesPerPixel = Get_Bytes_Per_Pixel( description.Format );
	int pitch = 0;
	void *bits = surface->Lock( &pitch );
	if( bits != nullptr )
	{
		const Bool same = description.Format == WW3D_FORMAT_A8R8G8B8 || description.Format == WW3D_FORMAT_X8R8G8B8;
		for( Int y = 0; y < height; ++y )
		{
			if( same )
			{
				memcpy( static_cast<UnsignedByte *>( bits ) + y * pitch, &argb[y * width], width * sizeof( uint32_t ) );
				continue;
			}
			for( Int x = 0; x < width; ++x )
				surface->Draw_Pixel( x, y, ARGB_Color_To_WW3D_Color( description.Format, argb[y * width + x] ), bytesPerPixel, bits, pitch );
		}
		surface->Unlock();
	}
	REF_PTR_RELEASE( surface );
}

//-------------------------------------------------------------------------------------------------
/** Where on the screen a place in the world is, for the map as it is being drawn */
//-------------------------------------------------------------------------------------------------
W3DRadar::Spot W3DRadar::spotOf( const Coord3D *world ) const
{
	Spot spot;
	spot.x = m_corner.x + world->x / std::max( m_mapExtent.width(), 1.0f ) * m_size.x;
	// note the "inverted" y here to orient the way our world looks with +x=right and -y=down
	spot.y = m_corner.y + ( 1.0f - world->y / std::max( m_mapExtent.height(), 1.0f ) ) * m_size.y;
	return spot;
}

//-------------------------------------------------------------------------------------------------
/** A shape at a place, turned (against the clock, as angles in the world go) */
//-------------------------------------------------------------------------------------------------
void W3DRadar::addShape( Int shape, Spot at, Real angle, Real halfLength, Real halfWidth, Color color )
{
	const RadarPicture::ShapePlace &place = RadarPicture::placeOf( static_cast<RadarPicture::Shape>( shape ) );
	const Real c = cosf( angle ), s = sinf( angle );
	const Vector2 along( c * halfLength * place.rim, -s * halfLength * place.rim );
	const Vector2 up( -s * halfWidth * place.rim, -c * halfWidth * place.rim );
	const Vector2 centre( at.x, at.y );
	m_shapes->Add_Quad( centre - along + up, centre - along - up, centre + along + up, centre + along - up,
		RectClass( place.left, place.top, place.right, place.bottom ), (UnsignedInt)color );
}

//-------------------------------------------------------------------------------------------------
/** A line with smooth edges, cut off where it leaves the region */
//-------------------------------------------------------------------------------------------------
void W3DRadar::addLine( Spot from, Spot to, Real thickness, Color fromColor, Color toColor, const IRegion2D &clip )
{
	const Real dx = to.x - from.x, dy = to.y - from.y;
	Real first = 0.0f, last = 1.0f; // (what is left of the line)
	const Real speed[4] = { -dx, dx, -dy, dy };
	const Real room[4] = { from.x - clip.lo.x, clip.hi.x - from.x, from.y - clip.lo.y, clip.hi.y - from.y };
	for( Int i = 0; i < 4; ++i )
	{
		if( speed[i] == 0.0f )
		{
			if( room[i] < 0.0f )
				return;
		}
		else if( speed[i] < 0.0f )
			first = std::max( first, room[i] / speed[i] );
		else
			last = std::min( last, room[i] / speed[i] );
	}
	const Real length = sqrtf( dx * dx + dy * dy );
	if( first >= last || length < 0.01f )
		return;

	const Real half = thickness * 0.5f + 0.75f;
	const Vector2 up( dy / length * half, -dx / length * half );
	const Vector2 a( from.x + dx * first, from.y + dy * first ), b( from.x + dx * last, from.y + dy * last );
	const RadarPicture::ShapePlace &place = RadarPicture::placeOf( RadarPicture::SHAPE_LINE );
	m_shapes->Add_Quad_HGradient( a + up, a - up, b + up, b - up,
		RectClass( place.left, place.top, place.right, place.bottom ), (UnsignedInt)fromColor, (UnsignedInt)toColor );
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void W3DRadar::renderShapes()
{
	TheDisplay->flush(); // (what was drawn before is to lie under these)
	m_shapes->Render();
	m_shapes->Reset();
}

//-------------------------------------------------------------------------------------------------
/** Draw a "box" that represents the viewable area for the tactical display into the game world */
//-------------------------------------------------------------------------------------------------
void W3DRadar::drawViewBox()
{
	// Get the 4 points of the view corners in the 3D world at the average Z height in the map
	//
	//  0-------1
	//   \     /
	//    3---2
	Coord3D world[ 4 ];
	if( TheTacticalView->getScreenCornerWorldPointsAtZ(&world[0], &world[1], &world[2], &world[3], getTerrainAverageZ()) == PlaneClass::NO_INTERSECTION )
		return;

	//
	// setup the clipping region ... note that this clipping region is not over just the
	// radar image area ... it's in the WHOLE window available for the radar
	//
	IRegion2D clipRegion;
	ICoord2D radarWindowSize, radarWindowScreenPos;
	m_radarWindow->winGetSize( &radarWindowSize.x, &radarWindowSize.y );
	m_radarWindow->winGetScreenPosition( &radarWindowScreenPos.x, &radarWindowScreenPos.y );
	clipRegion.lo.x = radarWindowScreenPos.x;
	clipRegion.lo.y = radarWindowScreenPos.y;
	clipRegion.hi.x = radarWindowScreenPos.x + radarWindowSize.x;
	clipRegion.hi.y = radarWindowScreenPos.y + radarWindowSize.y;

	const Color topColor = GameMakeColor( 255, 244, 170, 255 ), bottomColor = GameMakeColor( 206, 190, 110, 255 );
	const Color dark = GameMakeColor( 0, 0, 0, 110 );
	const Real thickness = std::max( 1.25f, std::max( m_size.x, m_size.y ) * 0.0035f );
	for( Int pass = 0; pass < 2; ++pass )
	{
		for( Int i = 0; i < 4; ++i )
		{
			const Int next = ( i + 1 ) % 4;
			if( pass == 0 )
				addLine( spotOf( &world[ i ] ), spotOf( &world[ next ] ), thickness + 2.0f, dark, dark, clipRegion );
			else
				addLine( spotOf( &world[ i ] ), spotOf( &world[ next ] ), thickness, i < 2 ? topColor : bottomColor, next < 2 ? topColor : bottomColor, clipRegion );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/** A triangle around the event, spinning from big to small. maxSize is in radar cells. */
//-------------------------------------------------------------------------------------------------
void W3DRadar::drawEvent( const RadarEvent &event, Real maxSize )
{
	const UnsignedInt currentFrame = TheGameLogic->getFrame();
	const Real minSize = 6.0f;     // min size of the event marker
	const Real timeFromFullSizeToSmallSize = static_cast<float>(LOGICFRAMES_PER_SECOND) * 1.5f;
	const Real passed = ( currentFrame - event.createFrame ) / timeFromFullSizeToSmallSize;
	const Real cell = m_size.x / RADAR_CELL_WIDTH;
	const Real size = std::max( maxSize * ( 1.0f - passed ), minSize ) * cell;
	const Real turned = 2.0f * PI * passed * ( event.type == RADAR_EVENT_BEACON_PULSE ? 1.0f : -1.0f );

	Spot middle;
	middle.x = m_corner.x + ( event.radarLoc.x + 0.5f ) * cell;
	middle.y = m_corner.y + ( 1.0f - ( event.radarLoc.y + 0.5f ) / RADAR_CELL_HEIGHT ) * m_size.y;
	Spot corner[ 3 ];
	for( Int i = 0; i < 3; ++i )
	{
		const Real angle = turned + i * 2.0f * PI / 3.0f;
		corner[ i ].x = middle.x + cosf( angle ) * size;
		corner[ i ].y = middle.y - sinf( angle ) * size;
	}

	// at our smallest size we fade away, so that at our lifetime frame we are completely gone
	Real left = 1.0f;
	if( currentFrame > event.fadeFrame && event.dieFrame > event.fadeFrame )
		left = std::max( 0.0f, 1.0f - (Real)( currentFrame - event.fadeFrame ) / (Real)( event.dieFrame - event.fadeFrame ) );
	const Color startColor = GameMakeColor( event.color1.red, event.color1.green, event.color1.blue, REAL_TO_INT( event.color1.alpha * left ) );
	const Color endColor = GameMakeColor( event.color2.red, event.color2.green, event.color2.blue, REAL_TO_INT( event.color2.alpha * left ) );

	IRegion2D clipRegion;
	clipRegion.lo.x = m_corner.x;
	clipRegion.lo.y = m_corner.y;
	clipRegion.hi.x = m_corner.x + m_size.x;
	clipRegion.hi.y = m_corner.y + m_size.y;
	const Real thickness = std::max( 1.5f, std::max( m_size.x, m_size.y ) * 0.0045f );
	for( Int i = 0; i < 3; ++i )
		addLine( corner[ i ], corner[ ( i + 1 ) % 3 ], thickness, startColor, endColor, clipRegion );
}

//-------------------------------------------------------------------------------------------------
/** Draw all the radar events */
//-------------------------------------------------------------------------------------------------
void W3DRadar::drawEvents()
{
	for( Int i = 0;  i < MAX_RADAR_EVENTS; i++ )
	{

		// only 'active' events actually have something to draw
		if( m_event[ i ].active == TRUE && m_event[ i ].type != RADAR_EVENT_FAKE )
		{

			// if we haven't played the sound for this event, do it now that we can see it
			if( m_event[ i ].soundPlayed == FALSE && m_event[i].type != RADAR_EVENT_BEACON_PULSE )
			{
				static AudioEventRTS eventSound("RadarEvent");
				TheAudio->addAudioEvent( &eventSound );

			}

			m_event[ i ].soundPlayed = TRUE;

			drawEvent( m_event[ i ], m_event[ i ].type == RADAR_EVENT_BEACON_PULSE ? m_size.x / 10.0f : m_size.x / 2.0f );

		}

	}

}

//-------------------------------------------------------------------------------------------------
/** Draw all the radar icons */
//-------------------------------------------------------------------------------------------------
void W3DRadar::drawIcons()
{
	static const Image *image = TheMappedImageCollection->findImageByName("HeroReticle");
	if( image == nullptr || image->getImageWidth() <= 0 )
		return;
	const Real mapSize = std::max( m_size.x, m_size.y );
	const Real width = std::min( std::max( (Real)image->getImageWidth(), mapSize * 0.055f ), mapSize * 0.09f );
	const Real height = width * image->getImageHeight() / image->getImageWidth();

	Player *player = rts::getObservedOrLocalPlayer();
	for (RadarObject *heroObj = m_localObjectList; heroObj; heroObj = heroObj->friend_getNext())
	{
		const Object *obj = heroObj->friend_getObject();

		if (!obj->isHero())
			continue;

		if (!canRenderObject(heroObj, player))
			continue;

		const Spot at = spotOf( obj->getPosition() );
		TheDisplay->drawImage( image, REAL_TO_INT( at.x - width * 0.5f ), REAL_TO_INT( at.y - height * 0.5f ),
			REAL_TO_INT( at.x + width * 0.5f ), REAL_TO_INT( at.y + height * 0.5f ) );
	}
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
Bool W3DRadar::canRenderObject( const RadarObject *rObj, const Player *localPlayer )
{
	if (rObj->isTemporarilyHidden())
	{
		return false;
	}

	const Int playerIndex = localPlayer->getPlayerIndex();
	const Object *obj = rObj->friend_getObject();

	//
	// check for shrouded status
	// if object is fogged or shrouded, don't render it
	//
	if (obj->getShroudedStatus(playerIndex) > OBJECTSHROUD_PARTIAL_CLEAR)
	{
		return false;
	}

	//
	// objects with a local only unit priority will only appear on the radar if they
	// are controlled by the local player, or if the local player is an observer (cause
	// they are godlike and can see everything)
	//
	if (obj->getRadarPriority() == RADAR_PRIORITY_LOCAL_UNIT_ONLY &&
		obj->getControllingPlayer() != localPlayer &&
		localPlayer->isPlayerActive() )
	{
		return false;
	}

	//
	// ML-- What the heck is this? local-only and neutral-observer-viewed units are stealthy?? Since when?
	// Now it twinkles for any stealthed object, whether locally controlled or neutral-observer-viewed
	//
	if (TheControlBar->getCurrentlyViewedPlayerRelationship(obj->getTeam()) == ENEMIES &&
		obj->testStatus( OBJECT_STATUS_STEALTHED ) &&
		!obj->testStatus( OBJECT_STATUS_DETECTED ) &&
		!obj->testStatus( OBJECT_STATUS_DISGUISED ) )
	{
		return false;
	}

	return true;
}

//-------------------------------------------------------------------------------------------------
/** Units and buildings, where they are right now */
//-------------------------------------------------------------------------------------------------
void W3DRadar::drawObjects( const RadarObject *listHead, const Player *player, ObjectPass pass )
{
	const Real hundredth = std::max( m_size.x, m_size.y ) * 0.01f; // of the map's size on the screen
	const Real pixelsPerUnit = m_size.x / std::max( m_mapExtent.width(), 1.0f );

	for( const RadarObject *rObj = listHead; rObj; rObj = rObj->friend_getNext() )
	{
		if (!canRenderObject(rObj, player))
			continue;

		const Object *obj = rObj->friend_getObject();
		const Bool building = obj->isKindOf( KINDOF_STRUCTURE );
		if( building != ( pass == BUILDING_SHADOWS || pass == BUILDINGS ) )
			continue;
		const Spot at = spotOf( obj->getPosition() );
		if( at.x < m_corner.x || at.y < m_corner.y || at.x > m_corner.x + m_size.x || at.y > m_corner.y + m_size.y )
			continue;

		// get the color we're going to draw in
		Color argbColor = rObj->getColor();

		// adjust the alpha for stealth units so they "fade/blink" on the radar for the controller
		// ML-- it twinkles for any stealthed object, whether locally controlled or neutral-observer-viewed
		if( obj->testStatus( OBJECT_STATUS_STEALTHED ) )
		{
			UnsignedByte r, g, b, a;
			GameGetColorComponents( argbColor, &r, &g, &b, &a );
			const Real phase = INT_TO_REAL( TheGameLogic->getFrame() % LOGICFRAMES_PER_SECOND ) / LOGICFRAMES_PER_SECOND;
			argbColor = GameMakeColor( r, g, b, REAL_TO_INT( 60.0f + 195.0f * fabsf( phase * 2.0f - 1.0f ) ) );
		}

		Int shape = RadarPicture::SHAPE_VEHICLE;
		Real halfLength = std::max( 2.8f, hundredth * 0.8f ), halfWidth = halfLength;
		if( building )
		{
			// as large as it stands there, but never too small to find
			const GeometryInfo &geometry = obj->getGeometryInfo();
			const Real major = geometry.getMajorRadius();
			const Real minor = geometry.getGeomType() == GEOMETRY_BOX ? geometry.getMinorRadius() : major;
			const Real least = std::max( 2.6f, hundredth * 0.85f ), most = hundredth * 3.4f;
			shape = RadarPicture::SHAPE_BLOCK;
			halfLength = std::min( std::max( major * pixelsPerUnit, least ), most );
			halfWidth = std::min( std::max( minor * pixelsPerUnit, least ), most );
		}
		else if( obj->isKindOf( KINDOF_AIRCRAFT ) )
		{
			shape = RadarPicture::SHAPE_PLANE;
			halfLength = halfWidth = std::max( 3.5f, hundredth * 1.12f );
		}
		else if( obj->isKindOf( KINDOF_INFANTRY ) )
		{
			shape = RadarPicture::SHAPE_DOT;
			halfLength = halfWidth = std::max( 1.8f, hundredth * 0.46f );
		}

		UnsignedByte r, g, b, a;
		GameGetColorComponents( argbColor, &r, &g, &b, &a );
		if( pass == BUILDING_SHADOWS || pass == UNIT_SHADOWS )
		{
			// GeneralsX @feature Jarrod Strachan 24/12/2026 A soft shadow lifts them off the ground, in place of a black outline.
			Spot under = at;
			under.y += 0.8f;
			const Real more = building ? 1.0f : 0.5f, slim = building ? 1.0f : 0.85f;
			addShape( building ? RadarPicture::SHAPE_BLOCK_SHADOW : RadarPicture::SHAPE_DOT_SHADOW, under, obj->getOrientation(),
				halfLength * slim + more, halfWidth * slim + more, GameMakeColor( 0, 0, 0, a * 7 / 10 ) );
			continue;
		}
		// GeneralsX @tweak Jarrod Strachan 24/12/2026 Buildings are dark plates with an edge in the player's colour, units
		// a light tint of it with a dark rim: they were hard to tell apart where many stood close together.
		const Int tint = building ? 2 : 3;
		const auto lighter = [tint]( UnsignedByte c ) { return static_cast<UnsignedByte>( c + ( 255 - c ) * tint / 10 ); };
		addShape( shape, at, shape == RadarPicture::SHAPE_DOT ? 0.0f : obj->getOrientation(), halfLength, halfWidth,
			GameMakeColor( lighter( r ), lighter( g ), lighter( b ), a ) );
	}
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC METHODS /////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
W3DRadar::W3DRadar() :
	m_fog( SHROUD_PIXELS, SHROUD_PIXELS )
{

	m_terrainTextureFormat = WW3D_FORMAT_UNKNOWN;
	m_terrainImage = nullptr;
	m_terrainTexture = nullptr;
	m_terrainOutdated = FALSE;

	m_shroudTextureFormat = WW3D_FORMAT_UNKNOWN;
	m_shroudImage = nullptr;
	m_shroudTexture = nullptr;
	m_fogCells.x = m_fogCells.y = 0.0f;
	m_fogTime = 0;

	m_shapesTexture = nullptr;
	m_shapes = nullptr;

	m_corner.x = m_corner.y = 0.0f;
	m_size.x = m_size.y = 1.0f;

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
W3DRadar::~W3DRadar()
{

	// delete resources used for the W3D radar
	deleteResources();

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void W3DRadar::xfer( Xfer *xfer )
{
	Radar::xfer(xfer);
}

//-------------------------------------------------------------------------------------------------
/** Radar initialization */
//-------------------------------------------------------------------------------------------------
void W3DRadar::init()
{

	// extending functionality
	Radar::init();

	// gather specific texture format information
	initializeTextureFormats();

	m_terrainTexture = makeTexture( TERRAIN_PIXELS, TERRAIN_PIXELS, m_terrainTextureFormat, &m_terrainImage );
	m_shroudTexture = makeTexture( SHROUD_PIXELS, SHROUD_PIXELS, m_shroudTextureFormat, &m_shroudImage );

	std::vector<uint32_t> pixels;
	RadarPicture::paintShapes( pixels );
	m_shapesTexture = makeTexture( RadarPicture::SHAPES_WIDTH, RadarPicture::SHAPES_HEIGHT, m_shroudTextureFormat, nullptr );
	fillTexture( m_shapesTexture, pixels, RadarPicture::SHAPES_WIDTH, RadarPicture::SHAPES_HEIGHT );
	m_shapes = NEW Render2DClass( m_shapesTexture );

}

//-------------------------------------------------------------------------------------------------
/** Reset the radar to the initial empty state ready for new data */
//-------------------------------------------------------------------------------------------------
void W3DRadar::reset()
{

	// extending functionality, call base class
	Radar::reset();

	// clear our texture data, but do not delete the resources
	SurfaceClass *surface = m_terrainTexture->Get_Surface_Level();
	if( surface )
	{
		surface->Clear();
		REF_PTR_RELEASE(surface);
	}
	m_terrainOutdated = FALSE;

	// don't call Clear(); that wips to transparent. do this instead.
	//gs Dude, it's called CLEARshroud.  It needs to clear the shroud.
	clearShroud();

}

//-------------------------------------------------------------------------------------------------
/** Update */
//-------------------------------------------------------------------------------------------------
void W3DRadar::update()
{

	// extend base class
	Radar::update();

	if( m_terrainOutdated )
		buildTerrainTexture( TheTerrainLogic );

}

//-------------------------------------------------------------------------------------------------
/** Reset the radar for the new map data being given to it */
//-------------------------------------------------------------------------------------------------
void W3DRadar::newMap( TerrainLogic *terrain )
{

	//
	// extending functionality, call the base class ... this will cause a reset of the
	// system which will clear out our textures but not free them
	//
	Radar::newMap( terrain );
	m_fogCells.x = m_fogCells.y = 0.0f; // the cells may lie differently now

	// The roads and bridges of the map come after this, so its picture is made with the first update.
	m_terrainOutdated = terrain != nullptr;

}

// ------------------------------------------------------------------------------------------------
/** What there is to see on the map: ground, water, roads and bridges */
// ------------------------------------------------------------------------------------------------
void W3DRadar::surveyTerrain( TerrainLogic *terrain, RadarPicture::Ground &ground )
{
	ground.width = m_mapExtent.width();
	ground.height = m_mapExtent.height();
	ground.lowest = m_mapExtent.lo.z;
	ground.highest = m_mapExtent.hi.z;
	ground.average = getTerrainAverageZ();
	ground.heightAt = [terrain]( float x, float y ) { return terrain->getGroundHeight( x, y ); };
	ground.waterAt = [terrain]( float x, float y, float &surface ) { return terrain->isUnderwater( x, y, &surface ) != FALSE; };
	ground.water.r = TheWaterTransparency->m_radarColor.red;
	ground.water.g = TheWaterTransparency->m_radarColor.green;
	ground.water.b = TheWaterTransparency->m_radarColor.blue;

	// the colors of the ground, four for every cell of the terrain
	const Int cellsX = std::max( 1, REAL_TO_INT( ground.width / MAP_XY_FACTOR ) ), cellsY = std::max( 1, REAL_TO_INT( ground.height / MAP_XY_FACTOR ) );
	ground.across = cellsX * 2;
	ground.along = cellsY * 2;
	ground.colours.resize( static_cast<size_t>( ground.across ) * ground.along );
	WorldHeightMap *map = TheTerrainRenderObject ? TheTerrainRenderObject->getMap() : nullptr;
	const Int border = map ? map->getBorderSizeInline() : 0;
	for( Int y = 0; y < cellsY; ++y )
	{
		for( Int x = 0; x < cellsX; ++x )
		{
			const UnsignedByte *tile = map ? map->getPointerToTileData( x + border, y + border, 2 ) : nullptr; // (blue, green, red, alpha)
			RGBColor plain;
			if( tile == nullptr )
				TheTerrainVisual->getTerrainColorAt( ( x + 0.5f ) * MAP_XY_FACTOR, ( y + 0.5f ) * MAP_XY_FACTOR, &plain );
			for( Int i = 0; i < 4; ++i )
			{
				RadarPicture::Colour &to = ground.colours[( y * 2 + i / 2 ) * ground.across + x * 2 + i % 2];
				if( tile != nullptr )
					to = { tile[i * 4 + 2] / 255.0f, tile[i * 4 + 1] / 255.0f, tile[i * 4] / 255.0f };
				else
					to = { plain.red, plain.green, plain.blue };
			}
		}
	}

	if( W3DRoadBuffer *roads = TheTerrainRenderObject ? TheTerrainRenderObject->getRoadBuffer() : nullptr )
	{
		std::map<std::string, std::shared_ptr<const RadarPicture::Texels>> textures;
		roads->visitSegments( [&]( const char *texture, const std::vector<VertexFormatXYZDUV1> &corners, const std::vector<UnsignedShort> &indices )
		{
			auto known = textures.find( texture );
			if( known == textures.end() )
				known = textures.emplace( texture, MapPicture::readRoadTexture( texture ) ).first;
			for( size_t i = 0; i + 2 < indices.size(); i += 3 )
			{
				RadarPicture::RoadTriangle triangle;
				triangle.texels = known->second;
				Bool whole = TRUE;
				for( Int k = 0; k < 3; ++k )
				{
					if( indices[i + k] >= corners.size() )
					{
						whole = FALSE;
						break;
					}
					const VertexFormatXYZDUV1 &from = corners[indices[i + k]];
					triangle.corner[k] = { from.x, from.y, from.u1, from.v1 };
				}
				if( whole )
					ground.roads.push_back( triangle );
			}
		} );
	}

	for( Bridge *bridge = terrain->getFirstBridge(); bridge; bridge = bridge->getNext() )
	{
		const BridgeInfo *info = bridge->peekBridgeInfo();
		Object *obj = TheGameLogic->findObjectByID( info->bridgeObjectID );
		const BodyModuleInterface *body = obj ? obj->getBodyModule() : nullptr;
		if( ( body ? body->getDamageState() : info->curDamageState ) == BODY_RUBBLE )
			continue; // it lies in the water

		AsciiString name = bridge->getBridgeTemplateName();
		TerrainRoadType *bridgeTemplate = TheTerrainRoads->findBridge( name );
		DEBUG_ASSERTCRASH( bridgeTemplate, ("W3DRadar::surveyTerrain - Can't find bridge template for '%s'", name.str()) );
		RGBColor color;
		if( bridgeTemplate )
			color = bridgeTemplate->getRadarColor();
		else
			color.setFromInt( 0xffffffff );
		const Coord3D *corner[4] = { &info->fromLeft, &info->fromRight, &info->toRight, &info->toLeft };
		RadarPicture::Bridge to;
		to.z = 0.0f;
		for( Int i = 0; i < 4; ++i )
		{
			to.x[i] = corner[i]->x;
			to.y[i] = corner[i]->y;
			to.z += corner[i]->z * 0.25f;
		}
		to.colour = { color.red, color.green, color.blue };
		ground.bridges.push_back( to );
	}
}

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
void W3DRadar::buildTerrainTexture( TerrainLogic *terrain )
{
	m_terrainOutdated = FALSE;
	if( terrain == nullptr || m_mapExtent.width() <= 0.0f || m_mapExtent.height() <= 0.0f )
		return;

	// GeneralsX @feature Jarrod Strachan 24/12/2026 The ground at a size that is sharp on today's screens, lit
	// from the side, with roads and shores, in place of 128 by 128 points.
	RadarPicture::Ground ground;
	surveyTerrain( terrain, ground );
	std::vector<uint32_t> pixels;
	RadarPicture::paintGround( ground, TERRAIN_PIXELS, TERRAIN_PIXELS, pixels );
	fillTexture( m_terrainTexture, pixels, TERRAIN_PIXELS, TERRAIN_PIXELS );
}

// ------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void W3DRadar::clearShroud()
{
#if ENABLE_CONFIGURABLE_SHROUD
	if (!TheGlobalData->m_shroudOn)
		return;
#endif

	m_fog.clear();
}

// ------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void W3DRadar::setShroudLevel(Int shroudX, Int shroudY, CellShroudStatus setting)
{
#if ENABLE_CONFIGURABLE_SHROUD
	if (!TheGlobalData->m_shroudOn)
		return;
#endif

	W3DShroud* shroud = TheTerrainRenderObject ? TheTerrainRenderObject->getShroud() : nullptr;
	if (!shroud || shroud->getCellWidth() <= 0.0f || shroud->getCellHeight() <= 0.0f)
		return;

	const Real cellsX = m_mapExtent.width() / shroud->getCellWidth(), cellsY = m_mapExtent.height() / shroud->getCellHeight();
	if (cellsX != m_fogCells.x || cellsY != m_fogCells.y)
	{
		m_fogCells.x = cellsX;
		m_fogCells.y = cellsY;
		m_fog.setGrid( cellsX, cellsY );
	}

	//Logic is saying shroud.  We can add alpha levels here in client if needed.
	// W3DShroud is a 0-255 alpha byte.  Logic shroud is a double reference count.
	m_fog.set( shroudX, shroudY, setting == CELLSHROUD_SHROUDED ? 255 : setting == CELLSHROUD_FOGGED ? 127 : 0 );
}

// ------------------------------------------------------------------------------------------------
/** GeneralsX @feature Jarrod Strachan 24/12/2026 The fog of war has soft edges that move smoothly */
// ------------------------------------------------------------------------------------------------
void W3DRadar::updateShroudTexture()
{
	const UnsignedInt now = timeGetTime();
	if( !m_fog.changed() || ( now - m_fogTime < 40 && !m_fog.fresh() ) )
		return;
	m_fog.update( std::min( ( now - m_fogTime ) * 0.001f, 0.1f ) );
	m_fogTime = now;
	const std::vector<uint8_t> &dark = m_fog.dark();
	std::vector<uint32_t> pixels( dark.size() );
	for( size_t i = 0; i < dark.size(); ++i )
		pixels[i] = static_cast<uint32_t>( dark[i] ) << 24;
	fillTexture( m_shroudTexture, pixels, m_fog.width(), m_fog.height() );
}

//-------------------------------------------------------------------------------------------------
/** Actually draw the radar at the screen coordinates provided
	* NOTE about how drawing works: The radar images are computed at samples across the
	* map and are built into a "square" texture area.  At the time of drawing and computing
	* radar<->world coords we consider the "ratio" of width to height of the map dimensions
	* so that when we draw we preserve the aspect ratio of the map and don't squish it in
	* any direction that would cause the map to be distorted.  Extra blank space is drawn
	* around the radar images to keep the whole radar area covered when the map displayed
	* is "long" or "tall" */
//-------------------------------------------------------------------------------------------------
void W3DRadar::draw( Int pixelX, Int pixelY, Int width, Int height )
{
	// if the local player does not have a radar then we can't draw anything
	if( !rts::localPlayerHasRadar() )
		return;

	//
	// given a upper left corner at pixelX|Y and a width and height to draw into, figure out
	// where we should start and end the image so that the final drawn image has the
	// same ratio as the map and isn't stretched or distorted
	//
	ICoord2D ul, lr;
	findDrawPositions( pixelX, pixelY, width, height, &ul, &lr );

	Int scaledWidth = lr.x - ul.x;
	Int scaledHeight = lr.y - ul.y;
	if( scaledWidth <= 0 || scaledHeight <= 0 || m_shapes == nullptr )
		return;
	m_corner.x = ul.x;
	m_corner.y = ul.y;
	m_size.x = scaledWidth;
	m_size.y = scaledHeight;

	// draw black border areas where we need map
	Color fillColor = GameMakeColor( 0, 0, 0, 255 );
	Color lineColor = GameMakeColor( 50, 50, 50, 255 );
	if( m_mapExtent.width()/width >= m_mapExtent.height()/height )
	{

		// draw horizontal bars at top and bottom
		TheDisplay->drawFillRect( pixelX, pixelY, width, ul.y - pixelY - 1, fillColor );
		TheDisplay->drawFillRect( pixelX, lr.y + 1, width, pixelY + height - lr.y - 1, fillColor);
		TheDisplay->drawLine(pixelX, ul.y, pixelX + width, ul.y, 1, lineColor);
		TheDisplay->drawLine(pixelX, lr.y + 1, pixelX + width, lr.y + 1, 1, lineColor);

	}
	else
	{

		// draw vertical bars to the left and right
		TheDisplay->drawFillRect( pixelX, pixelY, ul.x - pixelX - 1, height, fillColor );
		TheDisplay->drawFillRect( lr.x + 1, pixelY, width - (lr.x - pixelX) - 1, height, fillColor );
		TheDisplay->drawLine(ul.x, pixelY, ul.x, pixelY + height, 1, lineColor);
		TheDisplay->drawLine(lr.x + 1, pixelY, lr.x + 1, pixelY + height, 1, lineColor);

	}

	// draw the terrain texture
	TheDisplay->drawImage( m_terrainImage, ul.x, ul.y, lr.x, lr.y );

	// draw the shroud image
#if ENABLE_CONFIGURABLE_SHROUD
	if( TheGlobalData->m_shroudOn )
#else
	if (true)
#endif
	{
		updateShroudTexture();
		TheDisplay->drawImage( m_shroudImage, ul.x, ul.y, lr.x, lr.y );
	}

	// GeneralsX @feature Jarrod Strachan 24/12/2026 Units and buildings are drawn as shapes on the screen, in
	// every frame, in place of points in a small picture that was made anew every sixth frame.
	m_shapes->Set_Coordinate_Range( RectClass( 0, 0, TheDisplay->getWidth(), TheDisplay->getHeight() ) );
	m_shapes->Reset();
	const Player *player = rts::getObservedOrLocalPlayer();
	// (all of a kind of shadow first, so none falls on a neighbour; units over buildings, whosever they are)
	for( const ObjectPass pass : { BUILDING_SHADOWS, BUILDINGS, UNIT_SHADOWS, UNITS } )
	{
		drawObjects( m_objectList, player, pass );
		drawObjects( m_localObjectList, player, pass );
	}
	renderShapes();

	// draw any icons
	drawIcons();

	// draw any radar events
	drawEvents();

	// draw the view region on top of the radar
	drawViewBox();
	renderShapes();

}

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
void W3DRadar::refreshTerrain( TerrainLogic *terrain )
{

	// extend base class
	Radar::refreshTerrain( terrain );

	// rebuild the entire terrain texture
	buildTerrainTexture( terrain );

}


///The following is an "archive" of an attempt to foil the mapshroud hack... saved for later, since it is too close to release to try it


/*
 *
	void W3DRadar::renderObjectList( const RadarObject *listHead, TextureClass *texture )
{

	// sanity
	if( listHead == nullptr || texture == nullptr )
		return;

	// get surface for texture to render into
	SurfaceClass *surface = texture->Get_Surface_Level();

	// loop through all objects and draw
	ICoord2D radarPoint;

	Player *player = rts::getObservedOrLocalPlayer();
	const Int playerIndex = player->getPlayerIndex();

	UnsignedByte minAlpha = 8;

	int pitch;
	void *pBits = surface->Lock(&pitch);
	const unsigned int bytesPerPixel = surface->Get_Bytes_Per_Pixel();

	for( const RadarObject *rObj = listHead; rObj; rObj = rObj->friend_getNext() )
	{
    UnsignedByte h = (UnsignedByte)(rObj->isTemporarilyHidden());
    if ( h )
			continue;

    UnsignedByte a = 0;

		// get object
		const Object *obj = rObj->friend_getObject();
		UnsignedByte r = 1;   // all decoys

		// get the color we're going to draw in
		UnsignedInt c = 0xfe000000;// this is a decoy
    c |= (UnsignedInt)( obj->testStatus( OBJECT_STATUS_STEALTHED ) );//so is this

		// check for shrouded status
		UnsignedByte k =  (UnsignedByte)(obj->getShroudedStatus(playerIndex) > OBJECTSHROUD_PARTIAL_CLEAR);
    if ( k || a)
			continue;	//object is fogged or shrouded, don't render it.

 		//
 		// objects with a local only unit priority will only appear on the radar if they
 		// are controlled by the local player, or if the local player is an observer (cause
		// they are godlike and can see everything)
 		//
 		if( obj->getRadarPriority() == RADAR_PRIORITY_LOCAL_UNIT_ONLY &&
				obj->getControllingPlayer() != player &&
				player->isPlayerActive() )
 			continue;

    UnsignedByte g = c|a;
    UnsignedByte b = h|a;
		// get object position
		const Coord3D *pos = obj->getPosition();

		// compute object position as a radar blip
		radarPoint.x = pos->x / (m_mapExtent.width() / RADAR_CELL_WIDTH);
		radarPoint.y = pos->y / (m_mapExtent.height() / RADAR_CELL_HEIGHT);


		const UnsignedInt framesForTransition = LOGICFRAMES_PER_SECOND;



		// adjust the alpha for stealth units so they "fade/blink" on the radar for the controller
		// if( obj->getRadarPriority() == RADAR_PRIORITY_LOCAL_UNIT_ONLY )
		// ML-- What the heck is this? local-only and neutral-observier-viewed units are stealthy?? Since when?
		// Now it twinkles for any stealthed object, whether locally controlled or neutral-observier-viewed
    c = rObj->getColor();

		if( g & r )
		{
		  Real alphaScale = INT_TO_REAL(TheGameLogic->getFrame() % framesForTransition) / (framesForTransition * 0.5f);
      minAlpha <<= 2; // decoy

 			if ( ( obj->isLocallyControlled() == (Bool)a ) && // another decoy, comparing the return of this non-inline with a local
        !obj->testStatus( OBJECT_STATUS_DISGUISED ) &&
        !obj->testStatus( OBJECT_STATUS_DETECTED ) &&
        ++a != 0 && // The trick is that this increment does not occur unless all three above conditions are true
        minAlpha == 32 &&  // tricksy hobbit decoy
        c != 0 )        // ditto
      {
        g = (UnsignedByte)(rObj->getColor());
        continue;
      }

      a |= k | b;
			GameGetColorComponentsWithCheatSpy( c, &r, &g, &b, &a );//this function does not touch the low order bit in 'a'


			if( alphaScale > 0.0f )
				a = REAL_TO_UNSIGNEDBYTE( ((alphaScale - 1.0f) * (255.0f - minAlpha)) + minAlpha );
			else
				a = REAL_TO_UNSIGNEDBYTE( (alphaScale * (255.0f - minAlpha)) + minAlpha );
			c = GameMakeColor( r, g, b, a );

		}




		// draw the blip, but make sure the points are legal
		if( legalRadarPoint( radarPoint.x, radarPoint.y ) )
			surface->Draw_Pixel( radarPoint.x, radarPoint.y, c, bytesPerPixel, pBits, pitch );

		radarPoint.x++;
		if( legalRadarPoint( radarPoint.x, radarPoint.y ) )
			surface->Draw_Pixel( radarPoint.x, radarPoint.y, c, bytesPerPixel, pBits, pitch );

		radarPoint.y++;
		if( legalRadarPoint( radarPoint.x, radarPoint.y ) )
			surface->Draw_Pixel( radarPoint.x, radarPoint.y, c, bytesPerPixel, pBits, pitch );

		radarPoint.x--;
		if( legalRadarPoint( radarPoint.x, radarPoint.y ) )
			surface->Draw_Pixel( radarPoint.x, radarPoint.y, c, bytesPerPixel, pBits, pitch );




	}

	surface->Unlock();
	REF_PTR_RELEASE(surface);

}


 *
 */
