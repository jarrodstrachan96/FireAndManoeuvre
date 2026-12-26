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

// FILE: GraphicsStrength.h /////////////////////////////////////////////////////
// Fire & Manoeuvre: per-effect strength settings of the enhanced graphics, in
// percent of the built-in look (0..200, 100 = default). Saved in Options.ini.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

namespace GraphicsStrength
{

enum Id
{
	SHADOWS,            // darkness of sun shadows
	AMBIENT_OCCLUSION,  // darkness of contact shadows
	DYNAMIC_LIGHTS,     // brightness of explosions, muzzle flashes, lamps
	WATER_REFLECTIONS,  // how mirror-like water is
	BOUNCE_LIGHT,       // amount of ray-traced indirect light
	LIGHT_SHAFTS,       // depth of the shadow volumes in the air
	ATMOSPHERIC_HAZE,   // density of distance haze
	SOFT_PARTICLES,     // distance over which particles fade into surfaces
	HEAT_HAZE,          // size of the heat ripples
	BLOOM,              // glow around bright light
	TONE_MAPPING,       // overall brightness (exposure)
	COLOUR_GRADING,     // contrast, saturation and warmth
	SHARPEN,            // sharpening amount
	VIGNETTE,           // darkening of the screen corners
	HDR_OUTPUT,         // share of the display's extra brightness used for highlights
	SHOCKWAVES,         // how far explosion shock waves bend the view
	LIT_SMOKE,          // sun shading and fire glow on smoke
	WATER_DETAIL,       // depth colour, shore foam and sun glints
	SURFACE_DETAIL,     // relief and highlights read from the textures
	CLOUD_SHADOWS,      // darkness of the drifting cloud shadows
	WET_GROUND,         // how wet the ground looks after rain and on snow maps
	DAY_NIGHT,         // how fast the day passes
	WEATHER,           // how often and how hard bad weather comes
	RAIN,              // density of the rain and brightness of lightning
	WIND_SWAY,         // how far trees bend in the wind and from blasts
	SPARKS,            // amount and brightness of explosion sparks, embers and debris
	FIREBALLS,         // brightness of the explosion fireballs
	BATTLE_DAMAGE,     // depth of craters and scorching
	DEPTH_OF_FIELD,    // how blurred the foreground and distance are
	MOTION_BLUR,       // length of the blur on camera moves
	VOLUMETRIC_SMOKE,  // thickness of the smoke columns and explosion clouds
	FIRE_GLOW,         // how bright fire and explosions burn
	FIRE_LIGHTS,       // how much fires and fireballs light their surroundings
	DUST_DEBRIS,       // thickness of dust trails and blast dust, amount of thrown dirt
	MATERIALS,         // shine, reflections and wear on units and buildings
	WORLD_REACTIONS,   // splashes, wakes, scorch and smouldering wrecks
	GROUND_DETAIL,     // grass and scrub, cliff and rock detail
	COMBAT_LIGHTING,   // muzzle flashes, tracers, missiles and beams light the scene
	NIGHT_LIGHTS,      // headlights, floodlights and glowing parts after dark
	DYNAMIC_SKY,       // clouds, stars, moon and sunset colour in the sky
	LIVING_FOLIAGE,    // trees and bushes sway, bend and char
	DESTRUCTION,       // buildings collapse in stages with chunks and dust
	TEXTURE_UPGRADES,  // extra sharpness of textures
	DYNAMIC_GRADING,   // how strongly colour follows the time of day and weather
	AUTO_EXPOSURE,     // how far exposure adapts to dark and bright scenes
	CLOSEUP_DETAIL,    // fine surface detail when zoomed in
	AI_UPSCALING,      // AI texture upscaling: blend from plain enlargement to the network's result
	NEW_GROUND,        // depth of the new ground materials
	GAS_CLOUDS,        // thickness and glow of toxin, anthrax and radiation clouds
	ENERGY_BEAMS,      // brightness of lasers and energy beams
	FULLER_TREES,      // how many leaves trees and bushes grow
	NATURAL_LIGHT,     // how far the light follows a real sun and sky
	SURFACE_REFLECTIONS, // how clearly metal, glass, paint and wet ground reflect
	WIDE_VIEW,         // how much wider than the original the camera sees
	SUPERWEAPONS,      // brightness of nuclear blasts, molten ground and Scud hits
	COUNT
};

enum
{
	kMin = 0,
	kMax = 200,
	kDefault = 100
};

// Options.ini key of each strength.
inline const char *optionKey(int id)
{
	static const char *const kKeys[COUNT] = {
		"ShadowStrength", "AmbientOcclusionStrength", "DynamicLightStrength", "WaterReflectionStrength",
		"BounceLightStrength", "LightShaftStrength", "AtmosphericHazeStrength", "SoftParticleStrength",
		"HeatHazeStrength", "BloomStrength", "ToneMappingStrength", "ColourGradingStrength",
		"SharpenStrength", "VignetteStrength", "HDRStrength", "ShockwaveStrength", "LitSmokeStrength",
		"WaterDetailStrength", "SurfaceDetailStrength", "CloudShadowStrength", "WetGroundStrength",
		"DayNightSpeed", "WeatherStrength", "RainStrength", "WindSwayStrength", "SparkStrength", "FireballStrength", "BattleDamageStrength", "DepthOfFieldStrength", "MotionBlurStrength",
		"VolumetricSmokeStrength", "FireGlowStrength", "FireLightStrength",
		"DustDebrisStrength", "MaterialStrength", "WorldReactionStrength", "GroundDetailStrength", "CombatLightingStrength", "NightLightsStrength", "DynamicSkyStrength", "LivingFoliageStrength", "DestructionStrength", "TextureUpgradesStrength", "DynamicGradingStrength", "AutoExposureStrength", "CloseupDetailStrength", "AiUpscalingStrength", "NewGroundStrength", "GasCloudStrength", "EnergyBeamStrength", "FullerTreesStrength", "NaturalLightStrength", "SurfaceReflectionStrength", "WideViewStrength", "SuperweaponStrength"
	};
	return (id >= 0 && id < COUNT) ? kKeys[id] : "";
}

// GeneralsX @tweak Jarrod Strachan 25/12/2026 The camera never sees more than this much wider, so that no player sees far more than another.
inline int most(int id) { return id == WIDE_VIEW ? 125 : kMax; }

inline int clampPercent(int id, int value)
{
	return value < kMin ? kMin : (value > most(id) ? most(id) : value);
}

} // namespace GraphicsStrength
