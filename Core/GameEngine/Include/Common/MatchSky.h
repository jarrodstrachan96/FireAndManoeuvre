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
// FILE: MatchSky.h /////////////////////////////////////////////////////////////
// GeneralsX @feature Jarrod Strachan 25/12/2026 The time of day and the weather of a match, picked where
// it is set up. They travel with the match's other rules, so that all its players, its saved games and its
// replays have the same. They are only seen: no rule of the game reads them.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "Common/UserPreferences.h"

struct MatchSky
{
	enum Time { TIME_CHANGING, TIME_MAP, TIME_MORNING, TIME_AFTERNOON, TIME_EVENING, TIME_NIGHT, TIME_COUNT };
	enum Weather { WEATHER_CHANGING, WEATHER_CLEAR, WEATHER_CLOUDY, WEATHER_OVERCAST, WEATHER_RAIN, WEATHER_STORM, WEATHER_COUNT };

	Int time = TIME_CHANGING;
	Int weather = WEATHER_CHANGING;

	Bool operator==( const MatchSky &other ) const { return time == other.time && weather == other.weather; }
	Bool operator!=( const MatchSky &other ) const { return !( *this == other ); }

	Bool isValid() const { return time >= 0 && time < TIME_COUNT && weather >= 0 && weather < WEATHER_COUNT; }

	static const WideChar *timeName( Int which )
	{
		static const WideChar *const names[ TIME_COUNT ] = { L"Day and night pass", L"As the map is made", L"Morning", L"Afternoon", L"Evening", L"Night" };
		return names[ which >= 0 && which < TIME_COUNT ? which : 0 ];
	}
	static const WideChar *weatherName( Int which )
	{
		static const WideChar *const names[ WEATHER_COUNT ] = { L"Changes", L"Clear", L"Cloudy", L"Overcast", L"Rain", L"Storm" };
		return names[ which >= 0 && which < WEATHER_COUNT ? which : 0 ];
	}

	// Two digits: the time, the weather. Anything unknown is left as it was.
	AsciiString code() const
	{
		AsciiString text;
		text.format( "%d%d", time, weather );
		return text;
	}
	void read( const char *text )
	{
		if( text == nullptr || text[ 0 ] < '0' || text[ 0 ] >= '0' + TIME_COUNT || text[ 1 ] < '0' || text[ 1 ] >= '0' + WEATHER_COUNT )
			return;
		time = text[ 0 ] - '0';
		weather = text[ 1 ] - '0';
	}

	// What the host picked last, kept with their other preferences.
	void readFrom( const UserPreferences &preferences )
	{
		const UserPreferences::const_iterator it = preferences.find( "MatchSky" );
		if( it != preferences.end() )
			read( it->second.str() );
	}
	void writeTo( UserPreferences &preferences ) const { preferences[ "MatchSky" ] = code(); }
};
