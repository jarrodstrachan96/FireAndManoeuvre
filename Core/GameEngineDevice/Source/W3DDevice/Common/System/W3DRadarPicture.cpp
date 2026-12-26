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

// GeneralsX @feature Jarrod Strachan 24/12/2026 The small map's pictures, see W3DRadarPicture.h.

#include "W3DDevice/Common/W3DRadarPicture.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <system_error>
#include <thread>

namespace RadarPicture
{

namespace
{

float clamp01( float v )
{
	return std::min( std::max( v, 0.0f ), 1.0f );
}

float smooth( float from, float to, float v )
{
	const float t = clamp01( ( v - from ) / ( to - from ) );
	return t * t * ( 3.0f - 2.0f * t );
}

Colour mix( const Colour &a, const Colour &b, float t )
{
	return { a.r + ( b.r - a.r ) * t, a.g + ( b.g - a.g ) * t, a.b + ( b.b - a.b ) * t };
}

Colour scaled( const Colour &c, float k )
{
	return { c.r * k, c.g * k, c.b * k };
}

uint32_t packed( const Colour &c )
{
	const auto byte = []( float v ) { return static_cast<uint32_t>( clamp01( v ) * 255.0f + 0.5f ); };
	return 0xFF000000u | ( byte( c.r ) << 16 ) | ( byte( c.g ) << 8 ) | byte( c.b );
}

// Twice the area of a triangle, positive if it goes round against the clock.
float area( float ax, float ay, float bx, float by, float cx, float cy )
{
	return ( bx - ax ) * ( cy - ay ) - ( by - ay ) * ( cx - ax );
}

// Calls at( pixel, share of it covered, b, c ) for every pixel a triangle touches; b and c say where in the
// triangle the pixel is. Positions are in pixels.
template <class At>
void raster( const float ( &x )[3], const float ( &y )[3], int width, int height, At at )
{
	const float whole = area( x[0], y[0], x[1], y[1], x[2], y[2] );
	if( std::fabs( whole ) < 1e-6f )
		return;
	const int x0 = std::max( 0, static_cast<int>( std::floor( std::min( { x[0], x[1], x[2] } ) ) ) );
	const int x1 = std::min( width - 1, static_cast<int>( std::floor( std::max( { x[0], x[1], x[2] } ) ) ) );
	const int y0 = std::max( 0, static_cast<int>( std::floor( std::min( { y[0], y[1], y[2] } ) ) ) );
	const int y1 = std::min( height - 1, static_cast<int>( std::floor( std::max( { y[0], y[1], y[2] } ) ) ) );
	constexpr int fine = 3; // (samples across a pixel)
	for( int py = y0; py <= y1; ++py )
	{
		for( int px = x0; px <= x1; ++px )
		{
			for( int s = 0; s < fine * fine; ++s )
			{
				const float sx = px + ( s % fine + 0.5f ) / fine, sy = py + ( s / fine + 0.5f ) / fine;
				const float b = area( x[0], y[0], sx, sy, x[2], y[2] ) / whole;
				const float c = area( x[0], y[0], x[1], y[1], sx, sy ) / whole;
				if( b >= 0.0f && c >= 0.0f && b + c <= 1.0f )
					at( py * width + px, 1.0f / ( fine * fine ), b, c );
			}
		}
	}
}

struct Covered
{
	Colour sum; // (of colour times share)
	float share = 0.0f;
};

void addRoads( const Ground &ground, int width, int height, std::vector<Covered> &over )
{
	const float kx = width / ground.width, ky = height / ground.height;
	for( const RoadTriangle &road : ground.roads )
	{
		const RoadCorner *const c = road.corner;
		const float x[3] = { c[0].x * kx, c[1].x * kx, c[2].x * kx }, y[3] = { c[0].y * ky, c[1].y * ky, c[2].y * ky };
		const Texels *const t = road.texels.get();
		raster( x, y, width, height, [&]( int pixel, float share, float b, float cc )
		{
			Colour colour = { 0.33f, 0.32f, 0.31f };
			float alpha = 0.9f;
			if( t != nullptr )
			{
				const float a = 1.0f - b - cc;
				const float u = c[0].u * a + c[1].u * b + c[2].u * cc, v = c[0].v * a + c[1].v * b + c[2].v * cc;
				const int tx = std::min( static_cast<int>( ( u - std::floor( u ) ) * t->width ), t->width - 1 );
				const int ty = std::min( static_cast<int>( ( v - std::floor( v ) ) * t->height ), t->height - 1 );
				const uint32_t p = t->argb[ty * t->width + tx];
				colour = { ( ( p >> 16 ) & 255 ) / 255.0f, ( ( p >> 8 ) & 255 ) / 255.0f, ( p & 255 ) / 255.0f };
				alpha = ( p >> 24 ) / 255.0f;
			}
			// (where roads lie over each other: the mean of them)
			const float k = share * alpha;
			Covered &o = over[pixel];
			o.share += k;
			o.sum = { o.sum.r + colour.r * k, o.sum.g + colour.g * k, o.sum.b + colour.b * k };
		} );
	}
}

// Averages each value with its neighbours.
void soften( std::vector<float> &v, int width, int height )
{
	std::vector<float> to( v.size() );
	for( int y = 0; y < height; ++y )
		for( int x = 0; x < width; ++x )
			to[y * width + x] = 0.25f * v[y * width + std::max( x - 1, 0 )] + 0.5f * v[y * width + x] + 0.25f * v[y * width + std::min( x + 1, width - 1 )];
	for( int y = 0; y < height; ++y )
		for( int x = 0; x < width; ++x )
			v[y * width + x] = 0.25f * to[std::max( y - 1, 0 ) * width + x] + 0.5f * to[y * width + x] + 0.25f * to[std::min( y + 1, height - 1 ) * width + x];
}

// Every colour with those beside it: one ground meets the next along the map's squares, which shows in steps.
std::vector<Colour> softened( const std::vector<Colour> &from, int across, int along )
{
	std::vector<Colour> now = from, next( from.size() );
	for( int pass = 0; pass < 4; ++pass )
	{
		const int stepX = pass % 2 == 0 ? 1 : 0, stepY = 1 - stepX;
		for( int y = 0; y < along; ++y )
		{
			for( int x = 0; x < across; ++x )
			{
				const Colour &a = now[std::max( y - stepY, 0 ) * across + std::max( x - stepX, 0 )], &b = now[y * across + x];
				const Colour &c = now[std::min( y + stepY, along - 1 ) * across + std::min( x + stepX, across - 1 )];
				next[y * across + x] = { ( a.r + b.r * 2 + c.r ) * 0.25f, ( a.g + b.g * 2 + c.g ) * 0.25f, ( a.b + b.b * 2 + c.b ) * 0.25f };
			}
		}
		now.swap( next );
	}
	return now;
}

} // namespace

void paintGround( const Ground &ground, int width, int height, std::vector<uint32_t> &pixels )
{
	const size_t count = static_cast<size_t>( width ) * height;
	pixels.assign( count, 0xFF000000u );
	if( ground.width <= 0.0f || ground.height <= 0.0f || ground.across <= 0 || ground.along <= 0 || !ground.heightAt )
		return;
	const float stepX = ground.width / width, stepY = ground.height / height;

	std::vector<float> z( count );
	for( int y = 0; y < height; ++y )
		for( int x = 0; x < width; ++x )
			z[y * width + x] = ground.heightAt( ( x + 0.5f ) * stepX, ( y + 0.5f ) * stepY );
	std::vector<float> shape = z; // (for the light: the bare heights come in steps that would show)
	soften( shape, width, height );
	soften( shape, width, height );

	std::vector<Covered> roads( count );
	addRoads( ground, width, height, roads );

	const std::vector<Colour> colours = softened( ground.colours, ground.across, ground.along );
	const auto colourAt = [&ground, &colours]( float u, float v ) // between the four nearest of the grid
	{
		const float gx = std::min( std::max( u * ground.across - 0.5f, 0.0f ), ground.across - 1.0f );
		const float gy = std::min( std::max( v * ground.along - 0.5f, 0.0f ), ground.along - 1.0f );
		const int x = static_cast<int>( gx ), y = static_cast<int>( gy );
		const int x1 = std::min( x + 1, ground.across - 1 ), y1 = std::min( y + 1, ground.along - 1 );
		const Colour *const c = colours.data();
		return mix( mix( c[y * ground.across + x], c[y * ground.across + x1], gx - x ),
			mix( c[y1 * ground.across + x], c[y1 * ground.across + x1], gx - x ), gy - y );
	};
	// A picture with fewer pixels than the grid has colours takes the mean of several.
	const int fineX = std::min( 4, std::max( 1, static_cast<int>( std::ceil( static_cast<float>( ground.across ) / width ) ) ) );
	const int fineY = std::min( 4, std::max( 1, static_cast<int>( std::ceil( static_cast<float>( ground.along ) / height ) ) ) );

	const float above = std::max( ground.highest - ground.average, 20.0f ), below = std::max( ground.average - ground.lowest, 20.0f );
	std::vector<Colour> picture( count );
	for( int y = 0; y < height; ++y )
	{
		for( int x = 0; x < width; ++x )
		{
			const int at = y * width + x;
			Colour c;
			for( int s = 0; s < fineX * fineY; ++s )
			{
				const Colour one = colourAt( ( x + ( s % fineX + 0.5f ) / fineX ) / width, ( y + ( s / fineX + 0.5f ) / fineY ) / height );
				c = { c.r + one.r, c.g + one.g, c.b + one.b };
			}
			c = scaled( c, 1.0f / ( fineX * fineY ) );
			c = mix( c, scaled( roads[at].sum, 1.0f / std::max( roads[at].share, 1e-4f ) ), clamp01( roads[at].share ) );

			// High ground is paler and low ground darker, and slopes show by the light on them.
			const float up = z[at] - ground.average;
			c = up > 0.0f ? mix( c, { 0.92f, 0.9f, 0.84f }, 0.2f * clamp01( up / above ) ) : scaled( c, 1.0f - 0.32f * clamp01( -up / below ) );
			const int xl = std::max( x - 1, 0 ), xr = std::min( x + 1, width - 1 ), yl = std::max( y - 1, 0 ), yh = std::min( y + 1, height - 1 );
			const float dx = 1.5f * ( shape[y * width + xr] - shape[y * width + xl] ) / ( ( xr - xl ) * stepX );
			const float dy = 1.5f * ( shape[yh * width + x] - shape[yl * width + x] ) / ( ( yh - yl ) * stepY );
			const float light = ( 0.55f * dx - 0.55f * dy + 1.0f ) / std::sqrt( 1.0f + dx * dx + dy * dy );
			c = scaled( c, 1.18f * std::min( std::max( light, 0.45f ), 1.36f ) );

			float surface = 0.0f;
			if( ground.waterAt && ground.waterAt( ( x + 0.5f ) * stepX, ( y + 0.5f ) * stepY, surface ) && surface > z[at] )
			{
				const float deep = surface - z[at];
				const Colour shallow = mix( ground.water, { 0.62f, 0.78f, 0.78f }, 0.22f );
				const Colour water = mix( shallow, scaled( ground.water, 0.55f ), 1.0f - std::exp( -deep / 16.0f ) );
				c = mix( c, water, smooth( 0.0f, 3.5f, deep ) * 0.95f );
			}
			picture[at] = c;
		}
	}

	// Bridges, with a shadow beside them that lifts them off the water.
	std::vector<Covered> over( count ), shadow( count );
	for( const Bridge &b : ground.bridges )
	{
		const float kx = 1.0f / stepX, ky = 1.0f / stepY;
		const float lighter = b.z > ground.average ? 0.2f * clamp01( ( b.z - ground.average ) / above ) : 0.0f;
		const Colour colour = mix( b.colour, { 0.92f, 0.9f, 0.84f }, lighter );
		for( int half = 0; half < 2; ++half )
		{
			const int i = 0, j = half + 1, k = half + 2;
			const float x[3] = { b.x[i] * kx, b.x[j] * kx, b.x[k] * kx }, y[3] = { b.y[i] * ky, b.y[j] * ky, b.y[k] * ky };
			raster( x, y, width, height, [&]( int pixel, float share, float, float )
			{
				over[pixel].share += share;
				over[pixel].sum = colour;
			} );
			const float sx[3] = { x[0] + 1.6f, x[1] + 1.6f, x[2] + 1.6f }, sy[3] = { y[0] - 1.6f, y[1] - 1.6f, y[2] - 1.6f };
			raster( sx, sy, width, height, [&]( int pixel, float share, float, float ) { shadow[pixel].share += share; } );
		}
	}
	for( size_t at = 0; at < count; ++at )
	{
		Colour c = scaled( picture[at], 1.0f - 0.45f * clamp01( shadow[at].share ) );
		c = mix( c, over[at].sum, clamp01( over[at].share ) );
		pixels[at] = packed( c );
	}
}

// ---- from the air

namespace
{

// Calls work( row ) for every row, on several processors. The work must not depend on other rows.
template <class Work>
void eachRow( int rows, const Work &work )
{
#ifndef __EMSCRIPTEN__
	const int crew = std::min( std::max( static_cast<int>( std::thread::hardware_concurrency() ), 1 ), 8 );
#else
	const int crew = 1;
#endif
	std::atomic<int> next( 0 );
	const auto turn = [&]()
	{
		for( int from = next.fetch_add( 16 ); from < rows; from = next.fetch_add( 16 ) )
			for( int y = from; y < std::min( from + 16, rows ); ++y )
				work( y );
	};
	std::vector<std::thread> helpers;
	try
	{
		for( int i = 1; i < crew; ++i )
			helpers.emplace_back( turn );
	}
	catch( const std::system_error & )
	{
		// (no more threads to be had: those there are, and this one, do all of it)
	}
	turn();
	for( std::thread &helper : helpers )
		helper.join();
}

float dice( int x, int y, uint32_t seed )
{
	uint32_t h = static_cast<uint32_t>( x ) * 374761393u + static_cast<uint32_t>( y ) * 668265263u + seed * 2246822519u;
	h = ( h ^ ( h >> 13 ) ) * 1274126177u;
	return static_cast<float>( ( h ^ ( h >> 16 ) ) & 0xFFFFu ) / 65535.0f;
}

// Smooth noise around 0, from -1 to 1.
float noise( float x, float y, uint32_t seed )
{
	const float fx = std::floor( x ), fy = std::floor( y );
	const int i = static_cast<int>( fx ), j = static_cast<int>( fy );
	float u = x - fx, v = y - fy;
	u = u * u * ( 3.0f - 2.0f * u );
	v = v * v * ( 3.0f - 2.0f * v );
	const float a = dice( i, j, seed ), b = dice( i + 1, j, seed ), c = dice( i, j + 1, seed ), d = dice( i + 1, j + 1, seed );
	return 2.0f * ( ( a + ( b - a ) * u ) * ( 1.0f - v ) + ( c + ( d - c ) * u ) * v ) - 1.0f;
}

// Heights of the ground through a smooth curve: straight lines between its points would show as facets.
void curvedHeights( const Ground &ground, int width, int height, std::vector<float> &z )
{
	constexpr float cell = 10.0f; // (the map's own)
	const int across = static_cast<int>( ground.width / cell ) + 4, along = static_cast<int>( ground.height / cell ) + 4;
	std::vector<float> grid( static_cast<size_t>( across ) * along );
	for( int y = 0; y < along; ++y )
		for( int x = 0; x < across; ++x )
			grid[y * across + x] = ground.heightAt( ( x - 1 ) * cell, ( y - 1 ) * cell );
	const auto weights = []( float f, float ( &w )[4] )
	{
		const float g = 1.0f - f;
		w[0] = g * g * g / 6.0f;
		w[1] = ( 3.0f * f * f * f - 6.0f * f * f + 4.0f ) / 6.0f;
		w[2] = ( 3.0f * g * g * g - 6.0f * g * g + 4.0f ) / 6.0f;
		w[3] = f * f * f / 6.0f;
	};
	eachRow( height, [&]( int y )
	{
		const float gy = ( y + 0.5f ) / height * ground.height / cell + 1.0f;
		const int j = static_cast<int>( gy );
		float wy[4], wx[4];
		weights( gy - j, wy );
		std::vector<float> row( across, 0.0f );
		for( int k = 0; k < 4; ++k )
			for( int x = 0; x < across; ++x )
				row[x] += wy[k] * grid[std::min( std::max( j - 1 + k, 0 ), along - 1 ) * across + x];
		for( int x = 0; x < width; ++x )
		{
			const float gx = ( x + 0.5f ) / width * ground.width / cell + 1.0f;
			const int i = static_cast<int>( gx );
			weights( gx - i, wx );
			float sum = 0.0f;
			for( int k = 0; k < 4; ++k )
				sum += wx[k] * row[std::min( std::max( i - 1 + k, 0 ), across - 1 )];
			z[y * width + x] = sum;
		}
	} );
}

// How deep the water stands at each pixel; 0: none.
void waterDepths( const Ground &ground, int width, int height, const std::vector<float> &z, std::vector<float> &deep )
{
	if( !ground.waterAt )
		return;
	// Asked at the corners of blocks first: most blocks are all water or all dry.
	constexpr int block = 8;
	const int across = ( width + block - 1 ) / block + 1, along = ( height + block - 1 ) / block + 1;
	const float stepX = ground.width / width, stepY = ground.height / height;
	constexpr float dry = -1.0e6f;
	std::vector<float> corner( static_cast<size_t>( across ) * along, dry );
	eachRow( along, [&]( int y )
	{
		for( int x = 0; x < across; ++x )
		{
			float surface = 0.0f;
			if( ground.waterAt( std::min( x * block + 0.5f, width - 0.5f ) * stepX, std::min( y * block + 0.5f, height - 0.5f ) * stepY, surface ) )
				corner[y * across + x] = surface;
		}
	} );
	eachRow( height, [&]( int y )
	{
		for( int x = 0; x < width; ++x )
		{
			const float *const c = &corner[y / block * across + x / block];
			float surface = c[0];
			if( ( c[1] != surface || c[across] != surface || c[across + 1] != surface ) && !ground.waterAt( ( x + 0.5f ) * stepX, ( y + 0.5f ) * stepY, surface ) )
				surface = dry;
			deep[y * width + x] = std::max( surface - z[y * width + x], 0.0f );
		}
	} );
}

struct Cover
{
	Colour colour;
	float share = 0.0f;
};

// Trees and buildings: what is seen of them, and how high they reach, for their shadows.
void addStanding( const Ground &ground, int width, int height, const std::vector<float> &z, std::vector<float> &top, std::vector<Cover> &cover )
{
	static const Colour roofs[] = { { 0.56f, 0.52f, 0.46f }, { 0.44f, 0.44f, 0.45f }, { 0.55f, 0.36f, 0.28f }, { 0.66f, 0.62f, 0.54f }, { 0.36f, 0.40f, 0.43f }, { 0.50f, 0.44f, 0.36f } };
	const float stepX = ground.width / width, stepY = ground.height / height;
	for( const Standing &s : ground.standing )
	{
		const float reach = s.tree ? s.halfX * 1.25f : std::hypot( s.halfX, s.halfY ) + stepX;
		const int x0 = std::max( static_cast<int>( ( s.x - reach ) / stepX ), 0 ), x1 = std::min( static_cast<int>( ( s.x + reach ) / stepX ) + 1, width - 1 );
		const int y0 = std::max( static_cast<int>( ( s.y - reach ) / stepY ), 0 ), y1 = std::min( static_cast<int>( ( s.y + reach ) / stepY ) + 1, height - 1 );
		if( x0 > x1 || y0 > y1 )
			continue;
		const int seedX = static_cast<int>( s.x ), seedY = static_cast<int>( s.y );
		const float c = std::cos( s.turn ), n = std::sin( s.turn ), one = std::max( stepX, stepY );
		const float base = z[std::min( std::max( static_cast<int>( s.y / stepY ), 0 ), height - 1 ) * width + std::min( std::max( static_cast<int>( s.x / stepX ), 0 ), width - 1 )];
		const float tone = 0.8f + 0.4f * dice( seedX, seedY, 3 ), warm = dice( seedX, seedY, 4 );
		const Colour roof = scaled( roofs[s.kind % 6u], 0.92f + 0.16f * dice( static_cast<int>( s.kind ), 0, 5 ) );
		for( int y = y0; y <= y1; ++y )
		{
			for( int x = x0; x <= x1; ++x )
			{
				const float dx = ( x + 0.5f ) * stepX - s.x, dy = ( y + 0.5f ) * stepY - s.y;
				Cover &to = cover[y * width + x];
				float &up = top[y * width + x];
				Colour colour;
				float share, high;
				if( s.tree )
				{
					// A crown of clumps, bright towards the sun.
					const float away = std::hypot( dx, dy ), edge = s.halfX * ( 1.0f + 0.22f * noise( s.x + dx / s.halfX * 2.1f, s.y + dy / s.halfX * 2.1f, 6 ) );
					share = clamp01( ( edge - away ) / one + 0.5f );
					const float round = std::sqrt( std::max( 1.0f - away * away / ( edge * edge ), 0.0f ) );
					const float clump = noise( s.x + dx / s.halfX * 3.7f, s.y + dy / s.halfX * 3.7f, 7 );
					const float light = 0.62f + 0.3f * round + 0.34f * ( dy - dx ) / ( edge * 1.5f ) + 0.16f * clump;
					colour = scaled( mix( { 0.17f, 0.24f, 0.10f }, { 0.27f, 0.29f, 0.12f }, warm ), tone * std::max( light, 0.3f ) );
					high = base + s.tall * ( 0.35f + 0.65f * round );
				}
				else
				{
					const float along = dx * c + dy * n, side = dy * c - dx * n;
					const float in = std::min( s.halfX - std::fabs( along ), s.halfY - std::fabs( side ) );
					share = clamp01( in / one + 0.5f );
					// A parapet around a flat roof, lit where it faces the sun.
					const float rim = 1.0f - smooth( one * 0.8f, one * 2.0f, in );
					const bool lit = std::fabs( s.halfX - std::fabs( along ) ) < std::fabs( s.halfY - std::fabs( side ) ) ? ( along * ( n - c ) > 0.0f ) : ( side * ( c + n ) > 0.0f );
					colour = scaled( roof, 1.0f + rim * ( lit ? 0.28f : -0.3f ) + 0.05f * noise( along * 0.11f, side * 0.11f, s.kind ) );
					high = base + s.tall;
				}
				if( share <= 0.0f || ( to.share > 0.6f && high < up ) )
					continue;
				to.colour = to.share > 0.0f ? mix( to.colour, colour, share ) : colour;
				to.share = std::max( to.share, share );
				if( share > 0.5f )
					up = std::max( up, high );
			}
		}
	}
}

// The mean height over a wide square about each point of a coarse grid: what lies below it gets less of the sky.
std::vector<float> wideMeans( const std::vector<float> &z, int width, int height, int coarse, int reach, int &across, int &along )
{
	across = width / coarse;
	along = height / coarse;
	std::vector<double> sums( static_cast<size_t>( across + 1 ) * ( along + 1 ), 0.0 );
	for( int y = 0; y < along; ++y )
	{
		double row = 0.0;
		for( int x = 0; x < across; ++x )
		{
			row += z[static_cast<size_t>( y * coarse + coarse / 2 ) * width + x * coarse + coarse / 2];
			sums[( y + 1 ) * ( across + 1 ) + x + 1] = sums[y * ( across + 1 ) + x + 1] + row;
		}
	}
	std::vector<float> means( static_cast<size_t>( across ) * along );
	for( int y = 0; y < along; ++y )
	{
		for( int x = 0; x < across; ++x )
		{
			const int x0 = std::max( x - reach, 0 ), x1 = std::min( x + reach + 1, across ), y0 = std::max( y - reach, 0 ), y1 = std::min( y + reach + 1, along );
			means[y * across + x] = static_cast<float>( ( sums[y1 * ( across + 1 ) + x1] - sums[y0 * ( across + 1 ) + x1] - sums[y1 * ( across + 1 ) + x0] + sums[y0 * ( across + 1 ) + x0] ) / ( ( x1 - x0 ) * ( y1 - y0 ) ) );
		}
	}
	return means;
}

} // namespace

void paintAerial( const Ground &ground, int width, int height, std::vector<uint32_t> &pixels )
{
	const size_t count = static_cast<size_t>( width ) * height;
	pixels.assign( count, 0xFF000000u );
	if( ground.width <= 0.0f || ground.height <= 0.0f || ground.across <= 0 || ground.along <= 0 || !ground.heightAt || width < 16 || height < 16 )
		return;
	const float stepX = ground.width / width, stepY = ground.height / height, step = std::hypot( stepX, stepY );

	std::vector<float> z( count ), deep( count, 0.0f );
	curvedHeights( ground, width, height, z );
	waterDepths( ground, width, height, z, deep );
	std::vector<Covered> roads( count );
	addRoads( ground, width, height, roads );

	std::vector<float> top( count );
	for( size_t i = 0; i < count; ++i )
		top[i] = z[i] + deep[i]; // (shadows fall on the water, not on its bed)
	const std::vector<float> flat = top;
	std::vector<Cover> cover( count );
	addStanding( ground, width, height, z, top, cover );
	const auto along = [&]( const Bridge &b, auto to )
	{
		const float kx = 1.0f / stepX, ky = 1.0f / stepY;
		for( int half = 0; half < 2; ++half )
		{
			const int i = 0, j = half + 1, k = half + 2;
			const float x[3] = { b.x[i] * kx, b.x[j] * kx, b.x[k] * kx }, y[3] = { b.y[i] * ky, b.y[j] * ky, b.y[k] * ky };
			raster( x, y, width, height, to );
		}
	};
	std::vector<float> bridged( ground.bridges.empty() ? 0 : count, 0.0f );
	for( const Bridge &b : ground.bridges )
	{
		const float deck = b.z + 4.0f;
		along( b, [&]( int pixel, float share, float, float )
		{
			bridged[pixel] = std::min( bridged[pixel] + share, 1.0f );
			cover[pixel].colour = scaled( mix( b.colour, { 0.52f, 0.5f, 0.47f }, 0.75f ), 1.0f );
			cover[pixel].share = std::max( cover[pixel].share, bridged[pixel] );
			top[pixel] = std::max( top[pixel], deck );
		} );
	}

	// The sun stands low in the top left. How high its shadow reaches is handed on from pixel to pixel, away from it.
	const float drop = 0.72f * step;
	std::vector<float> dark = top;
	for( int y = height - 2; y >= 0; --y )
		for( int x = 1; x < width; ++x )
			dark[y * width + x] = std::max( dark[y * width + x], dark[( y + 1 ) * width + x - 1] - drop );

	int meansX = 0, meansY = 0;
	constexpr int coarse = 8;
	const std::vector<float> means = wideMeans( flat, width, height, coarse, std::max( static_cast<int>( 70.0f / ( stepX * coarse ) ), 1 ), meansX, meansY );

	const float range = std::max( ground.highest - ground.lowest, 40.0f );
	eachRow( height, [&]( int y )
	{
		for( int x = 0; x < width; ++x )
		{
			const int at = y * width + x;
			const float wx = ( x + 0.5f ) * stepX, wy = ( y + 0.5f ) * stepY;

			// One ground meets the next along squares of the map: the place looked up wanders a little.
			const float bendX = 7.0f * noise( wx / 23.0f, wy / 23.0f, 11 ) + 4.0f * noise( wx / 8.0f, wy / 8.0f, 12 );
			const float bendY = 7.0f * noise( wx / 23.0f, wy / 23.0f, 13 ) + 4.0f * noise( wx / 8.0f, wy / 8.0f, 14 );
			const float gx = std::min( std::max( ( wx + bendX ) / ground.width * ground.across - 0.5f, 0.0f ), ground.across - 1.0f );
			const float gy = std::min( std::max( ( wy + bendY ) / ground.height * ground.along - 0.5f, 0.0f ), ground.along - 1.0f );
			const int cx = static_cast<int>( gx ), cy = static_cast<int>( gy );
			const int cx1 = std::min( cx + 1, ground.across - 1 ), cy1 = std::min( cy + 1, ground.along - 1 );
			const Colour *const g = ground.colours.data();
			Colour c = mix( mix( g[cy * ground.across + cx], g[cy * ground.across + cx1], gx - cx ), mix( g[cy1 * ground.across + cx], g[cy1 * ground.across + cx1], gx - cx ), gy - cy );

			// Patches and grain, as growth and dirt give any ground.
			const float patches = noise( wx / 160.0f, wy / 160.0f, 15 ) * 0.5f + noise( wx / 52.0f, wy / 52.0f, 16 ) * 0.5f;
			const float grain = noise( wx / 11.0f, wy / 11.0f, 17 ) * 0.5f + noise( wx / 4.5f, wy / 4.5f, 18 ) * 0.5f;
			c = scaled( c, 1.0f + 0.11f * patches + 0.13f * grain );

			const int xl = std::max( x - 1, 0 ), xr = std::min( x + 1, width - 1 ), yl = std::max( y - 1, 0 ), yh = std::min( y + 1, height - 1 );
			float dx = ( z[y * width + xr] - z[y * width + xl] ) / ( ( xr - xl ) * stepX );
			float dy = ( z[yh * width + x] - z[yl * width + x] ) / ( ( yh - yl ) * stepY );
			const float steep = std::sqrt( dx * dx + dy * dy );

			// Bare rock where nothing holds, in ledges along the slope.
			const float rock = smooth( 0.6f, 1.25f, steep + 0.25f * grain );
			if( rock > 0.0f )
			{
				const float ledge = noise( z[at] / 3.2f + 1.5f * noise( wx / 30.0f, wy / 30.0f, 19 ), ( wx + wy ) / 60.0f, 20 );
				const Colour stone = scaled( mix( { 0.47f, 0.43f, 0.37f }, c, 0.35f ), 1.0f + 0.3f * ledge + 0.16f * grain );
				c = mix( c, stone, rock );
				dx += rock * 0.35f * ledge;
				dy -= rock * 0.35f * ledge;
			}
			const float road = clamp01( roads[at].share );
			if( road > 0.0f )
				c = mix( c, scaled( roads[at].sum, 1.0f / roads[at].share ), road );

			float sun = std::max( ( 0.5f * dx - 0.5f * dy + 0.6f ) / std::sqrt( 1.0f + dx * dx + dy * dy ), 0.0f ) / 0.6f;
			const float shine = deep[at];
			if( shine > 0.0f )
			{
				const float ripples = noise( wx / 9.0f + wy / 30.0f, wy / 5.0f, 21 ) * 0.6f + noise( wx / 40.0f, wy / 40.0f, 22 ) * 0.4f;
				const Colour body = scaled( mix( ground.water, { 0.05f, 0.15f, 0.2f }, 0.45f ), 0.8f );
				const Colour shallow = mix( mix( c, { 0.3f, 0.46f, 0.44f }, 0.6f ), body, 0.2f );
				const Colour water = scaled( mix( shallow, body, 1.0f - std::exp( -shine / 9.0f ) ), 1.0f + 0.07f * ripples );
				c = mix( scaled( c, 0.72f ), water, smooth( 0.0f, 2.5f, shine ) );
				// Foam, broken up, where it runs out on the shore.
				const float foam = smooth( 0.1f, 0.8f, shine ) * ( 1.0f - smooth( 1.0f, 2.6f, shine ) );
				c = mix( c, { 0.78f, 0.82f, 0.8f }, 0.3f * foam * clamp01( 0.55f + grain ) );
				sun += ( 1.0f - sun ) * smooth( 0.0f, 3.0f, shine );
			}

			const Cover &over = cover[at];
			if( over.share > 0.0f )
			{
				c = mix( c, over.colour, over.share );
				sun += ( 1.0f - sun ) * over.share;
			}

			// The shadow's edge is soft, more so far from what throws it.
			const float shaded = smooth( 0.0f, 1.5f + 2.0f * step, dark[at] - top[at] );
			const float mx = std::min( std::max( static_cast<float>( x ) / coarse - 0.5f, 0.0f ), meansX - 1.001f ), my = std::min( std::max( static_cast<float>( y ) / coarse - 0.5f, 0.0f ), meansY - 1.001f );
			const int ix = static_cast<int>( mx ), iy = static_cast<int>( my );
			const float *const m = &means[iy * meansX + ix];
			const float around = ( m[0] * ( 1 - mx + ix ) + m[1] * ( mx - ix ) ) * ( 1 - my + iy ) + ( m[meansX] * ( 1 - mx + ix ) + m[meansX + 1] * ( mx - ix ) ) * ( my - iy );
			const float open = std::min( std::max( 1.0f + ( top[at] - around ) / 70.0f, 0.62f ), 1.12f );
			const float direct = std::min( sun, 1.75f ) * ( 1.0f - 0.92f * shaded );
			const Colour light = { 0.30f * open + 0.76f * direct, 0.33f * open + 0.71f * direct, 0.40f * open + 0.60f * direct };
			c = { c.r * light.r, c.g * light.g, c.b * light.b };

			// High ground a little lighter; then depth and colour, as a print has it.
			c = scaled( c, 0.94f + 0.12f * ( z[at] - ground.lowest ) / range );
			const float grey = 0.3f * c.r + 0.59f * c.g + 0.11f * c.b;
			const auto print = [grey]( float v )
			{
				v = std::max( grey + ( v - grey ) * 1.12f, 0.0f );
				return v * ( 0.72f + 0.62f * v ) / ( 0.8f + 0.45f * v * v );
			};
			pixels[at] = packed( { print( c.r ), print( c.g ), print( c.b ) } );
		}
	} );
}

// ---- fog

Fog::Fog( int width, int height ) :
	m_width( width ),
	m_height( height ),
	m_wanted( static_cast<size_t>( width ) * height, 0 ),
	m_shown( static_cast<size_t>( width ) * height, 0 )
{
}

// Each pixel is a mean of four cells by a cubic curve, so no cell's corners are left.
void Fog::mixes( std::vector<Mix> &to, int pixels, float cells, int count )
{
	to.resize( pixels );
	for( int i = 0; i < pixels; ++i )
	{
		const float at = std::min( ( i + 0.5f ) / pixels * cells, static_cast<float>( count ) ) - 0.5f;
		const float whole = std::floor( at ), f = at - whole, g = 1.0f - f;
		to[i].from = static_cast<int>( whole ) - 1;
		to[i].weight[0] = g * g * g / 6.0f;
		to[i].weight[1] = ( 3.0f * f * f * f - 6.0f * f * f + 4.0f ) / 6.0f;
		to[i].weight[2] = ( 3.0f * g * g * g - 6.0f * g * g + 4.0f ) / 6.0f;
		to[i].weight[3] = f * f * f / 6.0f;
	}
}

void Fog::setGrid( float cellsX, float cellsY )
{
	const int across = std::max( 1, static_cast<int>( std::ceil( cellsX - 0.001f ) ) );
	const int along = std::max( 1, static_cast<int>( std::ceil( cellsY - 0.001f ) ) );
	m_across = across;
	m_along = along;
	m_cells.assign( static_cast<size_t>( across ) * along, 0 );
	mixes( m_mixX, m_width, cellsX, across );
	mixes( m_mixY, m_height, cellsY, along );
	m_rows.resize( static_cast<size_t>( along ) * m_width );
	m_changed = m_fresh = true;
}

void Fog::clear()
{
	std::fill( m_cells.begin(), m_cells.end(), 0 );
	m_changed = m_fresh = true;
}

void Fog::set( int x, int y, uint8_t dark )
{
	if( x < 0 || y < 0 || x >= m_across || y >= m_along )
		return;
	uint8_t &cell = m_cells[y * m_across + x];
	m_changed = m_changed || cell != dark;
	cell = dark;
}

void Fog::update( float seconds )
{
	if( m_changed && m_across > 0 )
	{
		// (first among the cells themselves, or a slanting edge would show as steps)
		std::vector<float> cells( m_cells.begin(), m_cells.end() );
		soften( cells, m_across, m_along );
		for( int y = 0; y < m_along; ++y )
		{
			const float *const row = &cells[y * m_across];
			for( int x = 0; x < m_width; ++x )
			{
				const Mix &m = m_mixX[x];
				float sum = 0.0f;
				for( int k = 0; k < 4; ++k )
					sum += m.weight[k] * row[std::min( std::max( m.from + k, 0 ), m_across - 1 )];
				m_rows[y * m_width + x] = sum;
			}
		}
		for( int y = 0; y < m_height; ++y )
		{
			const Mix &m = m_mixY[y];
			const float *row[4];
			for( int k = 0; k < 4; ++k )
				row[k] = &m_rows[static_cast<size_t>( std::min( std::max( m.from + k, 0 ), m_along - 1 ) ) * m_width];
			for( int x = 0; x < m_width; ++x )
				m_wanted[y * m_width + x] = static_cast<uint8_t>( m.weight[0] * row[0][x] + m.weight[1] * row[1][x] + m.weight[2] * row[2][x] + m.weight[3] * row[3][x] + 0.5f );
		}
	}
	if( m_fresh )
	{
		m_shown = m_wanted;
		m_moving = false;
	}
	else if( m_changed || m_moving )
	{
		const int share = std::min( std::max( static_cast<int>( ( 1.0f - std::exp( -seconds / 0.14f ) ) * 256.0f ), 1 ), 256 );
		m_moving = false;
		for( size_t i = 0; i < m_shown.size(); ++i )
		{
			const int left = m_wanted[i] - m_shown[i];
			if( left == 0 )
				continue;
			const int step = left * share / 256;
			m_shown[i] = static_cast<uint8_t>( m_shown[i] + ( step != 0 ? step : ( left > 0 ? 1 : -1 ) ) );
			m_moving = m_moving || m_shown[i] != m_wanted[i];
		}
	}
	m_changed = m_fresh = false;
}

// ---- shapes

namespace
{

// (About as large as they are on the screen: larger ones lose their fine edges when they are made small.)
struct Drawn
{
	int x, y, size; // its square in the picture
	float half;     // half of the shape's length, in pixels
	float soft;     // how far a shadow fades out
};

const Drawn kDrawn[SHAPE_COUNT] = {
	{ 0, 0, 32, 10.0f, 0.0f }, { 32, 0, 24, 6.0f, 0.0f }, { 56, 0, 24, 8.0f, 0.0f }, { 80, 0, 24, 9.0f, 0.0f },
	{ 56, 32, 16, 0.0f, 0.0f }, { 0, 32, 32, 10.0f, 5.5f }, { 32, 32, 24, 6.0f, 5.5f } };

// How far a point is outside a box with round corners; negative inside.
float outsideBox( float x, float y, float halfX, float halfY, float corner )
{
	const float dx = std::fabs( x ) - halfX + corner, dy = std::fabs( y ) - halfY + corner;
	return std::hypot( std::max( dx, 0.0f ), std::max( dy, 0.0f ) ) + std::min( std::max( dx, dy ), 0.0f ) - corner;
}

// The same for an outline of straight sides, its corners rounded off by so much.
template <size_t N>
float outsideOutline( float x, float y, const float ( &corner )[N][2], float half, float round )
{
	float nearest = 1.0e9f;
	bool inside = false;
	for( size_t i = 0, j = N - 1; i < N; j = i++ )
	{
		const float ax = corner[i][0] * half, ay = corner[i][1] * half;
		const float ex = corner[j][0] * half - ax, ey = corner[j][1] * half - ay;
		const float t = clamp01( ( ( x - ax ) * ex + ( y - ay ) * ey ) / ( ex * ex + ey * ey ) );
		nearest = std::min( nearest, std::hypot( x - ax - ex * t, y - ay - ey * t ) );
		if( ( ay > y ) != ( ay + ey > y ) && x < ex * ( y - ay ) / ey + ax )
			inside = !inside;
	}
	return ( inside ? -nearest : nearest ) - round;
}

const float kVehicle[5][2] = { { 0.92f, 0.0f }, { 0.22f, 0.56f }, { -0.86f, 0.56f }, { -0.86f, -0.56f }, { 0.22f, -0.56f } };
const float kPlane[4][2] = { { 0.95f, 0.0f }, { -0.82f, 0.78f }, { -0.42f, 0.0f }, { -0.82f, -0.78f } };

float outside( Shape shape, float x, float y, float half )
{
	switch( shape )
	{
		case SHAPE_BLOCK:
		case SHAPE_BLOCK_SHADOW:
			return outsideBox( x, y, half, half, 2.6f );
		case SHAPE_VEHICLE:
			return outsideOutline( x, y, kVehicle, half, 0.8f );
		case SHAPE_PLANE:
			return outsideOutline( x, y, kPlane, half, 0.5f );
		default:
			return std::hypot( x, y ) - half;
	}
}

} // namespace

void paintShapes( std::vector<uint32_t> &pixels )
{
	// (white where there is nothing, or the edges would take on a dark tint where pixels are mixed)
	pixels.assign( SHAPES_WIDTH * SHAPES_HEIGHT, 0x00FFFFFFu );
	for( int i = 0; i < SHAPE_COUNT; ++i )
	{
		const Drawn &d = kDrawn[i];
		for( int y = 0; y < d.size; ++y )
		{
			for( int x = 0; x < d.size; ++x )
			{
				const float px = x + 0.5f - d.size * 0.5f, py = y + 0.5f - d.size * 0.5f;
				uint32_t &to = pixels[( d.y + y ) * SHAPES_WIDTH + d.x + x];
				if( i == SHAPE_LINE )
				{
					to = 0x00FFFFFFu | static_cast<uint32_t>( clamp01( 5.0f - std::fabs( py ) ) * 255.0f + 0.5f ) << 24;
					continue;
				}
				const float out = outside( static_cast<Shape>( i ), px, py, d.half );
				if( d.soft > 0.0f )
				{
					const float fade = 1.0f - smooth( -d.soft * 0.6f, d.soft, out );
					to = 0x00FFFFFFu | static_cast<uint32_t>( fade * 255.0f + 0.5f ) << 24;
					continue;
				}
				// Buildings: a light line along the edge of a dark plate. Units: light, in a dark rim that parts them from
				// their neighbours.
				const float light = i == SHAPE_BLOCK ? 1.0f - 0.62f * smooth( -1.7f, -2.9f, out ) : 0.1f + 0.9f * smooth( -0.7f, -2.1f, out );
				const uint32_t alpha = static_cast<uint32_t>( clamp01( 0.5f - out ) * 255.0f + 0.5f );
				const uint32_t white = static_cast<uint32_t>( light * 255.0f + 0.5f );
				if( alpha > 0 )
					to = alpha << 24 | white << 16 | white << 8 | white;
			}
		}
	}
}

const ShapePlace &placeOf( Shape shape )
{
	static const auto places = []()
	{
		std::vector<ShapePlace> all( SHAPE_COUNT );
		for( int i = 0; i < SHAPE_COUNT; ++i )
		{
			const Drawn &d = kDrawn[i];
			// (half a pixel in from the edge of its square, so nothing of a neighbour is mixed in)
			all[i].left = ( d.x + 0.5f ) / SHAPES_WIDTH;
			all[i].right = ( d.x + d.size - 0.5f ) / SHAPES_WIDTH;
			all[i].top = ( d.y + 0.5f ) / SHAPES_HEIGHT;
			all[i].bottom = ( d.y + d.size - 0.5f ) / SHAPES_HEIGHT;
			all[i].rim = i == SHAPE_LINE ? ( d.size - 1.0f ) / 9.0f : ( d.size - 1.0f ) / ( 2.0f * d.half );
		}
		return all;
	}();
	return places[shape];
}

} // namespace RadarPicture
