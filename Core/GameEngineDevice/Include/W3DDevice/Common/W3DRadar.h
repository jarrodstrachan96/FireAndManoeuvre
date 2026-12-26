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

// FILE: W3DRadar.h ///////////////////////////////////////////////////////////////////////////////
// Author: Colin Day, January 2002
// Desc:   W3D radar implementation, this has the necessary device dependent drawing
//				 necessary for the radar

///////////////////////////////////////////////////////////////////////////////////////////////////

#pragma once

// INCLUDES ///////////////////////////////////////////////////////////////////////////////////////
#include "Common/Radar.h"
#include "W3DDevice/Common/W3DRadarPicture.h"
#include "WW3D2/ww3dformat.h"

// FORWARD REFERENCES /////////////////////////////////////////////////////////////////////////////
class TextureClass;
class Render2DClass;
class SurfaceClass;
class TerrainLogic;

// PROTOTYPES /////////////////////////////////////////////////////////////////////////////////////
//-------------------------------------------------------------------------------------------------
/** W3D radar class.  This has the device specific implementation of the radar such as
	* the drawing routines */
//-------------------------------------------------------------------------------------------------
class W3DRadar : public Radar
{

public:

	W3DRadar();
	virtual ~W3DRadar() override;

	virtual void xfer( Xfer *xfer ) override;

	virtual void init() override;																		///< subsystem init
	virtual void update() override;																	///< subsystem update
	virtual void reset() override;																		///< subsystem reset

	virtual void newMap( TerrainLogic *terrain ) override;				///< reset radar for new map

	virtual void draw( Int pixelX, Int pixelY, Int width, Int height ) override;		///< draw the radar

	virtual void clearShroud() override;
	virtual void setShroudLevel(Int x, Int y, CellShroudStatus setting) override; ///< set the shroud level at shroud cell x,y

	virtual void refreshTerrain( TerrainLogic *terrain ) override;

	// (also for the pictures of maps on other screens)
	static TextureClass *makeTexture( Int width, Int height, WW3DFormat format, Image **image );
	static void fillTexture( TextureClass *texture, const std::vector<uint32_t> &argb, Int width, Int height, Int level = 0 );

protected:

	/// a point on the screen, between pixels too
	struct Spot { Real x, y; };

	void initializeTextureFormats();				///< find format to use for the radar texture
	void deleteResources();									///< delete resources used
	static Bool canRenderObject( const RadarObject *rObj, const Player *localPlayer );

	Spot spotOf( const Coord3D *world ) const;										///< where on the screen a place in the world is
	void drawEvents();																						///< draw all of the radar events
	void drawEvent( const RadarEvent &event, Real maxSize );			///< a triangle that spins as it shrinks
	void drawIcons();																							///< draw all of the radar icons
	void drawViewBox();																						///< what the camera sees
	enum ObjectPass { BUILDING_SHADOWS, BUILDINGS, UNIT_SHADOWS, UNITS };
	void drawObjects( const RadarObject *listHead, const Player *player, ObjectPass pass );	///< units and buildings
	void addShape( Int shape, Spot at, Real angle, Real halfLength, Real halfWidth, Color color );
	void addLine( Spot from, Spot to, Real thickness, Color fromColor, Color toColor, const IRegion2D &clip );
	void renderShapes();																					///< shows what was added

	void buildTerrainTexture( TerrainLogic *terrain );	///< create the terrain texture of the radar
	void surveyTerrain( TerrainLogic *terrain, RadarPicture::Ground &ground );
	void updateShroudTexture();


	WW3DFormat m_terrainTextureFormat;						///< format to use for terrain texture
	Image *m_terrainImage;												///< terrain image abstraction for drawing
	TextureClass *m_terrainTexture;								///< terrain background texture
	Bool m_terrainOutdated;												///< the terrain texture has to be made anew

	WW3DFormat m_shroudTextureFormat;							///< format to use for shroud texture
	Image *m_shroudImage;													///< shroud image abstraction for drawing
	TextureClass *m_shroudTexture;								///< shroud texture
	RadarPicture::Fog m_fog;											///< what is in the shroud texture
	Coord2D m_fogCells;														///< how many shroud cells there are across and along the map
	UnsignedInt m_fogTime;												///< when the shroud texture was last changed

	TextureClass *m_shapesTexture;								///< what units, buildings and lines are drawn with
	Render2DClass *m_shapes;											///< collects them, so all go to the screen at once

	Spot m_corner;																///< upper left corner of the map on the screen
	Spot m_size;																	///< size of the map on the screen
};
