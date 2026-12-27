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

// FILE: PostFX.h ///////////////////////////////////////////////////////////////
// Backend-agnostic entry point for native (non-ps_1_1) post-processing effects.
//
// The game hands the finished 3D scene to the active graphics driver, which runs
// its own native shaders (Metal, D3D11, ...). Drivers that have no native
// implementation report "not available" and the caller falls back to the legacy
// D3D8 pixel-shader path. No D3D8 or GPU SDK headers are included here.
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include "GraphicsDriver/SkyLight.h"
#include <cstdint>
#include <vector>

struct IDirect3DDevice8;
struct IDirect3DTexture8;

namespace GeneralsX
{
namespace Graphics
{

// A game light (explosion, muzzle flash, siren...) for the per-pixel light pass.
struct PostFXLight
{
	float position[3]  = {};
	float innerRadius  = 0.0f;  // full strength inside this distance
	float color[3]     = {};
	float outerRadius  = 0.0f;  // fades to zero at this distance
	// Spotlight (headlights, floodlights): the unit direction the light shines along and the
	// cosine of the cone's half-angle. spotCos 0 = a point light shining every way.
	float direction[3] = {};
	float spotCos      = 0.0f;
	// Set by LightKeeper: strength without flicker or fading (0 = not given), and whether it is
	// a lasting light rather than a flash. Only used to put the lights in a steady order.
	float steadyStrength = 0.0f;
	bool lasting         = false;
	// How big the thing that shines is (world units): a fireball's shadows have soft edges, a
	// lamp's sharp ones. Point lights only.
	float sourceRadius   = 0.0f;
};
// (84 is as many as fit in the 4 KB of constants Metal takes directly.)
static constexpr uint32_t kMaxPostFXLights = 84u;

// An expanding explosion shock wave (screen distortion ring), placed by the game client.
struct PostFXShockwave
{
	float position[3]  = {};
	float radius       = 0.0f;  // current ring radius (world units)
	float amplitude    = 0.0f;  // distortion in pixels at 1080p
	float width        = 0.0f;  // thickness of the ring (world units)
	float brightness   = 0.0f;  // faint light at the ring front
	float pad          = 0.0f;
};
static constexpr uint32_t kMaxPostFXShockwaves = 6u;

// A recent explosion: sparks, embers, glowing debris and a fireball are animated from it.
struct PostFXExplosion
{
	float position[3]  = {};
	float reach        = 0.0f;  // light pulse reach (world units): sets the size
	float age          = 0.0f;  // seconds since the blast
	float seed         = 0.0f;  // 0..1, varies the pattern
	float ground       = 0.0f;  // terrain height below (sparks bounce there)
	float dirt         = 0.0f;  // clods of earth thrown up (0: air burst or dust and debris off)
};
static constexpr uint32_t kMaxPostFXExplosions = 16u;

// A crater left by a large blast (stays for the rest of the match).
struct PostFXCrater
{
	float position[3]  = {};    // centre on the ground (scorch: where the blast hit the wall)
	float radius       = 0.0f;
	float seed         = 0.0f;
	float heat         = 0.0f;  // 0..1: embers still glowing in a fresh crater
	float kind         = 0.0f;  // 0: crater in the ground, 1: soot scorched up a wall, 2: ground melted by an energy beam
	float pad          = 0.0f;
	float end[3]       = {};    // melted ground: it runs from position to here, radius wide on both sides,
	float endHeat      = 0.0f;  // and is this hot there
};
static constexpr uint32_t kMaxPostFXCraters = 64u;

// Water disturbed by the battle: a splash where something hit the water (waves running out in
// rings, a patch of white water) or one point of a wake (a ship or a vehicle fording leaves a
// trail of them; their rings overlap into the V behind it).
struct PostFXRipple
{
	float position[3]  = {};    // on the water surface
	float age          = 0.0f;  // seconds
	float size         = 0.0f;  // splash: blast reach; wake: width of the hull
	float strength     = 0.0f;  // 0..1
	float kind         = 0.0f;  // 0: splash, 1: wake
	float life         = 1.0f;  // seconds it lasts
};
static constexpr uint32_t kMaxPostFXRipples = 96u;

// Something pressing the grass down: a vehicle, the track it just left, or a blast.
struct PostFXPusher
{
	float position[2]  = {};
	float radius       = 0.0f;
	float strength     = 0.0f;  // 0..1 (a blast's push is stronger: up to 2)
};
static constexpr uint32_t kMaxPostFXPushers = 96u;

// A volume of smoke ray-marched by the renderer: an explosion's cloud (rising and spreading as
// it ages), the lasting column over a fire or burning wreck (bent over by the wind), or a low
// puff of dust kicked up by a vehicle or thrown out by a blast (height < 0).
struct PostFXPlume
{
	float position[3]  = {};    // base (on the ground for columns, the blast centre for clouds)
	float radius       = 10.0f; // cloud radius / column radius at the base
	float height       = 0.0f;  // column height (0: an explosion cloud, < 0: a dust puff)
	float age          = 0.0f;  // seconds since it started
	float life         = 10.0f; // seconds (columns: fade-in / fade-out weight in density)
	float seed         = 0.0f;
	float heat         = 0.0f;  // fire glowing inside (0..1+)
	float density      = 1.0f;  // smoke thickness (0..1+), includes fading in and out
	float darkness     = 0.5f;  // 0: pale dust / steam, 1: black oil smoke
	float drift[2]     = {};    // columns: how fast the source moves (a burning vehicle leaves a trail)
	float earth        = 0.0f;  // clouds and dust: 0 grey smoke .. 1 the colour of the earth
	// Gas (toxins, anthrax, radiation): a thin, low, faintly glowing cloud of this colour that
	// lasts as long as the game keeps it. radius, age, seed and density are used; not the rest.
	bool gas           = false;
	float color[3]     = {};
	// GeneralsX @feature Jarrod Strachan 25/12/2026 A nuclear blast: 1 the mushroom cloud, 2 the wall of dust that rolls out from
	// it. position: ground zero, radius: how far the blast reaches; age, life, seed and density are used; not the rest.
	int nuclear        = 0;
};
// A laser or energy beam: a white-hot core in a glow of its colour, arcs crackling round it,
// and a flare where it ends.
struct PostFXBeam
{
	float start[3] = {}, end[3] = {};
	float color[3] = {};        // hue, brightest channel 1
	float width    = 1.0f;      // radius of the beam as the game sees it (world units)
	float arc      = 0.0f;      // how high its middle rises over a straight line
	float seed     = 0.0f;
};
static constexpr uint32_t kMaxPostFXBeams = 48u;

// GeneralsX @feature Jarrod Strachan 23/12/2026 A puff of flame turning to smoke, left behind by a burning piece of something destroyed.
struct PostFXPuff
{
	float position[3] = {};
	float radius      = 1.0f;
	float flame       = 0.0f;  // 0..1
	float smoke       = 0.0f;  // 0..1, how much it hides
	float seed        = 0.0f;
	float age         = 0.0f;  // seconds
};
static constexpr uint32_t kMaxPostFXPuffs = 256u;
static constexpr uint32_t kMaxPostFXPlumes = 64u;

// Fire & Manoeuvre texture upgrades, set by the game each frame: mip-mapped textures sampled
// with linear filtering get 16x anisotropic filtering, smooth blending between mip levels and
// an extra (negative) LOD bias, which also makes up for rendering below the screen's
// resolution when upscaling.
struct TextureUpgrade
{
	bool enabled = false;
	float lodBias = 0.0f;
};
void setTextureUpgrade(bool enabled, float lodBias);
const TextureUpgrade &textureUpgrade();

// Fire & Manoeuvre AI texture upscaling (see FamUpscaler.h), set by the game each frame: the
// world's textures are replaced, as they are ready, by versions twice the size made by the
// network on this machine (and cached in cacheDir). strength blends from plain enlargement (0)
// to the network's result (1), and beyond for a little extra (up to 1.5).
struct AiTextureUpscaling
{
	bool enabled = false;      // and the model loaded
	float strength = 1.0f;
};
void setAiTextureUpscaling(bool enabled, float strength, const char *modelPath, const char *cacheDir);
const AiTextureUpscaling &aiTextureUpscaling();
// While set, textures are drawn as they are and none is newly asked for (the model study draws
// hundreds of models once each).
void pauseAiTextureUpscaling(bool pause);
// Writes a picture (red, green, blue; top row first).
bool savePng(const char *path, uint32_t width, uint32_t height, const uint8_t *rgb);
// Textures waiting or being upscaled (0 when all are done).
uint32_t aiTextureUpscalingPending();
// Preparing ahead of use (a match's loading screen, "Prepare All Textures"): each texture
// the upscaler takes (one of the game's own: kept in memory, mip-mapped, 32 to 2048 pixels)
// is upscaled into the cache now, unless it is there already; nothing is kept in memory, and
// textures on screen go first. prepareLoadedTexturesForUpscaling: every texture loaded now;
// returns how many were queued.
uint32_t prepareLoadedTexturesForUpscaling();
// While somebody waits for textures to be made (a loading screen, "Prepare All Textures"), call
// at least every second: they are made on the graphics card at full speed. Otherwise they are
// made slowly on the processor, so the game keeps its frame rate.
void allowFullSpeedUpscaling();
// The ground and tree tiles, as a map loads (see FamUpscale::enlarge4x): bgra (width x height) at
// four times the size, by the network when AI upscaling is on, smoothly otherwise.
bool enlargeTiles4x(const uint8_t *bgra, uint32_t width, uint32_t height, bool wrap, std::vector<uint8_t> &out);
// A texture made of tiles that are enlarged already: leave it as it is.
void keepTextureSize(IDirect3DTexture8 *texture);
// A surface of our own in place of a texture's levels, whatever their size: BC7 blocks (mip levels
// from size x size down), and what it is made of, point by point (likewise, from materialSize
// down): RG the slope of the surface along u and v (128 flat, 1 step = 1.2 / 127), B roughness, A
// metalness. It is drawn by these instead of by a guess from its colours, and never enlarged. No
// material: a flat picture, for the menus. May be given again, larger or smaller.
// False: the graphics card does not take it, and the texture is as it was.
bool setTextureSurface(IDirect3DTexture8 *texture, uint32_t size, const std::vector<std::vector<uint8_t>> &blocks, uint32_t materialSize, const std::vector<std::vector<uint8_t>> &material);
bool prepareTextureForUpscaling(IDirect3DTexture8 *texture);
// Of those queued since the last reset: how many, and how many are done.
void aiUpscalingPrepareProgress(uint32_t &done, uint32_t &queued);
// The file a texture was loaded from (for the upscaling diagnostics); d3dBaseTexture is the
// game's IDirect3DBaseTexture8.
void nameTexture(void *d3dBaseTexture, const char *name);
void resetAiUpscalingPrepareProgress();
// Debug menu "Save this frame": the renderer saves its images of the next frame (the scene,
// the light, bloom and glow layers, the composite, the finished frame) as BMPs in the log folder.
void requestFrameCapture();
// For graphics-perf.log: the processor time of each part of the last frame (the names must live
// for ever), and that frame's whole length. Once a frame, from the main thread.
struct FrameCpuPart
{
	const char *name;
	double ms;
};
void setFrameCpuTimes(const FrameCpuPart *parts, int count, double frameMs);
// The totals since the last call (used by the renderer when it writes its summary): the parts'
// sums, the number of frames, and the parts of the longest frame.
struct FrameCpuTotals
{
	static constexpr int kMaxParts = 32;
	FrameCpuPart sum[kMaxParts] = {};
	FrameCpuPart worst[kMaxParts] = {};
	int count = 0;
	unsigned frames = 0u;
	double worstMs = 0.0;
};
FrameCpuTotals takeFrameCpuTotals();

// An aircraft in flight (from the game client, rendering only). Its sun shadow is cast as if it
// flew much lower, so the shadow lies near beneath it instead of hundreds of units away; the
// lowered copy is seen by sun shadows only (not by occlusion, bounce light or reflections).
struct PostFXAirborne
{
	float position[3] = {};
	float radius      = 30.0f; // bounding sphere of the model
	float ground      = 0.0f;  // terrain height under it
};
static constexpr uint32_t kMaxPostFXAirborne = 48u;

enum class PostFXQuality : uint32_t
{
	Low    = 0,
	Medium = 1,
	High   = 2
};

struct PostFXSettings
{
	// Screen-space ambient occlusion from the scene depth buffer.
	bool ambientOcclusion       = false;
	PostFXQuality aoQuality     = PostFXQuality::Medium;
	float aoRadius              = 1.0f;   // multiplier on an automatic, depth-relative radius
	float aoIntensity           = 1.0f;

	// Multi-level bloom (bright-pass + progressive down/up-sampling).
	bool bloom                  = false;
	float bloomThreshold        = 0.80f;  // linear; only bright highlights, fire and lights glow
	float bloomIntensity        = 0.50f;  // share of the over-threshold light spread as glow

	// Filmic tone curve.
	bool filmic                 = false;
	float exposure              = 1.12f;  // a small lift; the shoulder keeps highlights from clipping

	// Colour grading.
	bool colourGrading          = false;
	float contrast              = 1.15f;  // slope of the S-curve at mid-grey; black and white stay put
	float saturation            = 1.10f;
	float warmth                = 0.04f;  // -1 cool .. +1 warm

	bool vignette               = false;
	float vignetteStrength      = 0.30f;

	// Contrast-adaptive sharpening.
	bool sharpen                = false;
	float sharpenAmount         = 0.40f;

	// FXAA edge anti-aliasing.
	bool antiAliasing           = false;

	// Sun shadow maps: the frame's solid 3D geometry is re-rendered from the sun,
	// and the scene is darkened where the sun is blocked. Replaces the game's
	// stencil-volume and decal shadows while active.
	bool sunShadows             = false;
	PostFXQuality shadowQuality = PostFXQuality::Medium;
	float sunDirection[3]       = { 0.0f, 0.0f, -1.0f }; // world-space direction the sunlight travels (z up)
	float sunDiffuseLuma        = 0.75f;  // brightness of the sun's direct light
	float sunAmbientLuma        = 0.35f;  // brightness of ambient (sky) light
	float shadowIntensity       = 1.0f;

	// Hardware ray tracing (Metal on Apple GPUs that support it). 0 = off, 1..3 = rays
	// per pixel. When on, sun shadows and ambient occlusion are traced against the
	// frame's geometry instead of using the shadow map and screen-space AO.
	uint32_t rayTracing         = 0u;

	// The game's dynamic lights, applied per pixel to everything they reach (with
	// ray-traced shadows when ray tracing is on). Replaces the game's own per-vertex
	// handling of these lights while active.
	bool dynamicLights          = false;
	float dynamicLightStrength  = 1.0f;
	uint32_t lightCount         = 0u;
	PostFXLight lights[kMaxPostFXLights] = {};

	// Reflections of units and buildings in water (ray traced when ray tracing is on,
	// otherwise screen-space).
	bool waterReflections       = false;
	float reflectionStrength    = 1.0f;   // 0..2: how mirror-like the water is
	float timeSeconds           = 0.0f;   // animates the water ripples

	// Ray-traced one-bounce indirect light: sunlit surfaces light their surroundings.
	// 0 = off, 1..3 = quality. Needs hardware ray tracing.
	uint32_t globalIllumination = 0u;
	float bounceStrength        = 1.0f;

	// Temporal anti-aliasing: the 3D scene is drawn with a sub-pixel jitter and blended
	// with the reprojected previous frames. Replaces FXAA while on.
	bool temporalAA             = false;

	// Particles fade out where they meet solid surfaces instead of cutting into them.
	bool softParticles          = false;
	float softParticleStrength  = 1.0f;   // scales the fade distance

	// Additive (fire, explosion, exhaust) particles shimmer the scene behind them.
	bool heatDistortion         = false;
	float heatStrength          = 1.0f;

	// Sunlight scattered by the air, broken up by the shadows of buildings and units.
	bool lightShafts            = false;
	float lightShaftStrength    = 1.0f;

	// Distance haze, tinted like the sky.
	bool atmosphericHaze        = false;
	float hazeStrength          = 1.0f;
	float hazeColor[3]          = { 0.72f, 0.78f, 0.86f }; // sRGB
	float sunColor[3]           = { 1.0f, 0.95f, 0.85f };  // linear, for light shafts

	// HDR output on displays with extended dynamic range (Apple XDR, HDR monitors): bright
	// light (fire, explosions, sun glints) goes beyond SDR white. 0..2 strength scales the
	// share of the display's headroom used.
	// Explosion shock waves: an expanding ring that bends the view behind it.
	bool shockwaves             = false;
	uint32_t shockwaveCount     = 0u;
	PostFXShockwave shockwave[kMaxPostFXShockwaves] = {};

	// Cloud shadows drift over the map; wet ground (puddles, sheen) on snow maps.
	bool cloudShadows           = false;
	float cloudShadowStrength   = 1.0f;
	float wetness               = 0.0f;   // 0 = dry; set by the game when the map has wet weather

	// Surface detail: relief and highlights read from the existing textures.
	bool surfaceDetail          = false;
	float surfaceDetailStrength = 1.0f;

	// Water detail: colour deepens with depth, foam along the shore, sun glints on the waves.
	bool waterDetail            = false;
	float waterDetailStrength   = 1.0f;

	// Lit smoke: smoke is shaded by the sun and glows with nearby fire and explosions.
	bool litSmoke               = false;
	float litSmokeStrength      = 1.0f;

	bool hdrOutput              = false;
	float hdrStrength           = 1.0f;
	// Weather from the day/night cycle and dynamic weather (W3DEnvironment).
	float rain                  = 0.0f;   // 0..1 falling rain and splashes
	float lightning             = 0.0f;   // current lightning flash brightness
	float cloudCover            = 0.5f;   // 0..1 share of the sky covered (cloud shadows)
	float windVelocity[2]       = { 9.0f, 3.15f }; // world units per second (clouds, rain slant)
	float windOffset[2]         = {};              // how far the wind has carried the air so far (integrated each frame)
	uint32_t airborneCount      = 0u;
	PostFXAirborne airborne[kMaxPostFXAirborne] = {};
	float night                 = 0.0f;   // 0 = day .. 1 = night
	float overcast              = 0.0f;   // 0..1 how much cloud dims the sun

	// Dynamic sky: a sky that follows the time of day and the weather (blue by day, sunset
	// colour towards the sun at dusk and dawn, stars and a moon at night, drifting clouds,
	// grey overcast, lightning in the clouds), seen in the water and wherever the camera
	// looks above the horizon, and tinting the distance haze.
	bool dynamicSky             = false;
	float skyStrength           = 1.0f;
	// Natural light: the scene lit again by a real sun and sky (see SkyLight.h) instead of the
	// map's flat ambient: sky colour in the shade, warm low sun, light that may pass white.
	bool naturalLight           = false;
	// Metal, glass, paint and wet ground reflect the sky and what stands around them (models
	// need SceneLightingSettings::materials and surfaceReflections as well).
	bool surfaceReflections = false;
	float surfaceReflectionStrength = 1.0f;
	float naturalLightStrength  = 1.0f;   // 0 = the map's light, 1 = natural, above = richer colour
	float sunHeight             = 0.7f;   // sine of the sun's angle above the horizon
	MapLights mapLights;                  // the map's own lights on the ground now
	// Dynamic grading: colour that follows the time of day and the weather (worked out by the
	// game): a tint on the light (linear), saturation and contrast changes.
	bool dynamicGrading         = false;
	float gradeTint[3]          = { 1.0f, 1.0f, 1.0f };
	float gradeSaturation       = 1.0f;
	float gradeContrast         = 0.0f;   // -0.3..0.3: flatter under cloud, punchier in sun
	// Auto exposure: the eye adapting to dark and bright scenes, measured from the picture.
	bool autoExposure           = false;
	float autoExposureStrength  = 1.0f;
	// Sparks, embers and glowing debris; fireballs (from recent explosions).
	bool sparks                 = false;
	float sparkStrength         = 1.0f;
	bool fireballs              = false;
	float fireballStrength      = 1.0f;
	uint32_t explosionCount     = 0u;
	PostFXExplosion explosion[kMaxPostFXExplosions] = {};
	// Craters from large blasts (relief and scorching on the ground).
	bool craters                = false;
	float craterStrength        = 1.0f;
	uint32_t craterCount        = 0u;
	PostFXCrater crater[kMaxPostFXCraters] = {};
	// Depth of field (miniature, tilt-shift look) and camera motion blur.
	bool depthOfField           = false;
	float depthOfFieldStrength  = 1.0f;
	bool motionBlur             = false;
	float motionBlurStrength    = 1.0f;
	// Volumetric smoke (explosion clouds and smoke columns), fire glow (HDR flames) and fire
	// lights (fires and fireballs light their surroundings; part of the light list).
	bool volumetricSmoke        = false;
	float smokeStrength         = 1.0f;
	uint32_t plumeCount         = 0u;
	bool gasClouds              = false; // gas among the plumes
	float gasStrength           = 1.0f;
	bool energyBeams            = false;
	float beamStrength          = 1.0f;
	uint32_t beamCount          = 0u;
	PostFXBeam beam[kMaxPostFXBeams] = {};
	uint32_t puffCount          = 0u;
	PostFXPuff puff[kMaxPostFXPuffs] = {}; // farthest first
	PostFXPlume plume[kMaxPostFXPlumes] = {};
	// Dust and debris: dust trails behind vehicles, blast dust and thrown clods of earth.
	bool dustDebris             = false;
	float dustStrength          = 1.0f;
	// World reactions: splashes and wakes on water, spray, scorched walls, smouldering wrecks
	// and glowing craters.
	bool worldReactions         = false;
	float worldReactionStrength = 1.0f;
	uint32_t rippleCount        = 0u;
	PostFXRipple ripple[kMaxPostFXRipples] = {};
	// Ground detail: grass and scrub that sway in the wind and are pressed down by vehicles
	// and blasts, and rock detail on cliffs. Needs the terrain's height field: samples every
	// heightFieldSpacing units from heightFieldOrigin, row by row (owned by the game client,
	// valid while the map is loaded; heightFieldVersion changes when it does).
	// Combat lighting: muzzle flashes, tracers, missiles and energy beams light their
	// surroundings (added to the light list; drawn by the dynamic lights pass).
	bool combatLighting         = false;
	float combatLightingStrength = 1.0f;
	bool groundDetail           = false;
	float groundDetailStrength  = 1.0f;
	float groundLight[3]        = { 1.0f, 1.0f, 1.0f }; // colour of the light on open ground (mean 1)
	const float *heightField     = nullptr;
	uint32_t heightFieldSize[2] = {};
	float heightFieldOrigin[2]  = {};
	float heightFieldSpacing    = 10.0f;
	uint32_t heightFieldVersion = 0u;
	uint32_t pusherCount        = 0u;
	PostFXPusher pusher[kMaxPostFXPushers] = {};
	bool fireGlow               = false;
	float fireGlowStrength      = 1.0f;
	float skyColor[3]           = { 1.0f, 1.0f, 1.0f }; // sky (ambient) light colour, normalised

	// Upscaling: the 3D scene is drawn at this fraction of the screen resolution and
	// reconstructed by a temporal upscaler (MetalFX). 1 = off.
	float renderScale           = 1.0f;

	// Camera shake: how far the finished 3D view is moved, right and down, as a share of its size.
	// The scene itself is drawn from a steady camera, so nothing that builds on earlier frames is upset.
	float pictureShift[2]       = { 0.0f, 0.0f };

	bool anyEnabled() const
	{
		return hdrOutput || renderScale < 0.999f || rain > 0.0f || lightning > 0.0f || ((sparks || fireballs || dustDebris || worldReactions) && explosionCount > 0u) ||
			(craters && craterCount > 0u) || (worldReactions && rippleCount > 0u) || (groundDetail && heightField) || depthOfField || motionBlur || ((volumetricSmoke || dustDebris || worldReactions || gasClouds) && plumeCount > 0u) || energyBeams || puffCount > 0u || fireGlow || shockwaves || litSmoke || waterDetail || surfaceDetail || cloudShadows || naturalLight || surfaceReflections || wetness > 0.0f || ambientOcclusion || bloom || filmic || colourGrading || vignette || sharpen || antiAliasing || sunShadows ||
			dynamicLights || waterReflections || globalIllumination > 0u || temporalAA || softParticles ||
			heatDistortion || lightShafts || atmosphericHaze;
	}
};

// Per-draw lighting options applied while the 3D scene is drawn.
struct SceneLightingSettings
{
	// Evaluate the fixed-function lights per pixel instead of per vertex.
	bool perPixelLighting = false;
	// Surface materials on lit models (units, buildings, props): shine, reflections, wear.
	// Uses the per-pixel path.
	bool materials = false;
	float materialStrength = 1.0f;
	// 0..1 how wet the rain has made everything (with materials: darker, glossier surfaces).
	float wetness = 0.0f;
	// Surfaces are to reflect what is around them (PostFXSettings::surfaceReflections, with
	// materials): the driver keeps how each one shines while the scene is drawn.
	bool surfaceReflections = false;
	// Surface relief read from each texture (its brightness as height, at texture resolution),
	// bending the surface every light sees. Uses the per-pixel path.
	bool relief = false;
	float reliefStrength = 1.0f;
	// Fine procedural detail on close-up surfaces (sand grains, grass, cracked rock, worn concrete),
	// fading in as the camera comes close enough to see it.
	bool closeupDetail = false;
	float closeupDetailStrength = 1.0f;
	// Ground textures that carry a height in their alpha (FamGroundTiles): relief from it, and
	// blending by height where two grounds meet. 0 = flat.
	float groundHeightStrength = 0.0f;
	// The sun, for relief on the ground (whose lighting the game bakes into its vertices):
	// world direction towards it, and the strength of its light and of the ambient light.
	float sunToward[3] = { 0.0f, 0.0f, 1.0f };
	float sunDiffuse = 0.8f;
	float sunAmbient = 0.4f;
};

// Implemented by the D3D8 frontend (or any driver able to run native post-FX).
class PostFXHandler
{
public:
	virtual ~PostFXHandler() = default;
	virtual bool isAvailable(IDirect3DDevice8 *device) const = 0;
	virtual bool canRayTrace(IDirect3DDevice8 *) const { return false; }
	virtual bool canShowHdr(IDirect3DDevice8 *) const { return false; }
	// sceneColor: the texture the 3D scene was rendered into this frame.
	// Output goes to the device's currently bound render target.
	virtual bool apply(IDirect3DDevice8 *device, IDirect3DTexture8 *sceneColor, const PostFXSettings &settings) = 0;
	// Called before the 3D scene is drawn into sceneColor. Returns true when the
	// driver will render sun shadows for this frame.
	virtual bool beginScene(IDirect3DDevice8 *, IDirect3DTexture8 *, const PostFXSettings &) { return false; }
	virtual void setSceneLighting(IDirect3DDevice8 *, const SceneLightingSettings &) {}
	// Draws between setWaterCapture(true) and (false) are water surfaces.
	virtual void setWaterCapture(IDirect3DDevice8 *, bool) {}
	// Draws between setParticleCapture(true) and (false) are particles.
	virtual void setParticleCapture(IDirect3DDevice8 *, bool) {}
	// The ground's own textures: draws whose first texture is one of these are the terrain.
	virtual void markTerrainTexture(IDirect3DTexture8 *, bool /*heights*/) {}
};

// Registry (always compiled into core_graphics_driver; safe when no handler exists).
void setNativePostFXHandler(PostFXHandler *handler);
bool isNativePostFXAvailable(IDirect3DDevice8 *device);
bool isNativeRayTracingAvailable(IDirect3DDevice8 *device);
bool isNativeHdrAvailable(IDirect3DDevice8 *device);
// GeneralsX @performance Jarrod Strachan 27/12/2026 The memory of the graphics card, in bytes; 0: not known. What the game
// only draws finer with has to fit into its share of it: a card that is full slows down to a frame a second.
void noteGraphicsMemory(uint64_t bytes);
uint64_t graphicsMemory();
uint64_t surfaceMemoryShare(); // for the surfaces of our own models (setTextureSurface)
uint64_t sharperTextureShare(); // for the game's textures enlarged (AiTextureUpscaling)
bool applyNativePostFX(IDirect3DDevice8 *device, IDirect3DTexture8 *sceneColor, const PostFXSettings &settings);

// Frame hooks. resetNativeSceneState() runs at the start of every frame;
// beginNativePostFXScene() arms shadow capture for the scene about to be drawn.
void resetNativeSceneState();
bool beginNativePostFXScene(IDirect3DDevice8 *device, IDirect3DTexture8 *sceneColor, const PostFXSettings &settings);
void setNativeSceneLighting(IDirect3DDevice8 *device, const SceneLightingSettings &settings);
// Marks one of the ground's own textures (relief on the terrain).
// heights: its alpha is the height of the ground (FamGroundTiles)
void markNativeTerrainTexture(IDirect3DTexture8 *texture, bool heights = false);
// True while the driver renders sun shadows this frame; the game then skips its
// own shadow volumes and shadow decals so they are not drawn twice.
bool isNativeSunShadowFrame();
// True while the driver applies the game's dynamic lights this frame; the game then
// leaves them out of its own per-vertex lighting.
bool isNativeDynamicLightFrame();
// Brackets the game's water drawing so the driver can find water surfaces.
void setNativeWaterCapture(IDirect3DDevice8 *device, bool active);
// Brackets the game's particle drawing (soft particles, heat distortion).
void setNativeParticleCapture(IDirect3DDevice8 *device, bool active);
bool isNativeParticleCapture();

} // namespace Graphics
} // namespace GeneralsX
