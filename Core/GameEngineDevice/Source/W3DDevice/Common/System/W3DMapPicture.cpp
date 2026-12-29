/*
**	Fire & Manoeuvre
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

#include "Common/DataChunk.h"
#include "Common/file.h"
#include "Common/FileSystem.h"
#include "Common/MapObject.h"
#include "Common/MapReaderWriterInfo.h"
#include "Common/TerrainTypes.h"
#include "Common/ThingFactory.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Image.h"
#include "GameClient/MapUtil.h"
#include "GameClient/TerrainRoads.h"
#include "GameClient/Water.h"
#include "W3DDevice/Common/W3DMapPicture.h"
#include "W3DDevice/Common/W3DRadar.h"
#include "W3DDevice/GameClient/TileData.h"
#include "W3DDevice/GameClient/WorldHeightMap.h"
#include "GraphicsDriver/PostFX.h"
#include "WW3D2/ddsfile.h"
#include "WW3D2/texture.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>

#ifdef _WIN32 // (windows.h takes these words for itself)
#undef far
#undef small
#endif

namespace MapPicture
{
namespace
{

enum { PICTURE_PIXELS = 2048, PICTURE_LEVELS = 4, SMALL_PIXELS = 256, LARGE_ONES = 3, OLD_TILE = 64 };

using RadarPicture::Colour;
typedef std::array<Colour, 16> Tile; // four by four colours, the first row at the bottom; a tile covers 2 x 2 cells

struct Blend
{
	Short tile = 0;
	Bool horiz = FALSE, vert = FALSE, right = FALSE, left = FALSE, inverted = FALSE, far = FALSE;
};

struct Water
{
	std::vector<ICoord3D> corners;
	Real lowX = 0, lowY = 0, highX = 0, highY = 0;
};

struct RoadPoint
{
	Real x, y, z;
	Int flags;
	AsciiString name;
};

// What was read from the file.
struct Contents
{
	Int width = 0, height = 0, border = 0;
	ICoord2D playable = { 0, 0 };
	std::vector<UnsignedByte> heights;
	std::vector<Short> tiles, blends, moreBlends;
	std::vector<Tile> colours;
	std::vector<UnsignedByte> known; // (which of the colours there are)
	std::vector<Blend> blendInfo;
	std::vector<Water> water;
	std::vector<RoadPoint> roads;
	std::vector<RadarPicture::Standing> standing;

	Real heightAt( Real x, Real y ) const
	{
		const Real gx = std::min( std::max( x / MAP_XY_FACTOR + border, 0.0f ), width - 1.001f );
		const Real gy = std::min( std::max( y / MAP_XY_FACTOR + border, 0.0f ), height - 1.001f );
		const Int i = REAL_TO_INT( floorf( gx ) ), j = REAL_TO_INT( floorf( gy ) );
		const Int i1 = std::min( i + 1, width - 1 ), j1 = std::min( j + 1, height - 1 );
		const Real u = gx - i, v = gy - j;
		const UnsignedByte *h = heights.data();
		return ( ( h[j * width + i] * ( 1 - u ) + h[j * width + i1] * u ) * ( 1 - v ) + ( h[j1 * width + i] * ( 1 - u ) + h[j1 * width + i1] * u ) * v ) * MAP_HEIGHT_SCALE;
	}

	Bool waterAt( Real x, Real y, Real &surface ) const
	{
		Bool found = FALSE;
		for( const Water &w : water )
		{
			if( x < w.lowX || x > w.highX || y < w.lowY || y > w.highY || ( found && w.corners[0].z <= surface ) )
				continue;
			Bool inside = FALSE;
			for( size_t i = 0, j = w.corners.size() - 1; i < w.corners.size(); j = i++ )
			{
				const ICoord3D &a = w.corners[i], &b = w.corners[j];
				if( ( a.y > y ) != ( b.y > y ) && x < static_cast<Real>( b.x - a.x ) * ( y - a.y ) / ( b.y - a.y ) + a.x )
					inside = !inside;
			}
			if( inside )
			{
				surface = w.corners[0].z;
				found = TRUE;
			}
		}
		return found;
	}
};

// Maps come from other players too: nothing is read on trust.
void need( DataChunkInput &file, size_t bytes )
{
	const Int left = static_cast<Int>( file.getChunkDataSizeLeft() );
	if( left < 0 || static_cast<size_t>( left ) < bytes )
		throw ERROR_CORRUPT_FILE_FORMAT;
}

Int readCount( DataChunkInput &file, Int most )
{
	need( file, sizeof( Int ) );
	const Int count = file.readInt();
	if( count < 0 || count > most )
		throw ERROR_CORRUPT_FILE_FORMAT;
	return count;
}

AsciiString readName( DataChunkInput &file )
{
	need( file, sizeof( UnsignedShort ) );
	const AsciiString name = file.readAsciiString();
	need( file, 0 );
	return name;
}

Bool readHeights( DataChunkInput &file, DataChunkInfo *info, void *userData )
{
	Contents &to = *static_cast<Contents *>( userData );
	if( info->version < K_HEIGHT_MAP_VERSION_3 )
		throw ERROR_CORRUPT_FILE_FORMAT; // (from before the game came out)
	if( !to.heights.empty() || !to.tiles.empty() )
		throw ERROR_CORRUPT_FILE_FORMAT; // (a second one of another size would not fit the tiles)
	need( file, 3 * sizeof( Int ) );
	to.width = file.readInt();
	to.height = file.readInt();
	to.border = file.readInt();
	if( !WorldHeightMap::isValidTotalMapSize( to.width, to.height, to.border ) )
		throw ERROR_CORRUPT_FILE_FORMAT;
	to.playable.x = to.width - 2 * to.border;
	to.playable.y = to.height - 2 * to.border;
	if( info->version >= K_HEIGHT_MAP_VERSION_4 )
	{
		const Int count = readCount( file, 1000 );
		need( file, static_cast<size_t>( count ) * 2 * sizeof( Int ) );
		for( Int i = 0; i < count; ++i )
		{
			file.readInt();
			file.readInt();
		}
	}
	const Int size = readCount( file, to.width * to.height );
	need( file, size );
	if( size != to.width * to.height )
		throw ERROR_CORRUPT_FILE_FORMAT;
	to.heights.resize( size );
	file.readArrayOfBytes( reinterpret_cast<char *>( to.heights.data() ), size );
	return TRUE;
}

// The tiles of a ground, each down to four by four colours. Kept: many maps share them.
const std::vector<Tile> &readGround( const AsciiString &name, Int wanted )
{
	static std::map<std::string, std::vector<Tile>> s_known;
	const std::string key = std::string( name.str() ) + "/" + std::to_string( wanted );
	const auto known = s_known.find( key );
	if( known != s_known.end() )
		return known->second;
	std::vector<Tile> &tiles = s_known[key];

	const TerrainType *terrain = TheTerrainTypes->findTerrain( name );
	if( terrain == nullptr )
		return tiles;
	AsciiString path;
	path.format( "%s%s", TERRAIN_TGA_DIR_PATH, const_cast<TerrainType *>( terrain )->getTexture().str() );
	File *file = TheFileSystem->openFile( path.str(), File::READ | File::BINARY );
	if( file == nullptr )
		return tiles;
	const Int size = file->size();
	std::vector<UnsignedByte> bytes( std::max( size, 0 ) );
	const Bool whole = size > 18 && file->read( bytes.data(), size ) == size;
	file->close();
	if( !whole )
		return tiles;

	const Int kind = bytes[2], width = bytes[12] | bytes[13] << 8, height = bytes[14] | bytes[15] << 8, deep = bytes[16] / 8;
	if( bytes[1] != 0 || ( kind != 2 && kind != 10 ) || ( deep != 3 && deep != 4 ) || width < 1 || height < 1 )
		return tiles;
	// As WorldHeightMap has it: tiles of 64 pixels, or of the new size when that is enough for what the map uses.
	const Int least = std::min( width, height );
	const Int newOnes = least / TILE_PIXEL_EXTENT;
	const Int extent = least % TILE_PIXEL_EXTENT == 0 && newOnes >= 1 && wanted > 0 && wanted <= newOnes * newOnes ? TILE_PIXEL_EXTENT : std::min<Int>( least, OLD_TILE );
	const Int across = std::min( 10, std::min( least / extent, std::max( 1, REAL_TO_INT( floorf( sqrtf( static_cast<Real>( wanted ) ) + 0.001f ) ) ) ) );
	if( across < 1 || extent < 4 )
		return tiles;

	std::vector<Colour> sum( static_cast<size_t>( across ) * across * 16 );
	const Int part = extent / 4;
	size_t at = 18 + bytes[0];
	Int run = 0;
	Bool same = FALSE;
	const UnsignedByte *pixel = nullptr;
	for( Int y = 0; y < across * extent; ++y )
	{
		for( Int x = 0; x < width; ++x )
		{
			Bool fresh = TRUE;
			if( kind == 10 )
			{
				if( run == 0 )
				{
					if( at >= bytes.size() )
						return tiles;
					run = ( bytes[at] & 0x7F ) + 1;
					same = ( bytes[at++] & 0x80 ) != 0;
				}
				else
					fresh = !same;
				--run;
			}
			if( fresh )
			{
				if( at + deep > bytes.size() )
					return tiles;
				pixel = &bytes[at];
				at += deep;
			}
			if( x >= across * extent )
				continue;
			const Int tile = y / extent * across + x / extent;
			const Int row = std::min( 3, y % extent / part ), column = std::min( 3, x % extent / part );
			Colour &to = sum[tile * 16 + row * 4 + column];
			to.r += pixel[2];
			to.g += pixel[1];
			to.b += pixel[0];
		}
	}
	const Real share = 1.0f / ( 255.0f * part * part );
	tiles.resize( static_cast<size_t>( across ) * across );
	Colour all;
	for( const Colour &c : sum )
		all = { all.r + c.r / sum.size(), all.g + c.g / sum.size(), all.b + c.b / sum.size() };
	for( size_t i = 0; i < tiles.size(); ++i )
	{
		Colour mean;
		for( Int k = 0; k < 16; ++k )
		{
			const Colour &c = sum[i * 16 + k];
			mean = { mean.r + c.r / 16, mean.g + c.g / 16, mean.b + c.b / 16 };
		}
		// (near the mean of all its tiles, or their pattern shows as a weave over the whole map)
		for( Int k = 0; k < 16; ++k )
		{
			const Colour &c = sum[i * 16 + k];
			const auto toned = [share]( Real one, Real tile, Real ground ) { return ( one * 0.1f + tile * 0.2f + ground * 0.7f ) * share; };
			tiles[i][k] = { toned( c.r, mean.r, all.r ), toned( c.g, mean.g, all.g ), toned( c.b, mean.b, all.b ) };
		}
	}
	return tiles;
}

void readGrounds( DataChunkInput &file, Int count, Contents *to )
{
	for( Int i = 0; i < count; ++i )
	{
		need( file, ( to != nullptr ? 4 : 3 ) * sizeof( Int ) );
		const Int first = file.readInt(), tiles = file.readInt();
		file.readInt(); // (its width)
		if( to != nullptr )
			file.readInt(); // (not used any more)
		const AsciiString name = readName( file );
		if( to == nullptr )
			continue;
		if( first < 0 || first >= NUM_SOURCE_TILES || tiles < 0 || tiles > NUM_SOURCE_TILES - first )
			throw ERROR_CORRUPT_FILE_FORMAT;
		const std::vector<Tile> &ground = readGround( name, tiles );
		for( size_t k = 0; k < ground.size() && first + k < to->colours.size(); ++k )
		{
			to->colours[first + k] = ground[k];
			to->known[first + k] = 1;
		}
	}
}

Bool readTiles( DataChunkInput &file, DataChunkInfo *info, void *userData )
{
	Contents &to = *static_cast<Contents *>( userData );
	const size_t size = to.heights.size();
	if( size == 0 || static_cast<size_t>( readCount( file, INT_MAX ) ) != size )
		throw ERROR_CORRUPT_FILE_FORMAT;
	const auto grid = [&]( std::vector<Short> &into )
	{
		need( file, size * sizeof( Short ) );
		into.resize( size );
		file.readArrayOfBytes( reinterpret_cast<char *>( into.data() ), static_cast<Int>( size * sizeof( Short ) ) );
	};
	std::vector<Short> cliffs;
	grid( to.tiles );
	grid( to.blends );
	if( info->version >= K_BLEND_TILE_VERSION_6 )
		grid( to.moreBlends );
	if( info->version >= K_BLEND_TILE_VERSION_5 )
		grid( cliffs );
	if( info->version >= K_BLEND_TILE_VERSION_7 )
	{
		std::vector<char> flags( static_cast<size_t>( to.height ) * ( ( to.width + ( info->version == K_BLEND_TILE_VERSION_7 ? 1 : 7 ) ) / 8 ) );
		need( file, flags.size() );
		file.readArrayOfBytes( flags.data(), static_cast<Int>( flags.size() ) );
	}
	need( file, 2 * sizeof( Int ) );
	file.readInt(); // (how many tiles)
	const Int blends = readCount( file, NUM_BLEND_TILES + 1 );
	if( info->version >= K_BLEND_TILE_VERSION_5 )
		readCount( file, INT_MAX ); // (cliffs)
	to.colours.assign( NUM_SOURCE_TILES, Tile() );
	to.known.assign( NUM_SOURCE_TILES, 0 );
	readGrounds( file, readCount( file, NUM_TEXTURE_CLASSES ), &to );
	if( info->version >= K_BLEND_TILE_VERSION_4 )
	{
		readCount( file, INT_MAX ); // (tiles of edges)
		readGrounds( file, readCount( file, NUM_TEXTURE_CLASSES ), nullptr );
	}
	to.blendInfo.resize( std::max( blends, 1 ) );
	for( Int i = 1; i < blends; ++i )
	{
		need( file, 2 * sizeof( Int ) + 5 + ( info->version >= K_BLEND_TILE_VERSION_3 ? 1 : 0 ) + ( info->version >= K_BLEND_TILE_VERSION_4 ? sizeof( Int ) : 0 ) );
		Blend &b = to.blendInfo[i];
		b.tile = static_cast<Short>( file.readInt() );
		b.horiz = file.readByte() != 0;
		b.vert = file.readByte() != 0;
		b.right = file.readByte() != 0;
		b.left = file.readByte() != 0;
		b.inverted = ( file.readByte() & INVERTED_MASK ) != 0;
		if( info->version >= K_BLEND_TILE_VERSION_3 )
			b.far = file.readByte() != 0;
		if( info->version >= K_BLEND_TILE_VERSION_4 )
			file.readInt(); // (an edge of its own)
		if( file.readInt() != FLAG_VAL )
			throw ERROR_CORRUPT_FILE_FORMAT;
	}
	return TRUE; // (what is left is skipped)
}

// Trees, and the buildings that belong to nobody: a mission does not tell here where an enemy's base is.
void addStanding( const AsciiString &name, Real x, Real y, Real angle, std::vector<RadarPicture::Standing> &to )
{
	const ThingTemplate *thing = TheThingFactory != nullptr ? TheThingFactory->findTemplate( name, FALSE ) : nullptr;
	if( thing == nullptr )
		return;
	const Bool tree = thing->isKindOf( KINDOF_SHRUBBERY ) || thing->isKindOf( KINDOF_OPTIMIZED_TREE );
	const AsciiString &side = thing->getDefaultOwningSide();
	if( !tree && ( !thing->isKindOf( KINDOF_STRUCTURE ) || ( side.isNotEmpty() && side.compareNoCase( "Civilian" ) != 0 ) ) )
		return;
	const GeometryInfo &geometry = thing->getTemplateGeometryInfo();
	const Real major = std::min( std::max( geometry.getMajorRadius(), 1.0f ), 300.0f );
	RadarPicture::Standing one;
	one.x = x;
	one.y = y;
	one.turn = angle;
	one.tree = tree != FALSE;
	one.kind = 0;
	for( const char *c = name.str(); *c != 0; ++c )
		one.kind = one.kind * 31 + static_cast<UnsignedByte>( *c );
	if( tree )
	{
		// (what stops a unit is the trunk; the crown is wider)
		AsciiString low = name;
		low.toLower();
		const Bool bush = strstr( low.str(), "bush" ) != nullptr || strstr( low.str(), "shrub" ) != nullptr || strstr( low.str(), "hedge" ) != nullptr;
		one.halfX = one.halfY = bush ? 6.0f : std::min( std::max( major * 1.6f, 10.0f ), 17.0f );
		one.tall = bush ? 6.0f : 26.0f;
	}
	else
	{
		one.halfX = major;
		one.halfY = geometry.getGeomType() == GEOMETRY_BOX ? std::min( std::max( geometry.getMinorRadius(), 1.0f ), 300.0f ) : major;
		one.tall = std::min( std::max( geometry.getMaxHeightAbovePosition(), 4.0f ), 90.0f );
	}
	to.push_back( one );
}

Bool readObject( DataChunkInput &file, DataChunkInfo *, void *userData )
{
	Contents &to = *static_cast<Contents *>( userData );
	need( file, 4 * sizeof( Real ) + sizeof( Int ) );
	RoadPoint point;
	point.x = file.readReal();
	point.y = file.readReal();
	point.z = file.readReal();
	const Real angle = file.readReal();
	point.flags = file.readInt();
	const AsciiString name = readName( file );
	if( ( point.flags & ( FLAG_ROAD_FLAGS | FLAG_BRIDGE_FLAGS ) ) != 0 )
		point.name = name;
	else
	{
		point.flags = 0;
		if( to.standing.size() < 20000 && fabsf( point.x ) < 1.0e5f && fabsf( point.y ) < 1.0e5f && fabsf( angle ) < 1.0e3f )
			addStanding( name, point.x, point.y, angle, to.standing );
	}
	// (every object is kept in its place, for the two ends of a road follow each other)
	if( point.flags != 0 || ( !to.roads.empty() && to.roads.back().flags != 0 ) )
		to.roads.push_back( point );
	return TRUE;
}

Bool readObjects( DataChunkInput &file, DataChunkInfo *info, void *userData )
{
	file.registerParser( "Object", info->label, readObject );
	return file.parse( userData );
}

void addWater( Contents &to, Water &&water )
{
	if( water.corners.size() < 3 )
		return;
	water.lowX = water.highX = water.corners[0].x;
	water.lowY = water.highY = water.corners[0].y;
	for( const ICoord3D &c : water.corners )
	{
		water.lowX = std::min( water.lowX, static_cast<Real>( c.x ) );
		water.highX = std::max( water.highX, static_cast<Real>( c.x ) );
		water.lowY = std::min( water.lowY, static_cast<Real>( c.y ) );
		water.highY = std::max( water.highY, static_cast<Real>( c.y ) );
	}
	to.water.push_back( std::move( water ) );
}

Bool readAreas( DataChunkInput &file, DataChunkInfo *info, void *userData )
{
	Contents &to = *static_cast<Contents *>( userData );
	for( Int left = readCount( file, INT_MAX ); left > 0; --left )
	{
		readName( file );
		if( info->version >= K_TRIGGERS_VERSION_4 )
			readName( file );
		need( file, sizeof( Int ) );
		file.readInt();
		Bool isWater = FALSE;
		if( info->version >= K_TRIGGERS_VERSION_2 )
		{
			need( file, 1 );
			isWater = file.readByte() != 0;
		}
		if( info->version >= K_TRIGGERS_VERSION_3 )
		{
			need( file, 1 + sizeof( Int ) );
			file.readByte();
			file.readInt();
		}
		const Int corners = readCount( file, INT_MAX / 16 );
		need( file, static_cast<size_t>( corners ) * 3 * sizeof( Int ) );
		Water water;
		water.corners.resize( corners );
		for( ICoord3D &c : water.corners )
		{
			c.x = file.readInt();
			c.y = file.readInt();
			c.z = file.readInt();
		}
		if( isWater )
			addWater( to, std::move( water ) );
	}
	return TRUE;
}

// How much of the second ground there is at a place in a cell (0..1 across and up).
// The same slopes as WorldHeightMap::setupAlphaTiles.
Real shareOf( const Blend &b, Real h, Real v )
{
	Real rest = 1.0f;
	if( b.horiz )
		rest = b.inverted ? h : 1.0f - h;
	else if( b.vert )
		rest = b.inverted ? v : 1.0f - v;
	else if( b.right || b.left )
		rest = ( b.right ? 1.0f - h : h ) + ( b.inverted ? v : 1.0f - v ) - ( b.far ? 1.0f : 0.0f );
	return 1.0f - std::min( std::max( rest, 0.0f ), 1.0f );
}

void addColours( const Contents &from, RadarPicture::Ground &ground )
{
	ground.across = from.playable.x * 2;
	ground.along = from.playable.y * 2;
	ground.colours.resize( static_cast<size_t>( ground.across ) * ground.along );
	const auto colourOf = [&from]( Short index, Int part, Colour &to )
	{
		const Int tile = index >> 2;
		if( tile < 0 || tile >= static_cast<Int>( from.colours.size() ) || !from.known[tile] )
			return false;
		to = from.colours[tile][( ( index >> 1 & 1 ) * 2 + part / 2 ) * 4 + ( index & 1 ) * 2 + part % 2];
		return true;
	};
	for( Int y = 0; y < from.playable.y; ++y )
	{
		for( Int x = 0; x < from.playable.x; ++x )
		{
			const size_t cell = static_cast<size_t>( y + from.border ) * from.width + x + from.border;
			for( Int part = 0; part < 4; ++part )
			{
				Colour c = { 0.4f, 0.38f, 0.32f }; // (a ground this computer does not have)
				colourOf( from.tiles[cell], part, c );
				for( const std::vector<Short> *blends : { &from.blends, &from.moreBlends } )
				{
					const Int blend = blends->empty() ? 0 : ( *blends )[cell];
					Colour over;
					if( blend <= 0 || blend >= static_cast<Int>( from.blendInfo.size() ) || !colourOf( from.blendInfo[blend].tile, part, over ) )
						continue;
					const Real k = shareOf( from.blendInfo[blend], ( part % 2 + 0.5f ) * 0.5f, ( part / 2 + 0.5f ) * 0.5f );
					c = { c.r + ( over.r - c.r ) * k, c.g + ( over.g - c.g ) * k, c.b + ( over.b - c.b ) * k };
				}
				ground.colours[static_cast<size_t>( y * 2 + part / 2 ) * ground.across + x * 2 + part % 2] = c;
			}
		}
	}
}

void addRoads( const Contents &from, RadarPicture::Ground &ground )
{
	std::map<std::string, std::shared_ptr<const RadarPicture::Texels>> textures;
	for( size_t i = 0; i + 1 < from.roads.size(); ++i )
	{
		const RoadPoint &a = from.roads[i], &b = from.roads[i + 1];
		const Real dx = b.x - a.x, dy = b.y - a.y, length = sqrtf( dx * dx + dy * dy );
		if( !( length > 0.1f && length < 100000.0f ) )
			continue;
		const Bool road = ( a.flags & FLAG_ROAD_POINT1 ) != 0 && ( b.flags & FLAG_ROAD_POINT2 ) != 0;
		const Bool bridge = ( a.flags & FLAG_BRIDGE_POINT1 ) != 0 && ( b.flags & FLAG_BRIDGE_POINT2 ) != 0;
		TerrainRoadType *kind = road ? TheTerrainRoads->findRoad( a.name ) : bridge ? TheTerrainRoads->findBridge( a.name ) : nullptr;
		if( kind == nullptr )
			continue;
		if( bridge )
		{
			// (its true width is that of its model, which is not worth loading for this)
			const Real half = 19.0f * std::min( std::max( kind->getBridgeScale(), 0.5f ), 3.0f );
			const Real nx = -dy / length * half, ny = dx / length * half;
			const RGBColor colour = kind->getRadarColor();
			RadarPicture::Bridge to;
			const Real x[4] = { a.x + nx, a.x - nx, b.x - nx, b.x + nx }, y[4] = { a.y + ny, a.y - ny, b.y - ny, b.y + ny };
			for( Int k = 0; k < 4; ++k )
			{
				to.x[k] = x[k];
				to.y[k] = y[k];
			}
			to.z = ( from.heightAt( a.x, a.y ) + from.heightAt( b.x, b.y ) ) * 0.5f;
			to.colour = { colour.red, colour.green, colour.blue };
			ground.bridges.push_back( to );
			++i;
			continue;
		}
		const std::string texture = kind->getTexture().str();
		auto known = textures.find( texture );
		if( known == textures.end() )
			known = textures.emplace( texture, readRoadTexture( texture.c_str() ) ).first;
		const Real scale = std::max( kind->getRoadWidth(), 1.0f ), half = kind->getRoadWidthInTexture() * scale * 0.5f;
		const Real nx = -dy / length * half, ny = dx / length * half;
		// (where W3DRoadBuffer has a straight piece of road in the texture)
		const Real middle = 85.0f / 512.0f, side = half / ( scale * 4.0f ), end = length / ( scale * 4.0f );
		const auto triangle = [&]( RadarPicture::RoadCorner p, RadarPicture::RoadCorner q, RadarPicture::RoadCorner r )
		{
			RadarPicture::RoadTriangle to;
			to.corner[0] = p;
			to.corner[1] = q;
			to.corner[2] = r;
			to.texels = known->second;
			ground.roads.push_back( to );
		};
		const RadarPicture::RoadCorner corner[4] = { { a.x + nx, a.y + ny, 0, middle - side }, { a.x - nx, a.y - ny, 0, middle + side },
			{ b.x - nx, b.y - ny, end, middle + side }, { b.x + nx, b.y + ny, end, middle - side } };
		triangle( corner[0], corner[1], corner[2] );
		triangle( corner[0], corner[2], corner[3] );
		// Round ends, where one piece meets the next at an angle.
		for( const RoadPoint *point : { &a, &b } )
		{
			const Real out = point == &a ? -1.0f : 1.0f;
			for( Int k = 0; k < 4; ++k )
			{
				const auto rim = [&]( Int step )
				{
					const Real turn = PI * step / 4.0f, s = sinf( turn ) * out * half / length, c = cosf( turn );
					return RadarPicture::RoadCorner{ point->x + nx * c + dx * s, point->y + ny * c + dy * s, 0, middle - side * c };
				};
				triangle( { point->x, point->y, 0, middle }, rim( k ), rim( k + 1 ) );
			}
		}
		++i;
	}
}

} // namespace

std::shared_ptr<const RadarPicture::Texels> readRoadTexture( const char *name )
{
	if( name == nullptr || strlen( name ) < 5 )
		return nullptr;
	DDSFileClass file( name, 0 );
	if( !file.Is_Available() || !file.Load() || ( file.Get_Format() != WW3D_FORMAT_DXT1 && file.Get_Format() != WW3D_FORMAT_DXT5 ) )
		return nullptr;
	unsigned level = 0;
	while( level + 1 < file.Get_Mip_Level_Count() && file.Get_Width( level ) > 64 && file.Get_Height( level ) > 4 )
		++level;
	auto texels = std::make_shared<RadarPicture::Texels>();
	texels->width = file.Get_Width( level ) & ~3u;
	texels->height = file.Get_Height( level ) & ~3u;
	if( texels->width <= 0 || texels->height <= 0 )
		return nullptr;
	texels->argb.resize( static_cast<size_t>( texels->width ) * texels->height );
	for( Int y = 0; y < texels->height; y += 4 )
		for( Int x = 0; x < texels->width; x += 4 )
			file.Get_4x4_Block( reinterpret_cast<unsigned char *>( &texels->argb[y * texels->width + x] ), texels->width * 4, WW3D_FORMAT_A8R8G8B8, level, x, y );
	return texels;
}

Bool survey( const AsciiString &mapFile, RadarPicture::Ground &ground )
{
	if( TheTerrainTypes == nullptr || TheTerrainRoads == nullptr )
		return FALSE;
	const auto from = std::make_shared<Contents>();
	try
	{
		CachedFileInputStream stream;
		if( !stream.open( mapFile ) )
			return FALSE;
		DataChunkInput file( &stream );
		file.registerParser( "HeightMapData", AsciiString::TheEmptyString, readHeights );
		file.registerParser( "BlendTileData", AsciiString::TheEmptyString, readTiles );
		file.registerParser( "ObjectsList", AsciiString::TheEmptyString, readObjects );
		file.registerParser( "PolygonTriggers", AsciiString::TheEmptyString, readAreas );
		if( !file.parse( from.get() ) || from->heights.empty() || from->tiles.empty() )
			return FALSE;
	}
	catch( ... )
	{
		DEBUG_LOG(( "MapPicture::survey - '%s' cannot be read", mapFile.str() ));
		return FALSE;
	}
	if( from->playable.x < 1 || from->playable.y < 1 )
		return FALSE;

	ground.width = from->playable.x * MAP_XY_FACTOR;
	ground.height = from->playable.y * MAP_XY_FACTOR;
	Int low = 255, high = 0;
	Real sum = 0.0f;
	for( Int y = 0; y < from->playable.y; ++y )
	{
		for( Int x = 0; x < from->playable.x; ++x )
		{
			const Int h = from->heights[static_cast<size_t>( y + from->border ) * from->width + x + from->border];
			low = std::min( low, h );
			high = std::max( high, h );
			sum += h;
		}
	}
	ground.lowest = low * MAP_HEIGHT_SCALE;
	ground.highest = high * MAP_HEIGHT_SCALE;
	ground.average = sum / ( static_cast<Real>( from->playable.x ) * from->playable.y ) * MAP_HEIGHT_SCALE;
	ground.water = { 0.55f, 0.55f, 1.0f };
	if( TheWaterTransparency != nullptr )
		ground.water = { TheWaterTransparency->m_radarColor.red, TheWaterTransparency->m_radarColor.green, TheWaterTransparency->m_radarColor.blue };
	addColours( *from, ground );
	addRoads( *from, ground );
	ground.standing = std::move( from->standing );
	ground.heightAt = [from]( float x, float y ) { return from->heightAt( x, y ); };
	ground.waterAt = [from]( float x, float y, float &surface ) { return from->waterAt( x, y, surface ) != FALSE; };
	return TRUE;
}

namespace
{

// Half the size each way, every pixel the mean of four.
void halve( std::vector<uint32_t> &pixels, Int size )
{
	const Int half = size / 2;
	for( Int y = 0; y < half; ++y )
	{
		for( Int x = 0; x < half; ++x )
		{
			const uint32_t *const p = &pixels[static_cast<size_t>( y * 2 ) * size + x * 2];
			uint32_t mean = 0xFF000000u;
			for( Int shift = 0; shift < 24; shift += 8 )
				mean |= ( ( ( p[0] >> shift & 255 ) + ( p[1] >> shift & 255 ) + ( p[size] >> shift & 255 ) + ( p[size + 1] >> shift & 255 ) + 2 ) / 4 ) << shift;
			pixels[static_cast<size_t>( y ) * half + x] = mean;
		}
	}
	pixels.resize( static_cast<size_t>( half ) * half );
}

// Puts a painted map into a picture, with its smaller sizes for small places on the screen.
void show( Image *image, std::vector<uint32_t> pixels, Int size, Int levels )
{
	TextureClass *texture = MSGNEW("TextureClass") TextureClass( size, size, WW3D_FORMAT_A8R8G8B8, static_cast<MipCountType>( levels ) );
	texture->Get_Filter().Set_U_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_CLAMP );
	texture->Get_Filter().Set_V_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_CLAMP );
	texture->Get_Filter().Set_Mip_Mapping( levels > 1 ? TextureFilterClass::FILTER_TYPE_BEST : TextureFilterClass::FILTER_TYPE_NONE );
	for( Int level = 0; level < levels; ++level )
	{
		if( level > 0 )
			halve( pixels, size >> ( level - 1 ) );
		W3DRadar::fillTexture( texture, pixels, size >> level, size >> level, level );
	}
	// GeneralsX @performance Jarrod Strachan 29/12/2026 It is painted as large as it is ever shown. Enlarging it as well kept
	// an old graphics card busy for ten minutes and more, with the match's own textures waiting behind it.
	GeneralsX::Graphics::keepTextureSize( texture->Peek_D3D_Texture() );
	TextureClass *before = static_cast<TextureClass *>( const_cast<void *>( image->getRawTextureData() ) );
	image->setRawTextureData( texture );
	image->setTextureWidth( size );
	image->setTextureHeight( size );
	REF_PTR_RELEASE( before );
}

struct Painted
{
	Image *image = nullptr;
	std::vector<uint32_t> small; // (what it is brought down to when others are looked at)
	Bool large = FALSE;
};

} // namespace

Image *get( const AsciiString &mapFile )
{
	// (The pictures stay for good, for windows of the menus keep pointing at them, but only the last few keep
	// their full size: that takes over 20 MB each.)
	static std::map<std::string, Painted> s_pictures;
	static std::vector<std::string> s_large; // (the last one asked for at the end)
	if( mapFile.isEmpty() )
		return nullptr;
	AsciiString name = mapFile;
	name.toLower();
	const MapMetaData *map = TheMapCache ? TheMapCache->findMap( name ) : nullptr;
	const std::string key = std::string( name.str() ) + "/" + std::to_string( map ? map->m_CRC : 0 );
	const auto known = s_pictures.find( key );
	if( known != s_pictures.end() && ( known->second.image == nullptr || known->second.large ) )
	{
		const auto place = std::find( s_large.begin(), s_large.end(), key );
		if( place != s_large.end() )
			std::rotate( place, place + 1, s_large.end() );
		return known->second.image;
	}

	Painted &painted = s_pictures[key];
	RadarPicture::Ground ground;
	if( !survey( mapFile, ground ) )
		return painted.image; // (null, and not tried again; or small, if its file has gone since)
	std::vector<uint32_t> pixels;
	RadarPicture::paintAerial( ground, PICTURE_PIXELS, PICTURE_PIXELS, pixels );
	if( painted.image == nullptr )
	{
		TextureClass *none = W3DRadar::makeTexture( 4, 4, WW3D_FORMAT_A8R8G8B8, &painted.image );
		(void)none; // (show() puts the true one in its place)
	}
	show( painted.image, pixels, PICTURE_PIXELS, PICTURE_LEVELS );
	for( Int size = PICTURE_PIXELS; size > SMALL_PIXELS; size /= 2 )
		halve( pixels, size );
	pixels.shrink_to_fit();
	painted.small = std::move( pixels );
	painted.large = TRUE;
	s_large.push_back( key );
	if( s_large.size() > LARGE_ONES )
	{
		Painted &oldest = s_pictures[s_large.front()];
		show( oldest.image, oldest.small, SMALL_PIXELS, 1 );
		oldest.large = FALSE;
		s_large.erase( s_large.begin() );
	}
	return painted.image;
}

} // namespace MapPicture
