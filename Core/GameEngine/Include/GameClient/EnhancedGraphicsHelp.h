// FILE: EnhancedGraphicsHelp.h ////////////////////////////////////////////////
// Fire & Manoeuvre: what each setting on the enhanced graphics page does, in plain
// words: "measure" is what its slider changes (shown beside the percentage), "text"
// the explanation shown while the mouse is on the setting. Keep these true to the
// code that uses the strengths (W3DPostProcess.cpp and the shaders).
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <cstring>

namespace EnhancedGraphicsHelp
{

struct Help
{
	const char *name;        // the setting's window name
	const wchar_t *measure;  // empty: no slider
	const wchar_t *text;
};

inline constexpr wchar_t kIntro[] =
	L"Point at a setting to see what it does. On every slider 100% is the standard look; 0% is the least and 200% the most.";
inline constexpr wchar_t kPrepare[] =
	L"Optional. Sharpens every texture now instead of as you play. Can use up to about 13 GB of disk space. Click again to pause.";

inline constexpr Help kHelp[] = {
	// Image
	{ "FAMWideView", L"Width", L"The camera takes in more of the map at once. The slider sets how much more: 0% is the original view, 125% the most allowed. Cutscenes keep their own view." },
	{ "FAMPostProcessing", L"", L"The main switch for the whole redesign: models, textures, movement, light, weather, wider view. Off, the game looks as it first did. Your settings below are kept." },
	{ "FAMUpscaling", L"", L"Draws the game at a lower resolution and rebuilds the full picture, for a higher frame rate. Low is fastest, High is sharpest, Off draws every pixel." },
	{ "FAMTemporalAA", L"", L"Smooths jagged edges and shimmer by combining several frames. The best quality smoothing. Upscaling does this job itself while it is on." },
	{ "FAMFXAA", L"", L"Smooths jagged edges in the finished picture, at very little cost. Not used while Temporal AA or Upscaling is on." },
	{ "FAMSharpen", L"Sharpness", L"Makes edges and fine detail crisper. The slider sets how much; high values can look harsh." },
	{ "FAMHDROutput", L"Highlights", L"On an HDR screen, lets fire, sun and explosions shine brighter than white. The slider sets how much of the screen's extra brightness they use." },
	// Colour
	{ "FAMBloom", L"Glow", L"A soft glow around bright things such as fire and explosions. The slider sets how strong the glow is." },
	{ "FAMFilmic", L"Brightness", L"Handles very bright and very dark areas more like a film camera. The slider makes the whole picture darker or brighter." },
	{ "FAMColourGrading", L"Richness", L"Gives the picture richer, warmer colours. The slider sets how much contrast, colour and warmth is added." },
	{ "FAMDynamicGrading", L"Strength", L"Shifts colours with the time of day and weather: golden at dusk, blue at night, grey in storms. The slider sets how far they shift." },
	{ "FAMAutoExposure", L"Adjustment", L"Brightens dark scenes and tones down bright ones, as your eyes would. The slider sets how far it adjusts." },
	{ "FAMVignette", L"Darkness", L"Darkens the corners of the screen. The slider sets how dark they get." },
	{ "FAMDepthOfField", L"Blur", L"Blurs what is much nearer or farther than the middle of the view. The slider sets how blurred it gets." },
	{ "FAMMotionBlur", L"Blur", L"Blurs the picture while the camera moves. The slider sets how long the blur is." },
	// Lighting
	{ "FAMNaturalLight", L"Strength", L"Lights everything with a real sun and sky: blue shade by day, gold in the evening. The slider sets how natural the light is; above 100% its colours get richer." },
	{ "FAMSunShadows", L"Darkness", L"Shadows cast by the sun. Low to High sets how clean they look; the slider sets how dark they are. While Ray Tracing is on, its level is used instead of this one." },
	{ "FAMRayTracing", L"", L"Follows real paths of light, for more accurate shadows, shading, lights and reflections. Low to High sets how clean they look. Costs the most frame rate." },
	{ "FAMGlobalIllumination", L"Brightness", L"Light that bounces off the ground and walls into shaded places. Low to High sets how clean it looks and how far it reaches; the slider sets how bright it is." },
	{ "FAMAmbientOcclusion", L"Darkness", L"Soft shading in corners and under objects. Low to High sets how clean it looks (mostly set by Ray Tracing while that is on); the slider sets how dark it is." },
	{ "FAMPerPixelLighting", L"", L"Lights units and buildings smoothly at every pixel instead of only at their corners. Materials and Surface Detail look best with it on." },
	{ "FAMLightShafts", L"Strength", L"Beams of sunlight and shade in the air. The slider sets how clearly they show." },
	{ "FAMDynamicLights", L"Brightness", L"Lets explosions, fires and lamps light up what is around them. The slider sets how bright all of these lights are." },
	{ "FAMCombatLighting", L"Brightness", L"Gunfire, tracers, missiles and beams light up what is around them. The slider sets how bright that light is. Needs Dynamic Lights." },
	{ "FAMFireLights", L"Brightness", L"Fires, burning debris and fireballs light up what is around them. The slider sets how bright that light is. Needs Dynamic Lights." },
	{ "FAMNightLights", L"Brightness", L"Headlights, floodlights and glowing power plants after dark. The slider sets how bright they are. Needs Dynamic Lights." },
	// Textures
	{ "FAMAiUpscaling", L"Detail", L"Uses AI to redraw textures at a higher resolution. The slider sets how much added detail you see (up to 150%). The ground and trees change from the next map." },
	{ "FAMTextureUpgrades", L"Sharpness", L"Keeps textures clear at a distance and at low angles. The slider sets how sharp they are; high values can shimmer." },
	{ "FAMSurfaceDetail", L"Depth", L"Makes flat textures look raised, so light catches their bumps and grooves. The slider sets how deep they look." },
	{ "FAMCloseupDetail", L"Detail", L"Adds fine grain to surfaces when you zoom in close. The slider sets how strongly it shows." },
	{ "FAMMaterials", L"Shine", L"Makes metal, glass and paint on units and buildings catch the light. The slider sets how strong the shine and wear are." },
	{ "FAMGasClouds", L"Thickness", L"Toxins, anthrax and radiation become drifting clouds that light up what is near them. The slider sets how thick and bright they are." },
	{ "FAMEnergyBeams", L"Brightness", L"Lasers and energy beams get a white-hot core, a glow, crackling arcs and a flare where they hit. The slider sets how bright they are." },
	{ "FAMSuperweapons", L"Brightness", L"A nuclear missile raises a mushroom cloud and a rolling wall of dust, a particle cannon melts the ground and Scud Storms hit harder. The slider sets how bright they are." },
	{ "FAMNewModels", L"", L"Newly made, detailed models in place of the original ones, in the same style, for all sides, their buildings and the towns." },
	{ "FAMNewAnimations", L"", L"Newly made movement in place of the original animations: soldiers who walk, aim and fall naturally, and vehicles and buildings that move smoothly." },
	{ "FAMNewGround", L"Depth", L"New grass, dirt, sand, rock and snow with real depth. The slider sets how deep they look. Turning it on or off changes the ground from the next map." },
	{ "FAMGroundDetail", L"Amount", L"Adds grass to the ground and rock detail to cliffs. The slider sets how thick and tall the grass is and how rough the cliffs look." },
	// Weather
	{ "FAMDayNightCycle", L"Speed", L"The time of day changes during a match. The slider sets how fast: 0% stops the clock. You choose it for each match you set up, the same for everyone in it." },
	{ "FAMDynamicWeather", L"Severity", L"The weather changes during a match. The slider sets how heavy it gets. You choose it for each match you set up, the same for everyone in it." },
	{ "FAMRain", L"Heaviness", L"Shows rain and lightning in bad weather. The slider sets how heavy the rain looks and how bright the lightning is; above 150% nothing more changes." },
	{ "FAMWetGround", L"Wetness", L"The ground turns dark and shiny in the rain and on snowy maps. The slider sets how wet it looks." },
	{ "FAMWindSway", L"Movement", L"Trees sway in the wind and bend away from explosions. The slider sets how far they move." },
	{ "FAMDynamicSky", L"Brightness", L"A sky with clouds, stars, a moon and sunset colours, also reflected in water. The slider sets how bright it is." },
	{ "FAMCloudShadows", L"Darkness", L"Shadows of passing clouds on the ground. The slider sets how dark they are." },
	{ "FAMAtmosphericHaze", L"Thickness", L"Haze that makes distant ground look farther away. The slider sets how thick it is." },
	// World
	{ "FAMWaterReflections", L"Reflection", L"Water mirrors the ships, buildings and shore around it. The slider sets how strong the reflections are." },
	{ "FAMSurfaceReflections", L"Reflection", L"Metal, glass and wet ground mirror the sky and what is around them. The slider sets how strongly. Units and buildings need Materials on." },
	{ "FAMWaterDetail", L"Strength", L"Adds depth, foam at the shore and glints of sun to water. The slider sets how strongly they show." },
	{ "FAMFullerTrees", L"Fullness", L"New trees and bushes, each kind with its own trunk, branches and leaves, and the sun shining through them. The slider sets how many leaves they have." },
	{ "FAMLivingFoliage", L"Strength", L"Trees bend when vehicles brush past and are blackened by blasts and fire. The slider sets how strongly they react." },
	{ "FAMWorldReactions", L"Strength", L"Splashes and wakes in water, scorched walls and smouldering wrecks. The slider sets how strongly they show." },
	{ "FAMDestruction", L"Smoke", L"Buildings and vehicles break into burning pieces (needs New Models). The slider sets how thick the smoke over the ruins is (needs Volumetric Smoke)." },
	{ "FAMBattleDamage", L"Depth", L"Explosions leave craters and burn marks on the ground. The slider sets how deep and dark they look." },
	// Effects
	{ "FAMVolumetricSmoke", L"Thickness", L"Smoke with real depth above fires and explosions. The slider sets how thick it is." },
	{ "FAMLitSmoke", L"Strength", L"Sunlight and fire light up the game's own smoke, with softer, more natural edges. The slider sets how strongly." },
	{ "FAMSoftParticles", L"Softness", L"Smoke and fire fade out where they meet the ground, instead of ending in a hard line. The slider sets how gradual the fade is." },
	{ "FAMDustDebris", L"Amount", L"Dust behind vehicles, and dust and earth thrown up by explosions. The slider sets how thick the dust is and, below 100%, how much earth flies." },
	{ "FAMFireballs", L"Brightness", L"Rolling fireballs in explosions. The slider sets how bright they are." },
	{ "FAMFireGlow", L"Brightness", L"Makes fire and explosions glow as if white-hot. The slider sets how bright the glow is." },
	{ "FAMSparks", L"Brightness", L"Sparks and embers thrown out by explosions. The slider sets how bright they are." },
	{ "FAMShockwaves", L"Strength", L"A ripple in the air that spreads from explosions. The slider sets how much it bends the view." },
	{ "FAMHeatDistortion", L"Shimmer", L"The air shimmers above fire. The slider sets how much it wobbles." },
};

inline const Help *find(const char *name)
{
	for (const Help &h : kHelp)
		if (std::strcmp(h.name, name) == 0)
			return &h;
	return nullptr;
}

} // namespace EnhancedGraphicsHelp
