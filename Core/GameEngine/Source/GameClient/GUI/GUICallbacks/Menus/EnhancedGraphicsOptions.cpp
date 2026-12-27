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

// FILE: EnhancedGraphicsOptions.cpp ////////////////////////////////////////////
// See EnhancedGraphicsOptions.h.
/////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "GameClient/EnhancedGraphicsOptions.h"
#include "GameClient/EnhancedGraphicsHelp.h"
#include "GameClient/EnhancedGraphicsLayout.h"

#include "Common/GlobalData.h"
#include "Common/GraphicsAbility.h"
#include "Common/GraphicsStrength.h"
#include "Common/NameKeyGenerator.h"
#include "Common/OptionPreferences.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/GadgetCheckBox.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GadgetSlider.h"
#include "GameClient/GameText.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Image.h"
#include "GameClient/MessageBox.h"
#include "GameClient/Mouse.h"

#include "GraphicsDriver/FamLogs.h"
#include <cstdio>
#include <cstdlib>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace
{

enum EntryKind
{
	KIND_CHECK,  // on / off
	KIND_LEVEL   // Off / Low / Medium / High, cycled by clicking
};

struct Entry
{
	const char *name;
	const char *label;
	EntryKind kind;
	Int strengthId;      // GraphicsStrength::Id of its strength slider, or -1 for none
	GameWindow *window;
	Int level;
	GameWindow *slider;
};

enum
{
	E_POST_PROCESSING,
	E_SUN_SHADOWS,
	E_RAY_TRACING,
	E_AMBIENT_OCCLUSION,
	E_PER_PIXEL_LIGHTING,
	E_SURFACE_DETAIL,
	E_CLOSEUP_DETAIL,
	E_NEW_GROUND,
	E_GAS_CLOUDS,
	E_ENERGY_BEAMS,
	E_SUPERWEAPONS,
	E_FULLER_TREES,
	E_NATURAL_LIGHT,
	E_SURFACE_REFLECTIONS,
	E_NEW_MODELS,
	E_NEW_ANIMATIONS,
	E_WIDE_VIEW,
	E_AI_UPSCALING,
	E_DYNAMIC_LIGHTS,
	E_FIRE_LIGHTS,
	E_WATER_REFLECTIONS,
	E_WATER_DETAIL,
	E_GLOBAL_ILLUMINATION,
	E_LIGHT_SHAFTS,
	E_ATMOSPHERIC_HAZE,
	E_CLOUD_SHADOWS,
	E_DAY_NIGHT,
	E_WEATHER,
	E_RAIN,
	E_WIND_SWAY,
	E_WET_GROUND,
	E_SOFT_PARTICLES,
	E_LIT_SMOKE,
	E_VOLUMETRIC_SMOKE,
	E_DUST_DEBRIS,
	E_MATERIALS,
	E_WORLD_REACTIONS,
	E_GROUND_DETAIL,
	E_COMBAT_LIGHTING,
	E_NIGHT_LIGHTS,
	E_DYNAMIC_SKY,
	E_LIVING_FOLIAGE,
	E_DESTRUCTION,
	E_TEXTURE_UPGRADES,
	E_DYNAMIC_GRADING,
	E_AUTO_EXPOSURE,
	E_FIRE_GLOW,
	E_HEAT_DISTORTION,
	E_SHOCKWAVES,
	E_SPARKS,
	E_FIREBALLS,
	E_BATTLE_DAMAGE,
	E_BLOOM,
	E_FILMIC,
	E_COLOUR_GRADING,
	E_SHARPEN,
	E_VIGNETTE,
	E_DEPTH_OF_FIELD,
	E_MOTION_BLUR,
	E_FXAA,
	E_TEMPORAL_AA,
	E_UPSCALING,
	E_HDR_OUTPUT,
	E_COUNT
};

Entry s_entries[E_COUNT] = {
	{ "FAMPostProcessing",     "GUI:EnablePostProcessing", KIND_CHECK, -1,                                  nullptr, 0, nullptr },
	{ "FAMSunShadows",         "GUI:SunShadows",           KIND_LEVEL, GraphicsStrength::SHADOWS,           nullptr, 0, nullptr },
	{ "FAMRayTracing",         "GUI:RayTracing",           KIND_LEVEL, -1,                                  nullptr, 0, nullptr },
	{ "FAMAmbientOcclusion",   "GUI:AmbientOcclusion",     KIND_LEVEL, GraphicsStrength::AMBIENT_OCCLUSION, nullptr, 0, nullptr },
	{ "FAMPerPixelLighting",   "GUI:PerPixelLighting",     KIND_CHECK, -1,                                  nullptr, 0, nullptr },
	{ "FAMSurfaceDetail",      "GUI:SurfaceDetail",        KIND_CHECK, GraphicsStrength::SURFACE_DETAIL,    nullptr, 0, nullptr },
	{ "FAMCloseupDetail",       "GUI:CloseupDetail",    KIND_CHECK, GraphicsStrength::CLOSEUP_DETAIL,    nullptr, 0, nullptr },
	{ "FAMNewGround",       "GUI:NewGround",    KIND_CHECK, GraphicsStrength::NEW_GROUND,    nullptr, 0, nullptr },
	{ "FAMGasClouds",       "GUI:GasClouds",    KIND_CHECK, GraphicsStrength::GAS_CLOUDS,    nullptr, 0, nullptr },
	{ "FAMEnergyBeams",       "GUI:EnergyBeams",    KIND_CHECK, GraphicsStrength::ENERGY_BEAMS,    nullptr, 0, nullptr },
	{ "FAMSuperweapons",       "GUI:Superweapons",    KIND_CHECK, GraphicsStrength::SUPERWEAPONS,    nullptr, 0, nullptr },
	{ "FAMFullerTrees",       "GUI:FullerTrees",    KIND_CHECK, GraphicsStrength::FULLER_TREES,    nullptr, 0, nullptr },
	{ "FAMNaturalLight",       "GUI:NaturalLight",    KIND_CHECK, GraphicsStrength::NATURAL_LIGHT,    nullptr, 0, nullptr },
	{ "FAMSurfaceReflections",       "GUI:SurfaceReflections",    KIND_CHECK, GraphicsStrength::SURFACE_REFLECTIONS,    nullptr, 0, nullptr },
	{ "FAMNewModels",       "GUI:NewModels",    KIND_CHECK, -1,    nullptr, 0, nullptr },
	{ "FAMNewAnimations",   "GUI:NewAnimations", KIND_CHECK, -1,   nullptr, 0, nullptr },
	{ "FAMWideView",        "GUI:WideView",     KIND_CHECK, GraphicsStrength::WIDE_VIEW, nullptr, 0, nullptr },
	{ "FAMAiUpscaling",         "GUI:AiUpscaling",      KIND_CHECK, GraphicsStrength::AI_UPSCALING,      nullptr, 0, nullptr },
	{ "FAMDynamicLights",      "GUI:DynamicLights",        KIND_CHECK, GraphicsStrength::DYNAMIC_LIGHTS,    nullptr, 0, nullptr },
	{ "FAMFireLights",        "GUI:FireLights",         KIND_CHECK, GraphicsStrength::FIRE_LIGHTS,        nullptr, 0, nullptr },
	{ "FAMWaterReflections",   "GUI:WaterReflections",     KIND_CHECK, GraphicsStrength::WATER_REFLECTIONS, nullptr, 0, nullptr },
	{ "FAMWaterDetail",        "GUI:WaterDetail",          KIND_CHECK, GraphicsStrength::WATER_DETAIL,      nullptr, 0, nullptr },
	{ "FAMGlobalIllumination", "GUI:GlobalIllumination",   KIND_LEVEL, GraphicsStrength::BOUNCE_LIGHT,      nullptr, 0, nullptr },
	{ "FAMLightShafts",        "GUI:LightShafts",          KIND_CHECK, GraphicsStrength::LIGHT_SHAFTS,      nullptr, 0, nullptr },
	{ "FAMAtmosphericHaze",    "GUI:AtmosphericHaze",      KIND_CHECK, GraphicsStrength::ATMOSPHERIC_HAZE,  nullptr, 0, nullptr },
	{ "FAMCloudShadows",       "GUI:CloudShadows",         KIND_CHECK, GraphicsStrength::CLOUD_SHADOWS,     nullptr, 0, nullptr },
	{ "FAMDayNightCycle",     "GUI:DayNightCycle",      KIND_CHECK, GraphicsStrength::DAY_NIGHT,          nullptr, 0, nullptr },
	{ "FAMDynamicWeather",    "GUI:DynamicWeather",     KIND_CHECK, GraphicsStrength::WEATHER,            nullptr, 0, nullptr },
	{ "FAMRain",              "GUI:RainLightning",      KIND_CHECK, GraphicsStrength::RAIN,               nullptr, 0, nullptr },
	{ "FAMWindSway",          "GUI:WindSway",           KIND_CHECK, GraphicsStrength::WIND_SWAY,          nullptr, 0, nullptr },
	{ "FAMWetGround",          "GUI:WetGround",            KIND_CHECK, GraphicsStrength::WET_GROUND,        nullptr, 0, nullptr },
	{ "FAMSoftParticles",      "GUI:SoftParticles",        KIND_CHECK, GraphicsStrength::SOFT_PARTICLES,    nullptr, 0, nullptr },
	{ "FAMLitSmoke",           "GUI:LitSmoke",             KIND_CHECK, GraphicsStrength::LIT_SMOKE,         nullptr, 0, nullptr },
	{ "FAMVolumetricSmoke",   "GUI:VolumetricSmoke",    KIND_CHECK, GraphicsStrength::VOLUMETRIC_SMOKE,   nullptr, 0, nullptr },
	{ "FAMDustDebris",        "GUI:DustDebris",         KIND_CHECK, GraphicsStrength::DUST_DEBRIS,        nullptr, 0, nullptr },
	{ "FAMMaterials",           "GUI:Materials",        KIND_CHECK, GraphicsStrength::MATERIALS,         nullptr, 0, nullptr },
	{ "FAMWorldReactions",      "GUI:WorldReactions",   KIND_CHECK, GraphicsStrength::WORLD_REACTIONS,   nullptr, 0, nullptr },
	{ "FAMGroundDetail",        "GUI:GroundDetail",     KIND_CHECK, GraphicsStrength::GROUND_DETAIL,     nullptr, 0, nullptr },
	{ "FAMCombatLighting",      "GUI:CombatLighting",   KIND_CHECK, GraphicsStrength::COMBAT_LIGHTING,   nullptr, 0, nullptr },
	{ "FAMNightLights",         "GUI:NightLights",      KIND_CHECK, GraphicsStrength::NIGHT_LIGHTS,      nullptr, 0, nullptr },
	{ "FAMDynamicSky",          "GUI:DynamicSky",       KIND_CHECK, GraphicsStrength::DYNAMIC_SKY,       nullptr, 0, nullptr },
	{ "FAMLivingFoliage",       "GUI:LivingFoliage",    KIND_CHECK, GraphicsStrength::LIVING_FOLIAGE,    nullptr, 0, nullptr },
	{ "FAMDestruction",         "GUI:Destruction",      KIND_CHECK, GraphicsStrength::DESTRUCTION,       nullptr, 0, nullptr },
	{ "FAMTextureUpgrades",     "GUI:TextureUpgrades",  KIND_CHECK, GraphicsStrength::TEXTURE_UPGRADES,  nullptr, 0, nullptr },
	{ "FAMDynamicGrading",      "GUI:DynamicGrading",   KIND_CHECK, GraphicsStrength::DYNAMIC_GRADING,   nullptr, 0, nullptr },
	{ "FAMAutoExposure",        "GUI:AutoExposure",     KIND_CHECK, GraphicsStrength::AUTO_EXPOSURE,     nullptr, 0, nullptr },
	{ "FAMFireGlow",          "GUI:FireGlow",           KIND_CHECK, GraphicsStrength::FIRE_GLOW,          nullptr, 0, nullptr },
	{ "FAMHeatDistortion",     "GUI:HeatDistortion",       KIND_CHECK, GraphicsStrength::HEAT_HAZE,         nullptr, 0, nullptr },
	{ "FAMShockwaves",         "GUI:Shockwaves",           KIND_CHECK, GraphicsStrength::SHOCKWAVES,        nullptr, 0, nullptr },
	{ "FAMSparks",            "GUI:SparksEmbers",       KIND_CHECK, GraphicsStrength::SPARKS,             nullptr, 0, nullptr },
	{ "FAMFireballs",         "GUI:Fireballs",          KIND_CHECK, GraphicsStrength::FIREBALLS,          nullptr, 0, nullptr },
	{ "FAMBattleDamage",      "GUI:BattleDamage",       KIND_CHECK, GraphicsStrength::BATTLE_DAMAGE,      nullptr, 0, nullptr },
	{ "FAMBloom",              "GUI:PostProcessBloom",     KIND_CHECK, GraphicsStrength::BLOOM,             nullptr, 0, nullptr },
	{ "FAMFilmic",             "GUI:PostProcessFilmic",    KIND_CHECK, GraphicsStrength::TONE_MAPPING,      nullptr, 0, nullptr },
	{ "FAMColourGrading",      "GUI:ColourGrading",        KIND_CHECK, GraphicsStrength::COLOUR_GRADING,    nullptr, 0, nullptr },
	{ "FAMSharpen",            "GUI:PostProcessSharpen",   KIND_CHECK, GraphicsStrength::SHARPEN,           nullptr, 0, nullptr },
	{ "FAMVignette",           "GUI:PostProcessVignette",  KIND_CHECK, GraphicsStrength::VIGNETTE,          nullptr, 0, nullptr },
	{ "FAMDepthOfField",      "GUI:DepthOfField",       KIND_CHECK, GraphicsStrength::DEPTH_OF_FIELD,     nullptr, 0, nullptr },
	{ "FAMMotionBlur",        "GUI:MotionBlur",         KIND_CHECK, GraphicsStrength::MOTION_BLUR,        nullptr, 0, nullptr },
	{ "FAMFXAA",               "GUI:PostProcessFXAA",      KIND_CHECK, -1,                                  nullptr, 0, nullptr },
	{ "FAMTemporalAA",         "GUI:TemporalAA",           KIND_CHECK, -1,                                  nullptr, 0, nullptr },
	{ "FAMUpscaling",          "GUI:Upscaling",            KIND_LEVEL, -1,                                  nullptr, 0, nullptr },
	{ "FAMHDROutput",          "GUI:HDROutput",            KIND_CHECK, GraphicsStrength::HDR_OUTPUT,        nullptr, 0, nullptr },
};

// The page shows one of these at a time.
struct Tab
{
	const char *name;
	const char *label;
	std::vector<Int> entries;
	GameWindow *window;
};

Tab s_tabs[] = {
	{ "FAMTabImage",    "GUI:FAMTabImage",    { E_POST_PROCESSING, E_WIDE_VIEW, E_UPSCALING, E_TEMPORAL_AA, E_FXAA, E_SHARPEN, E_HDR_OUTPUT }, nullptr },
	{ "FAMTabColour",   "GUI:FAMTabColour",   { E_BLOOM, E_FILMIC, E_COLOUR_GRADING, E_DYNAMIC_GRADING, E_AUTO_EXPOSURE, E_VIGNETTE, E_DEPTH_OF_FIELD, E_MOTION_BLUR }, nullptr },
	{ "FAMTabLighting", "GUI:FAMTabLighting", { E_NATURAL_LIGHT, E_SUN_SHADOWS, E_RAY_TRACING, E_GLOBAL_ILLUMINATION, E_AMBIENT_OCCLUSION, E_PER_PIXEL_LIGHTING, E_DYNAMIC_LIGHTS, E_COMBAT_LIGHTING, E_FIRE_LIGHTS, E_NIGHT_LIGHTS }, nullptr },
	{ "FAMTabTextures", "GUI:FAMTabTextures", { E_AI_UPSCALING, E_TEXTURE_UPGRADES, E_SURFACE_DETAIL, E_CLOSEUP_DETAIL, E_MATERIALS, E_NEW_MODELS, E_NEW_GROUND, E_GROUND_DETAIL }, nullptr },
	{ "FAMTabWeather",  "GUI:FAMTabWeather",  { E_DAY_NIGHT, E_WEATHER, E_RAIN, E_WET_GROUND, E_WIND_SWAY, E_DYNAMIC_SKY, E_CLOUD_SHADOWS, E_LIGHT_SHAFTS, E_ATMOSPHERIC_HAZE }, nullptr },
	{ "FAMTabWorld",    "GUI:FAMTabWorld",    { E_NEW_ANIMATIONS, E_WATER_REFLECTIONS, E_SURFACE_REFLECTIONS, E_WATER_DETAIL, E_FULLER_TREES, E_LIVING_FOLIAGE, E_WORLD_REACTIONS, E_DESTRUCTION, E_BATTLE_DAMAGE, E_DUST_DEBRIS }, nullptr },
	{ "FAMTabEffects",  "GUI:FAMTabEffects",  { E_VOLUMETRIC_SMOKE, E_LIT_SMOKE, E_SOFT_PARTICLES, E_GAS_CLOUDS, E_ENERGY_BEAMS, E_SUPERWEAPONS, E_FIREBALLS, E_FIRE_GLOW, E_SPARKS, E_SHOCKWAVES, E_HEAT_DISTORTION }, nullptr },
};
const Int TAB_COUNT = sizeof(s_tabs) / sizeof(s_tabs[0]);
const Int TAB_TEXTURES = 3;    // also has "Prepare All Textures", under its settings
Int s_tab = 0;                 // stays chosen while the game runs

AsciiString sliderName(const Entry &e)
{
	AsciiString name;
	name.format("OptionsMenu.wnd:%sStrength", e.name);
	return name;
}

// GadgetCheckBoxSetChecked() notifies the owner, which would re-enter handleSelected().
void setCheckedQuiet(GameWindow *win, Bool checked)
{
	WinInstanceData *inst = win->winGetInstanceData();
	if (checked)
		BitSet(inst->m_state, WIN_STATE_SELECTED);
	else
		BitClear(inst->m_state, WIN_STATE_SELECTED);
}

Bool isChecked(const Entry &e)
{
	return e.window && BitIsSet(e.window->winGetInstanceData()->m_state, WIN_STATE_SELECTED);
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 These work with any graphics driver; the rest is drawn by our own renderer
// only (as in GlobalData's getters).
GraphicsAbility::Need needOf(Int index)
{
	switch (index)
	{
		case E_POST_PROCESSING: case E_NEW_GROUND: case E_FULLER_TREES: case E_NEW_MODELS: case E_NEW_ANIMATIONS:
		case E_WIDE_VIEW: case E_AI_UPSCALING: case E_DAY_NIGHT: case E_WEATHER: case E_WIND_SWAY: case E_LIVING_FOLIAGE:
		case E_DESTRUCTION: case E_TEXTURE_UPGRADES: case E_BATTLE_DAMAGE: case E_BLOOM: case E_FILMIC: case E_FXAA:
			return GraphicsAbility::NEEDS_NOTHING;
		case E_RAY_TRACING:
			return GraphicsAbility::NEEDS_RAY_TRACING;
		case E_HDR_OUTPUT:
			return GraphicsAbility::NEEDS_HDR;
		default:
			return GraphicsAbility::NEEDS_FULL;
	}
}

GraphicsAbility::Need needOf(const Entry &e) { return needOf((Int)(&e - s_entries)); }

// A strength slider can only be moved while its effect is on, and nothing that this computer cannot draw
// (what the player chose stays as it was, for a better card).
void refreshSlider(const Entry &e)
{
	const Bool able = GraphicsAbility::has(needOf(e));
	if (e.window)
		e.window->winEnable(able);
	if (e.slider)
		e.slider->winEnable(able && isChecked(e));
}

void setStrength(Entry &e, Int percent)
{
	if (e.slider)
		GadgetSliderSetPosition(e.slider, GraphicsStrength::clampPercent(e.strengthId, percent));
}

Int getStrength(const Entry &e)
{
	return e.slider ? GraphicsStrength::clampPercent(e.strengthId, GadgetSliderGetPosition(e.slider)) : GraphicsStrength::kDefault;
}

void refreshLevel(Entry &e)
{
	if (!e.window)
		return;
	static const char *const kLevelLabels[] = { "GUI:QualityOff", "GUI:QualityLow", "GUI:QualityMedium", "GUI:QualityHigh" };
	e.level = std::clamp(e.level, 0, 3);
	UnicodeString text = TheGameText->fetch(e.label);
	text.concat(L": ");
	text.concat(TheGameText->fetch(kLevelLabels[e.level]));
	GadgetCheckBoxSetText(e.window, text);
	setCheckedQuiet(e.window, e.level > 0);
	refreshSlider(e);
}

void setEntry(Int index, Bool checked)
{
	if (s_entries[index].window)
		setCheckedQuiet(s_entries[index].window, checked);
	refreshSlider(s_entries[index]);
}

void setLevel(Int index, Int level)
{
	s_entries[index].level = level;
	refreshLevel(s_entries[index]);
}

const char *const kPageSwitchName = "OptionsMenu.wnd:FAMEnhancedGraphicsPage";
const char *const kPrepareName = "OptionsMenu.wnd:FAMPrepareTextures";
const char *const kHelpName = "OptionsMenu.wnd:FAMHelp";
GameWindow *s_helpBox = nullptr;        // explains the setting under the mouse
DisplayString *s_helpText = nullptr;
Int s_helpWrapW = 0;
Int s_valueW = 0;                       // room for "Brightness 200%" beside a bar
GameWindow *s_prepareButton = nullptr;  // "Prepare All Textures" (AI upscaling), on the enhanced page
UnicodeString s_prepareLabel;           // what it shows now
const char *const kAdvancedButtonName = "OptionsMenu.wnd:FAMAdvancedGraphics";

GameWindow *s_advancedButton = nullptr;
bool s_inGame = false;

GameWindow *s_panel = nullptr;
GameWindow *s_pageSwitch = nullptr;
GameWindow *s_acceptButton = nullptr;
GameWindow *s_backButton = nullptr;
Int s_pageTop = 0;             // the enhanced page takes the panel from here down
bool s_onEnhancedPage = false;
std::vector<GameWindow *> s_hiddenStock;  // stock windows we hid for the enhanced page

const UnsignedInt kInteractiveStyles = GWS_PUSH_BUTTON | GWS_RADIO_BUTTON | GWS_CHECK_BOX | GWS_ALL_SLIDER |
	GWS_SCROLL_LISTBOX | GWS_ENTRY_FIELD | GWS_COMBO_BOX;

bool isOurs(GameWindow *w)
{
	if (!w)
		return false;
	if (w == s_pageSwitch || w == s_acceptButton || w == s_backButton || (w && (w == s_prepareButton || w == s_helpBox)))
		return true;
	for (const Tab &t : s_tabs)
		if (t.window == w)
			return true;
	for (const Entry &e : s_entries)
		if (e.window == w || e.slider == w)
			return true;
	return false;
}

void relativeRect(GameWindow *panel, GameWindow *w, Int &x, Int &y, Int &width, Int &height)
{
	Int px = 0, py = 0;
	panel->winGetScreenPosition(&px, &py);
	w->winGetScreenPosition(&x, &y);
	x -= px;
	y -= py;
	w->winGetSize(&width, &height);
}

// Top of the panel's settings area: the highest stock control (anything above it is a title).
void measureContentTop(GameWindow *panel, GameWindow *parent, Int &top)
{
	for (GameWindow *c = parent->winGetChild(); c; c = c->winGetNext())
	{
		if (isOurs(c))
			continue;
		const UnsignedInt style = c->winGetStyle();
		if (style & kInteractiveStyles)
		{
			Int x, y, w, h;
			relativeRect(panel, c, x, y, w, h);
			top = std::min(top, y);
		}
		else if (!(style & GWS_GADGET_WINDOW) && c->winGetChild())
		{
			measureContentTop(panel, c, top);
		}
	}
}

bool holds(GameWindow *parent, bool (*what)(GameWindow *))
{
	for (GameWindow *c = parent->winGetChild(); c; c = c->winGetNext())
		if (what(c) || (!(c->winGetStyle() & GWS_GADGET_WINDOW) && holds(c, what)))
			return true;
	return false;
}

// A framed group of stock settings (its frame and caption go when the enhanced page shows).
bool isStockGroup(GameWindow *w)
{
	if ((w->winGetStyle() & GWS_GADGET_WINDOW) || !w->winGetChild())
		return false;
	Int pw = 0, ph = 0, cw = 0, ch = 0;
	s_panel->winGetSize(&pw, &ph);
	w->winGetSize(&cw, &ch);
	return ch * 10 < ph * 6 && !holds(w, isOurs) &&
		holds(w, [](GameWindow *c) { return (c->winGetStyle() & kInteractiveStyles) != 0; });
}

// The enhanced page starts where the first group or setting does.
void measureGroupTop(GameWindow *parent, Int &top)
{
	for (GameWindow *c = parent->winGetChild(); c; c = c->winGetNext())
	{
		if (isStockGroup(c))
		{
			Int x, y, w, h;
			relativeRect(s_panel, c, x, y, w, h);
			top = std::min(top, y);
		}
		else if (!(c->winGetStyle() & GWS_GADGET_WINDOW))
		{
			measureGroupTop(c, top);
		}
	}
}

void measurePageTop()
{
	Int w = 0, h = 0;
	s_panel->winGetSize(&w, &h);
	s_pageTop = h;
	measureContentTop(s_panel, s_panel, s_pageTop);
	measureGroupTop(s_panel, s_pageTop);
}

// Hide every visible stock window in the settings area: groups whole, other containers
// (which may hold the title or the buttons) window by window.
void hideStock(GameWindow *parent)
{
	for (GameWindow *c = parent->winGetChild(); c; c = c->winGetNext())
	{
		if (isOurs(c) || c->winIsHidden())
			continue;
		if (!isStockGroup(c) && !(c->winGetStyle() & GWS_GADGET_WINDOW) && c->winGetChild())
		{
			hideStock(c);
			continue;
		}
		Int x, y, w, h;
		relativeRect(s_panel, c, x, y, w, h);
		if (y >= s_pageTop - 2)
		{
			c->winHide(TRUE);
			s_hiddenStock.push_back(c);
		}
	}
}

void logPage();
void setHelp(const UnicodeString &text);

UnicodeString introHelp()
{
	UnicodeString text = GraphicsAbility::line().c_str();
	text.concat(L".\n");
	text.concat(EnhancedGraphicsHelp::kIntro);
	return text;
}

// The chosen tab's settings, or none while the stock page is up.
void showTab()
{
	for (Int t = 0; t < TAB_COUNT; ++t)
	{
		const Bool hide = (s_onEnhancedPage && t == s_tab) ? FALSE : TRUE;
		if (s_tabs[t].window)
			s_tabs[t].window->winHide(s_onEnhancedPage ? FALSE : TRUE);
		for (Int i : s_tabs[t].entries)
		{
			if (s_entries[i].window)
				s_entries[i].window->winHide(hide);
			if (s_entries[i].slider)
				s_entries[i].slider->winHide(hide);
		}
		if (t == TAB_TEXTURES && s_prepareButton)
			s_prepareButton->winHide(hide);
	}
	if (s_helpBox)
		s_helpBox->winHide(s_onEnhancedPage ? FALSE : TRUE);
	setHelp(introHelp());
	if (s_onEnhancedPage)
		logPage();
}

void showPage(bool enhanced)
{
	if (!s_panel)
		return;
	if (enhanced && !s_onEnhancedPage)
	{
		s_hiddenStock.clear();
		hideStock(s_panel);
	}
	else if (!enhanced && s_onEnhancedPage)
	{
		for (GameWindow *w : s_hiddenStock)
			w->winHide(FALSE);
		s_hiddenStock.clear();
	}
	s_onEnhancedPage = enhanced;
	showTab();
	// The page button names the page it leads to.
	if (s_pageSwitch)
		GadgetButtonSetText(s_pageSwitch, TheGameText->fetch(enhanced ? "GUI:FAMStandardSettings" : "GUI:FAMEnhancedGraphics"));
}

DisplayString *s_percentText[E_COUNT] = {};  // "100%" beside each strength bar, made when first drawn
DisplayString *s_measureText[E_COUNT] = {};  // and what the bar changes ("Brightness")

void setHelp(const UnicodeString &text)
{
	if (s_helpText && s_helpText->getText().compare(text) != 0)
		s_helpText->setText(text);
}

// Drop every window pointer without touching the windows (they may already be gone).
void forget()
{
	s_panel = nullptr;
	s_pageSwitch = nullptr;
	s_prepareButton = nullptr;
	s_helpBox = nullptr;
	if (s_helpText && TheDisplayStringManager)
		TheDisplayStringManager->freeDisplayString(s_helpText);
	s_helpText = nullptr;
	s_prepareLabel.clear();
	s_acceptButton = nullptr;
	s_backButton = nullptr;
	s_hiddenStock.clear();
	s_onEnhancedPage = false;
	s_advancedButton = nullptr;
	s_inGame = false;
	for (Entry &e : s_entries)
	{
		e.window = nullptr;
		e.slider = nullptr;
		e.level = 0;
	}
	for (Tab &t : s_tabs)
		t.window = nullptr;
	for (auto *texts : { &s_percentText, &s_measureText })
		for (DisplayString *&text : *texts)
		{
			if (text && TheDisplayStringManager)
				TheDisplayStringManager->freeDisplayString(text);
			text = nullptr;
		}
}

struct Rect
{
	Int x, y, w, h;
	bool contains(const Rect &o) const { return x <= o.x && y <= o.y && x + w >= o.x + o.w && y + h >= o.y + o.h; }
};

Rect childRect(GameWindow *w)
{
	Rect r = { 0, 0, 0, 0 };
	w->winGetPosition(&r.x, &r.y);
	w->winGetSize(&r.w, &r.h);
	return r;
}



Int measureText(GameFont *font, const UnicodeString &text, Int fallback)
{
	Int width = fallback;
	if (TheDisplayStringManager)
	{
		if (DisplayString *ds = TheDisplayStringManager->newDisplayString())
		{
			ds->setFont(font);
			ds->setText(text);
			const Int measured = ds->getWidth();
			if (measured > 0)
				width = measured;
			TheDisplayStringManager->freeDisplayString(ds);
		}
	}
	return width;
}

const Real kLine = 1.0f;
const Color kPanelBlue = GameMakeColor(47, 55, 168, 255);
const Color kFillBlue = GameMakeColor(62, 84, 255, 255);
const Color kDark = GameMakeColor(10, 12, 34, 255);
const Color kBright = GameMakeColor(214, 220, 255, 255);
const Color kGrey = GameMakeColor(70, 72, 92, 255);
const Color kSoft = GameMakeColor(150, 160, 225, 255);
const Color kBlack = GameMakeColor(0, 0, 0, 255);

void windowRect(GameWindow *w, Int &x, Int &y, Int &width, Int &height)
{
	w->winGetScreenPosition(&x, &y);
	w->winGetSize(&width, &height);
}

// The stock slider is a row of blocks: only four fit here, so 125% to 200% all looked the
// same. This one is a bar with a knob, a mark at 100%, and beside it what it changes and
// by how much ("Darkness 100%").
void drawStrength(GameWindow *window, WinInstanceData *)
{
	const SliderData *s = (const SliderData *)window->winGetUserData();
	if (!s)
		return;
	Int x, y, w, h;
	windowRect(window, x, y, w, h);
	const bool on = BitIsSet(window->winGetStatus(), WIN_STATUS_ENABLED);
	const Int knobW = EnhancedGraphicsLayout::knobWidth(h);
	const Int knobX = EnhancedGraphicsLayout::knobAt(s->position, x, w, h, s->minVal, s->maxVal);
	const Int barH = std::max(4, h / 4);
	const Int barY = y + (h - barH) / 2;
	const Int markX = EnhancedGraphicsLayout::knobAt(GraphicsStrength::kDefault, x, w, h, s->minVal, s->maxVal) + knobW / 2;
	const Int markW = std::max(1, h / 24);

	TheWindowManager->winFillRect(on ? kPanelBlue : kGrey, kLine, markX - markW / 2, y + h / 8, markX - markW / 2 + markW, y + h - h / 8);
	TheWindowManager->winFillRect(kDark, kLine, x, barY, x + w, barY + barH);
	if (on && knobX > x)
		TheWindowManager->winFillRect(kFillBlue, kLine, x, barY, knobX, barY + barH);
	TheWindowManager->winOpenRect(on ? kPanelBlue : kGrey, kLine, x, barY, x + w, barY + barH);
	TheWindowManager->winFillRect(on ? kBright : kGrey, kLine, knobX, y + h / 5, knobX + knobW, y + h - h / 5);

	for (Int i = 0; i < E_COUNT; ++i)
	{
		if (s_entries[i].slider != window || !TheDisplayStringManager)
			continue;
		DisplayString *&text = s_percentText[i];
		if (!text)
			text = TheDisplayStringManager->newDisplayString();
		if (!text)
			return;
		if (text->getFont() != window->winGetFont())
			text->setFont(window->winGetFont());
		UnicodeString figure;
		figure.format(L"%d%%", s->position);
		if (text->getText().compare(figure) != 0)
			text->setText(figure);
		Int tw = 0, th = 0;
		text->getSize(&tw, &th);
		const Int left = x + w + std::max(4, h / 2);
		text->draw(left + std::max(0, s_valueW - tw), y + (h - th) / 2, on ? kBright : kGrey, kBlack);

		DisplayString *&measure = s_measureText[i];
		if (!measure)
		{
			const EnhancedGraphicsHelp::Help *help = EnhancedGraphicsHelp::find(s_entries[i].name);
			measure = TheDisplayStringManager->newDisplayString();
			if (!measure)
				return;
			measure->setFont(window->winGetFont());
			measure->setText(help ? help->measure : L"");
		}
		measure->getSize(&tw, &th);
		measure->draw(left, y + (h - th) / 2, on ? kSoft : kGrey, kBlack);
		return;
	}
}

void drawTab(GameWindow *window, WinInstanceData *instData)
{
	Int x, y, w, h;
	windowRect(window, x, y, w, h);
	const bool chosen = s_tabs[s_tab].window == window;
	const bool hover = BitIsSet(instData->getState(), WIN_STATE_HILITED);
	TheWindowManager->winFillRect(chosen ? kFillBlue : kDark, kLine, x, y, x + w, y + h);
	TheWindowManager->winOpenRect(chosen || hover ? kBright : kPanelBlue, kLine, x, y, x + w, y + h);
	DisplayString *text = instData->getTextDisplayString();
	if (!text || text->getTextLength() == 0)
		return;
	if (text->getFont() != window->winGetFont())
		text->setFont(window->winGetFont());
	Int tw = 0, th = 0;
	text->getSize(&tw, &th);
	text->draw(x + (w - tw) / 2, y + (h - th) / 2, kBright, kBlack);
}

Int helpPadding(Int lineH) { return std::max(4, lineH / 5); }

void drawHelp(GameWindow *window, WinInstanceData *)
{
	Int x, y, w, h;
	windowRect(window, x, y, w, h);
	TheWindowManager->winFillRect(kDark, kLine, x, y, x + w, y + h);
	TheWindowManager->winOpenRect(kPanelBlue, kLine, x, y, x + w, y + h);
	if (!s_helpText)
		return;
	Int tw = 0, th = 0;
	s_helpText->getSize(&tw, &th);
	s_helpText->draw(x + (w - s_helpWrapW) / 2, y + std::max(0, (h - th) / 2), kBright, kBlack);
}

// The box's text (made anew with the menu; its window may be picked up again).
void makeHelpText(GameFont *font)
{
	if (!s_helpBox || s_helpText || !TheDisplayStringManager)
		return;
	s_helpText = TheDisplayStringManager->newDisplayString();
	if (!s_helpText)
		return;
	s_helpText->setFont(font);
	s_helpText->setWordWrap(s_helpWrapW);
	s_helpText->setText(EnhancedGraphicsHelp::kIntro);
}

UnicodeString helpFor(const Entry &e)
{
	UnicodeString text = TheGameText->fetch(e.label);
	text.concat(L": ");
	if (!GraphicsAbility::has(needOf(e)))
		text.concat(GraphicsAbility::reason(needOf(e)).c_str());
	else if (const EnhancedGraphicsHelp::Help *help = EnhancedGraphicsHelp::find(e.name))
		text.concat(help->text);
	return text;
}

// Explain the row under the mouse (also when its bar is greyed out); between rows, and while
// a bar is being dragged, the last one stays.
void updateHelp()
{
	if (!s_onEnhancedPage || !s_helpText || !TheMouse || !s_panel || s_panel->winIsHidden())
		return;
	const MouseIO *mouse = TheMouse->getMouseStatus();
	if (!mouse || mouse->leftState == MBS_Down)
		return;
	Int px, py, pw, ph;
	windowRect(s_panel, px, py, pw, ph);
	if (mouse->pos.x < px || mouse->pos.x >= px + pw)
		return;
	auto onRow = [&](GameWindow *w)
	{
		if (!w || w->winIsHidden())
			return false;
		Int x, y, cw, ch;
		windowRect(w, x, y, cw, ch);
		return mouse->pos.y >= y && mouse->pos.y < y + ch;
	};
	for (Int i : s_tabs[s_tab].entries)
		if (onRow(s_entries[i].window))
			return setHelp(helpFor(s_entries[i]));
	if (onRow(s_prepareButton))
		setHelp(EnhancedGraphicsHelp::kPrepare);
}

GameWindow *clonePushButton(GameWindow *parent, GameWindow *tpl, const char *fullName, GameFont *font, Int x, Int y, Int w, Int h)
{
	WinInstanceData inst;
	inst = *tpl->winGetInstanceData();
	inst.m_text = nullptr;      // owned by the template window
	inst.m_tooltip = nullptr;
	inst.m_videoBuffer = nullptr;
	inst.m_textLabelString.clear();
	inst.m_tooltipString.clear();
	inst.m_state = 0;
	inst.m_decoratedNameString = fullName;
	inst.m_id = (Int)TheNameKeyGenerator->nameToKey(fullName);

	const UnsignedInt status = tpl->winGetStatus() & ~WIN_STATUS_HIDDEN;
	GameWindow *win = TheWindowManager->gogoGadgetPushButton(parent, status, x, y, w, h, &inst, font, FALSE);
	if (!win)
		return nullptr;
	win->winSetWindowId(inst.m_id);
	win->winSetOwner(tpl->winGetOwner());
	win->winSetFont(font);
	return win;
}

GameWindow *cloneCheckBox(GameWindow *panel, GameWindow *tpl, const char *shortName, Int x, Int y, Int w, Int h)
{
	WinInstanceData inst;
	inst = *tpl->winGetInstanceData();
	inst.m_text = nullptr;      // owned by the template window
	inst.m_tooltip = nullptr;
	inst.m_videoBuffer = nullptr;
	inst.m_textLabelString.clear();
	inst.m_tooltipString.clear();
	inst.m_state = 0;
	AsciiString name;
	name.format("OptionsMenu.wnd:%s", shortName);
	inst.m_decoratedNameString = name;
	inst.m_id = (Int)TheNameKeyGenerator->nameToKey(name);

	const UnsignedInt status = tpl->winGetStatus() & ~WIN_STATUS_HIDDEN;
	GameWindow *win = TheWindowManager->gogoGadgetCheckbox(panel, status, x, y, w, h, &inst, tpl->winGetFont(), FALSE);
	if (!win)
		return nullptr;
	win->winSetWindowId(inst.m_id);
	win->winSetOwner(tpl->winGetOwner());
	win->winSetFont(tpl->winGetFont());
	return win;
}

// The stock slider is moved by an invisible 13x16 thumb (tiny once the menus are scaled
// up) or by clicks that only step a fifth of the way. Strength sliders instead take the
// value under the cursor: press, drag or release anywhere on the bar.
FILE *clickLog()
{
	static FILE *f = nullptr;
	static bool tried = false;
	if (!tried)
	{
		tried = true;
		if (const std::string &folder = GeneralsX::Graphics::logFolder(); !folder.empty())
			f = fopen((folder + "/options-clicks.log").c_str(), "w");
	}
	return f;
}

void logWindow(FILE *f, const char *what, GameWindow *w)
{
	if (!w)
	{
		fprintf(f, "%s: none\n", what);
		return;
	}
	Int sx = 0, sy = 0, cw = 0, ch = 0;
	w->winGetScreenPosition(&sx, &sy);
	w->winGetSize(&cw, &ch);
	fprintf(f, "%s: '%s' screen %d,%d size %dx%d status 0x%x\n", what,
		w->winGetInstanceData()->m_decoratedNameString.str(), sx, sy, cw, ch, (unsigned)w->winGetStatus());
}

// Diagnostics: what the page shows, and anything that is not wholly inside the panel.
void logPage()
{
	FILE *lf = clickLog();
	if (!lf || !s_panel)
		return;
	Int px, py, pw, ph;
	windowRect(s_panel, px, py, pw, ph);
	Int shown = 0, outside = 0;
	auto check = [&](GameWindow *w)
	{
		if (!w || w->winIsHidden())
			return;
		++shown;
		Int x, y, cw, ch;
		windowRect(w, x, y, cw, ch);
		if (x < px || y < py || x + cw > px + pw || y + ch > py + ph)
		{
			++outside;
			logWindow(lf, "  OUTSIDE THE PANEL", w);
		}
	};
	for (const Tab &t : s_tabs)
		check(t.window);
	for (const Entry &e : s_entries)
	{
		check(e.window);
		check(e.slider);
	}
	check(s_prepareButton);
	check(s_helpBox);
	fprintf(lf, "tab %s: %d controls shown, %d outside the panel, %d stock windows hidden\n", s_tabs[s_tab].name, shown, outside, (int)s_hiddenStock.size());
	fflush(lf);
}

WindowMsgHandledType strengthSliderInput(GameWindow *window, UnsignedInt msg, WindowMsgData mData1, WindowMsgData mData2)
{
	if (msg == GWM_LEFT_DOWN || msg == GWM_LEFT_DRAG || msg == GWM_LEFT_UP)
	{
		SliderData *s = (SliderData *)window->winGetUserData();
		Int sx = 0, sy = 0, w = 0, h = 0;
		window->winGetScreenPosition(&sx, &sy);
		window->winGetSize(&w, &h);
		if (!s || w <= 0)
			return MSG_HANDLED;
		const Int mouseX = (Int)(mData1 & 0xFFFF);
		const Int value = EnhancedGraphicsLayout::valueAt(mouseX, sx, w, h, s->minVal, s->maxVal, 5);
		if (FILE *lf = clickLog())
		{
			fprintf(lf, "  slider msg %u mouse %d -> value %d (was %d)\n", msg, mouseX, value, s->position);
			fflush(lf);
		}
		if (value != s->position)
			TheWindowManager->winSendSystemMsg(window, GSM_SET_SLIDER, value, 0);
		return MSG_HANDLED;
	}
	return GadgetHorizontalSliderInput(window, msg, mData1, mData2);
}

GameWindow *cloneSlider(GameWindow *panel, GameWindow *tpl, const AsciiString &name, Int x, Int y, Int w, Int h, Int most)
{
	WinInstanceData inst;
	inst = *tpl->winGetInstanceData();
	inst.m_text = nullptr;      // owned by the template window
	inst.m_tooltip = nullptr;
	inst.m_videoBuffer = nullptr;
	inst.m_textLabelString.clear();
	inst.m_tooltipString.clear();
	inst.m_state = 0;
	inst.m_decoratedNameString = name;
	inst.m_id = (Int)TheNameKeyGenerator->nameToKey(name);
	if (!BitIsSet(inst.getStyle(), GWS_HORZ_SLIDER))
		return nullptr;

	SliderData data;
	memset(&data, 0, sizeof(data));
	data.minVal = GraphicsStrength::kMin;
	data.maxVal = most;
	const UnsignedInt status = tpl->winGetStatus() & ~(WIN_STATUS_HIDDEN | WIN_STATUS_DRAGGABLE);
	GameWindow *win = TheWindowManager->gogoGadgetSlider(panel, status, x, y, w, h, &inst, &data, tpl->winGetFont(), FALSE);
	if (!win)
		return nullptr;
	win->winSetWindowId(inst.m_id);
	win->winSetOwner(tpl->winGetOwner());
	GameWindow *thumb = GadgetSliderGetThumb(win);
	// Input goes to the bar itself (see strengthSliderInput), never to the thumb.
	if (thumb)
		thumb->winHide(TRUE);
	win->winSetInputFunc(strengthSliderInput);
	win->winSetDrawFunc(drawStrength);
	return win;
}

} // namespace

namespace EnhancedGraphicsOptions
{

void create(GameWindow *panel, GameWindow *tpl, GameWindow *sliderTpl, GameWindow *acceptButton, GameWindow *backButton)
{
	forget();
	if (!panel || !tpl || !TheWindowManager || !TheGameText || !TheNameKeyGenerator)
		return;
	s_panel = panel;
	s_acceptButton = acceptButton;
	s_backButton = backButton;

	// Already added to this panel (layout reused): just pick the windows up again.
	s_pageSwitch = TheWindowManager->winGetWindowFromId(panel, TheNameKeyGenerator->nameToKey(kPageSwitchName));
	if (s_pageSwitch)
	{
		s_prepareButton = TheWindowManager->winGetWindowFromId(panel, TheNameKeyGenerator->nameToKey(kPrepareName));
		s_helpBox = TheWindowManager->winGetWindowFromId(panel, TheNameKeyGenerator->nameToKey(kHelpName));
		makeHelpText(tpl->winGetFont());
		for (Entry &e : s_entries)
		{
			AsciiString name;
			name.format("OptionsMenu.wnd:%s", e.name);
			e.window = TheWindowManager->winGetWindowFromId(panel, TheNameKeyGenerator->nameToKey(name));
			if (e.strengthId >= 0)
				e.slider = TheWindowManager->winGetWindowFromId(panel, TheNameKeyGenerator->nameToKey(sliderName(e)));
		}
		for (Tab &t : s_tabs)
		{
			AsciiString name;
			name.format("OptionsMenu.wnd:%s", t.name);
			t.window = TheWindowManager->winGetWindowFromId(panel, TheNameKeyGenerator->nameToKey(name));
		}
		measurePageTop();
		s_onEnhancedPage = true;  // force the stock windows to be checked and shown again
		s_hiddenStock.clear();
		showPage(false);
		populate();
		return;
	}

	Int panelX = 0, panelY = 0, panelW = 0, panelH = 0;
	panel->winGetScreenPosition(&panelX, &panelY);
	panel->winGetSize(&panelW, &panelH);
	Int tplX = 0, tplY = 0, tplW = 0, tplH = 0;
	relativeRect(panel, tpl, tplX, tplY, tplW, tplH);
	if (panelW <= 0 || panelH <= 0 || tplW <= 0 || tplH <= 0)
		return;

	// Measure the existing layout: content top/bottom, button row and checkbox row pitch.
	Int contentBottom = 0;
	Int buttonsTop = panelH, buttonsBottom = 0;
	std::vector<std::pair<Int, Int>> buttonSpans;
	std::vector<Int> columnYs;
	for (GameWindow *child = panel->winGetChild(); child; child = child->winGetNext())
	{
		Int x, y, w, h;
		relativeRect(panel, child, x, y, w, h);
		if (child == acceptButton || child == backButton)
		{
			buttonsTop = std::min(buttonsTop, y);
			buttonsBottom = std::max(buttonsBottom, y + h);
			buttonSpans.push_back({ x, x + w });
			continue;
		}
		if (child->winIsHidden())
			continue;
		contentBottom = std::max(contentBottom, y + h);
		if (BitIsSet(child->winGetStyle(), GWS_CHECK_BOX) && std::abs(x - tplX) <= 8)
			columnYs.push_back(y);
	}
	if (contentBottom <= 0)
		contentBottom = tplY + tplH;
	if (buttonSpans.empty())
		buttonsTop = buttonsBottom = panelH;
	measurePageTop();
	if (s_pageTop >= panelH)
		s_pageTop = tplY;

	std::sort(columnYs.begin(), columnYs.end());
	Int rowStep = 0;
	for (size_t i = 1; i < columnYs.size(); ++i)
	{
		const Int d = columnYs[i] - columnYs[i - 1];
		if (d > tplH / 2 && (rowStep == 0 || d < rowStep))
			rowStep = d;
	}
	if (rowStep <= 0)
		rowStep = tplH + tplH / 3;
	const Int margin = std::max(4, std::min(tplX, panelW / 8));

	// Page button ("Enhanced Graphics" / "Standard Settings"), cloned from the panel's own
	// buttons: in the widest free gap of the button row if it fits there, otherwise in one
	// extra row above the buttons (the only growth the panel ever gets).
	GameWindow *buttonTpl = acceptButton ? acceptButton : backButton;
	Int buttonH = tplH;
	if (buttonTpl)
	{
		Int bw = 0;
		buttonTpl->winGetSize(&bw, &buttonH);
	}
	const UnicodeString labelA = TheGameText->fetch("GUI:FAMEnhancedGraphics");
	const UnicodeString labelB = TheGameText->fetch("GUI:FAMStandardSettings");
	auto neededWidth = [&](GameFont *f)
	{
		return std::max(measureText(f, labelA, tplW), measureText(f, labelB, tplW)) + buttonH;
	};
	Int switchX = 0, switchY = 0, switchW = 0, switchH = buttonH;
	GameFont *switchFont = buttonTpl ? buttonTpl->winGetFont() : tpl->winGetFont();
	{
		std::sort(buttonSpans.begin(), buttonSpans.end());
		Int bestStart = margin, bestW = 0, cursor = margin;
		for (const auto &span : buttonSpans)
		{
			if (span.first - cursor > bestW)
			{
				bestStart = cursor;
				bestW = span.first - cursor;
			}
			cursor = std::max(cursor, span.second);
		}
		if (panelW - margin - cursor > bestW)
		{
			bestStart = cursor;
			bestW = panelW - margin - cursor;
		}
		// Prefer the buttons' own font; fall back to the smaller checkbox font if needed.
		const Int rowSpace = bestW - 16;
		if (buttonTpl && !buttonSpans.empty() && neededWidth(switchFont) > rowSpace && neededWidth(tpl->winGetFont()) <= rowSpace)
			switchFont = tpl->winGetFont();
		if (buttonTpl && !buttonSpans.empty() && neededWidth(switchFont) <= rowSpace)
		{
			switchW = neededWidth(switchFont);
			switchX = bestStart + (bestW - switchW) / 2;
			switchY = buttonsTop;
			switchH = buttonsBottom - buttonsTop;
		}
		else
		{
			const Int rowGap = std::max(4, rowStep - tplH);
			const Int grow = buttonH + rowGap;
			if (neededWidth(switchFont) > panelW - 2 * margin)
				switchFont = tpl->winGetFont();
			switchW = std::min(panelW - 2 * margin, neededWidth(switchFont));
			switchX = (panelW - switchW) / 2;
			switchY = std::max(contentBottom + 4, buttonsTop - rowGap / 2);
			panel->winSetSize(panelW, panelH + grow);
			for (GameWindow *button : { acceptButton, backButton })
			{
				if (!button || button->winGetParent() != panel)
					continue;
				Int bx = 0, by = 0;
				button->winGetPosition(&bx, &by);
				button->winSetPosition(bx, by + grow);
			}
			buttonsTop = switchY + buttonH + 4;
			panelH += grow;
			const Int screenH = TheDisplay ? (Int)TheDisplay->getHeight() : 600;
			if (panelY + panelH > screenH - 4)
			{
				const Int newScreenY = std::max(0, screenH - 4 - panelH);
				Int rx = 0, ry = 0;
				panel->winGetPosition(&rx, &ry);
				panel->winSetPosition(rx, ry - (panelY - newScreenY));
			}
		}
	}
	if (buttonTpl)
		s_pageSwitch = clonePushButton(panel, buttonTpl, kPageSwitchName, switchFont, switchX, switchY, switchW, switchH);
	else
		s_pageSwitch = cloneCheckBox(panel, tpl, "FAMEnhancedGraphicsPage", switchX, switchY, switchW, tplH);

	// The enhanced page: tabs, then a row per setting (see EnhancedGraphicsLayout.h).
	const bool sliders = sliderTpl && BitIsSet(sliderTpl->winGetStyle(), GWS_HORZ_SLIDER);
	GameFont *font = tpl->winGetFont();
	EnhancedGraphicsLayout::Input in = {};
	in.panelW = panelW;
	in.areaTop = s_pageTop;
	in.areaBottom = std::max(s_pageTop + tplH, (switchY < buttonsTop ? switchY : buttonsTop) - 4);
	in.margin = margin;
	in.lineH = tplH;
	in.tabs = TAB_COUNT;
	in.rows = 1;
	in.labelW = tplW / 2;
	Int measureW = 0;
	for (const EnhancedGraphicsHelp::Help &help : EnhancedGraphicsHelp::kHelp)
		if (help.measure[0])
			measureW = std::max(measureW, measureText(font, help.measure, tplH * 3));
	in.percentW = measureW + tplH / 3 + measureText(font, L"200%", tplH * 2) + 2;
	// The explanation box fits the longest explanation.
	s_helpWrapW = panelW - 2 * margin - 2 * helpPadding(tplH);
	if (DisplayString *ds = (buttonTpl && TheDisplayStringManager) ? TheDisplayStringManager->newDisplayString() : nullptr)
	{
		ds->setFont(font);
		ds->setWordWrap(s_helpWrapW);
		Int tallest = 0;
		auto fit = [&](const UnicodeString &text)
		{
			Int tw = 0, th = 0;
			ds->setText(text);
			ds->getSize(&tw, &th);
			tallest = std::max(tallest, th);
		};
		fit(introHelp());
		fit(EnhancedGraphicsHelp::kPrepare);
		for (const Entry &e : s_entries)
			fit(helpFor(e));
		TheDisplayStringManager->freeDisplayString(ds);
		in.helpH = tallest > 0 ? tallest + 2 * helpPadding(tplH) : 0;
	}
	for (Int t = 0; t < TAB_COUNT; ++t)
	{
		in.tabTextW = std::max(in.tabTextW, measureText(font, TheGameText->fetch(s_tabs[t].label), tplH * 4));
		in.rows = std::max(in.rows, (Int)s_tabs[t].entries.size() + (t == TAB_TEXTURES ? 1 : 0));
	}
	for (const Entry &e : s_entries)
	{
		// (a quality entry at its longest)
		UnicodeString text = TheGameText->fetch(e.label);
		if (e.kind == KIND_LEVEL)
		{
			text.concat(L": ");
			text.concat(TheGameText->fetch("GUI:QualityMedium"));
		}
		in.labelW = std::max(in.labelW, measureText(font, text, tplW / 2) + tplH + tplH / 4);
	}
	const EnhancedGraphicsLayout::Layout layout = EnhancedGraphicsLayout::compute(in);
	s_valueW = layout.percentW;
	if (buttonTpl && layout.helpH > 0)
	{
		const EnhancedGraphicsLayout::Rect r = layout.help();
		s_helpBox = clonePushButton(panel, buttonTpl, kHelpName, font, r.x, r.y, r.w, r.h);
		if (s_helpBox)
		{
			s_helpBox->winEnable(FALSE);  // only to be read
			s_helpBox->winSetDrawFunc(drawHelp);
			makeHelpText(font);
		}
	}

	for (Int t = 0; t < TAB_COUNT; ++t)
	{
		Tab &tab = s_tabs[t];
		if (buttonTpl)
		{
			AsciiString name;
			name.format("OptionsMenu.wnd:%s", tab.name);
			const EnhancedGraphicsLayout::Rect r = layout.tab(t);
			tab.window = clonePushButton(panel, buttonTpl, name.str(), font, r.x, r.y, r.w, r.h);
			if (tab.window)
			{
				GadgetButtonSetText(tab.window, TheGameText->fetch(tab.label));
				tab.window->winSetDrawFunc(drawTab);
			}
		}
		Int row = 0;
		for (Int i : tab.entries)
		{
			Entry &e = s_entries[i];
			const EnhancedGraphicsLayout::Rect r = layout.label(row);
			e.window = cloneCheckBox(panel, tpl, e.name, r.x, r.y, r.w, r.h);
			if (e.window)
			{
				if (e.kind == KIND_CHECK)
					GadgetCheckBoxSetText(e.window, TheGameText->fetch(e.label));
				const EnhancedGraphicsLayout::Rect b = layout.slider(row);
				if (sliders && e.strengthId >= 0)
					e.slider = cloneSlider(panel, sliderTpl, sliderName(e), b.x, b.y, b.w, b.h, GraphicsStrength::most(e.strengthId));
				if (e.slider)
					e.slider->winSetFont(font);
			}
			++row;
		}
		if (t == TAB_TEXTURES && buttonTpl)
		{
			const EnhancedGraphicsLayout::Rect r = layout.label(row);
			Int w = 0;
			for (const char *label : { "GUI:FAMPrepareTextures", "GUI:FAMPreparingTexturesHours", "GUI:FAMPrepareTexturesOff", "GUI:FAMTexturesPrepared" })
				w = std::max(w, measureText(font, TheGameText->fetch(label), tplH * 8) + tplH);
			s_prepareButton = clonePushButton(panel, buttonTpl, kPrepareName, font, r.x, r.y, std::min(w, layout.innerW), r.h);
		}
	}
	if (FILE *lf = clickLog())
	{
		Int dw = TheDisplay ? (Int)TheDisplay->getWidth() : 0, dh = TheDisplay ? (Int)TheDisplay->getHeight() : 0;
		fprintf(lf, "display %dx%d ui width %d origin %d; page %d to %d, line %d, step %d, labels %d, bars %d, values %d, explanation %d (needs %d)\n", dw, dh,
			TheDisplay ? TheDisplay->getUILayoutWidth() : 0, TheDisplay ? TheDisplay->getUILayoutOriginX() : 0,
			s_pageTop, in.areaBottom, tplH, layout.step, layout.labelW, layout.sliderW, layout.percentW, layout.helpH, in.helpH);
		logWindow(lf, "panel", panel);
		logWindow(lf, "slider template", sliderTpl);
		for (Int i = 0; i < E_COUNT; ++i)
		{
			logWindow(lf, "  check", s_entries[i].window);
			if (s_entries[i].slider)
			{
				logWindow(lf, "  slider", s_entries[i].slider);
			}
		}
		fflush(lf);
	}
	s_onEnhancedPage = true;  // hides our controls below
	showPage(false);
	populate();
}

void noteMouse(UnsignedInt msg, Int x, Int y, GameWindow *hit, Bool grabbed)
{
	if (!s_onEnhancedPage || !s_panel || s_panel->winIsHidden())
		return;
	if (msg != GWM_LEFT_DOWN && msg != GWM_LEFT_UP)
		return;
	FILE *lf = clickLog();
	if (!lf)
		return;
	fprintf(lf, "%s at %d,%d%s\n", msg == GWM_LEFT_DOWN ? "press" : "release", x, y, grabbed ? " (grabbed)" : "");
	for (GameWindow *w = hit; w; w = w->winGetParent())
	{
		logWindow(lf, w == hit ? "  hit" : "   in", w);
		if (w == s_panel)
			break;
	}
	fflush(lf);
}

void showStockPage()
{
	if (s_inGame)
	{
		// The stock detail settings cannot change during a match: show only ours.
		showPage(true);
		if (s_pageSwitch)
			s_pageSwitch->winHide(TRUE);
		return;
	}
	if (s_pageSwitch)
		s_pageSwitch->winHide(FALSE);
	showPage(false);
}

void setInGame(Bool inGame)
{
	s_inGame = inGame ? true : false;
}

GameWindow *createAdvancedButton(GameWindow *detailCombo, GameWindow *templateButton)
{
	s_advancedButton = nullptr;
	if (!detailCombo || !templateButton || !TheWindowManager || !TheGameText || !TheNameKeyGenerator)
		return nullptr;
	GameWindow *parent = detailCombo->winGetParent();
	if (!parent)
		return nullptr;
	const NameKeyType id = TheNameKeyGenerator->nameToKey(kAdvancedButtonName);
	if (GameWindow *existing = TheWindowManager->winGetWindowFromId(parent, id))
	{
		s_advancedButton = existing;
		return existing;
	}

	const Rect combo = childRect(detailCombo);
	const Int gap = std::max(6, combo.h / 3);
	GameFont *font = detailCombo->winGetFont() ? detailCombo->winGetFont() : templateButton->winGetFont();
	const UnicodeString label = TheGameText->fetch("GUI:FAMAdvancedGraphics");

	const Int textW = measureText(font, label, combo.h * 6);
	const Int buttonW = textW + combo.h;

	// Right edge of the free space on the Detail row: the nearest window to the right,
	// or the enclosing frame / parent edge with the same margin as on the left.
	Int pw = 0, ph = 0;
	parent->winGetSize(&pw, &ph);
	Int rowRight = pw - std::max(4, std::min(combo.x, pw / 8));
	for (GameWindow *c = parent->winGetChild(); c; c = c->winGetNext())
	{
		if (c == detailCombo)
			continue;
		const Rect cr = childRect(c);
		if (cr.contains(combo))
		{
			rowRight = std::min(rowRight, cr.x + cr.w - (combo.x - cr.x));
			continue;
		}
		const bool sameRow = cr.y < combo.y + combo.h && combo.y < cr.y + cr.h;
		if (sameRow && cr.x >= combo.x + combo.w / 2)
			rowRight = std::min(rowRight, cr.x - gap);
	}

	// The dropdown keeps its width when there is room beside it, otherwise it gives up
	// just enough (but never below 40% of its width).
	Int comboW = combo.w;
	if (combo.x + comboW + gap + buttonW > rowRight)
		comboW = std::max(combo.w * 2 / 5, rowRight - combo.x - gap - buttonW);
	if (comboW != combo.w)
		detailCombo->winSetSize(comboW, combo.h);
	const Int x = combo.x + comboW + gap;
	const Rect r = { x, combo.y, std::max(combo.h * 2, std::min(buttonW, rowRight - x)), combo.h };

	WinInstanceData inst;
	inst = *templateButton->winGetInstanceData();
	inst.m_text = nullptr;      // owned by the template window
	inst.m_tooltip = nullptr;
	inst.m_videoBuffer = nullptr;
	inst.m_textLabelString.clear();
	inst.m_tooltipString.clear();
	inst.m_state = 0;
	inst.m_decoratedNameString = kAdvancedButtonName;
	inst.m_id = (Int)id;

	const UnsignedInt status = templateButton->winGetStatus() & ~WIN_STATUS_HIDDEN;
	GameWindow *win = TheWindowManager->gogoGadgetPushButton(parent, status, r.x, r.y, r.w, r.h, &inst,
		font, FALSE);
	if (!win)
		return nullptr;
	win->winSetWindowId(inst.m_id);
	win->winSetOwner(templateButton->winGetOwner());
	win->winSetFont(font);
	GadgetButtonSetText(win, label);
	s_advancedButton = win;
	return win;
}

Bool isAdvancedButton(GameWindow *control)
{
	return control && control == s_advancedButton;
}

void populate()
{
	if (!TheGlobalData)
		return;
	setEntry(E_POST_PROCESSING, TheGlobalData->m_enablePostProcessing);
	setLevel(E_SUN_SHADOWS, TheGlobalData->m_sunShadows);
	setLevel(E_RAY_TRACING, TheGlobalData->m_rayTracing);
	setLevel(E_AMBIENT_OCCLUSION, TheGlobalData->m_ambientOcclusion);
	setEntry(E_PER_PIXEL_LIGHTING, TheGlobalData->m_perPixelLighting);
	setEntry(E_DYNAMIC_LIGHTS, TheGlobalData->m_dynamicLights);
	setEntry(E_WATER_REFLECTIONS, TheGlobalData->m_waterReflections);
	setEntry(E_BLOOM, TheGlobalData->m_postProcessBloom);
	setEntry(E_FILMIC, TheGlobalData->m_postProcessFilmic);
	setEntry(E_COLOUR_GRADING, TheGlobalData->m_colourGrading);
	setEntry(E_SHARPEN, TheGlobalData->m_postProcessSharpen);
	setEntry(E_VIGNETTE, TheGlobalData->m_postProcessVignette);
	setEntry(E_FXAA, TheGlobalData->m_postProcessFXAA);
	setLevel(E_GLOBAL_ILLUMINATION, TheGlobalData->m_globalIllumination);
	setEntry(E_LIGHT_SHAFTS, TheGlobalData->m_lightShafts);
	setEntry(E_ATMOSPHERIC_HAZE, TheGlobalData->m_atmosphericHaze);
	setEntry(E_SOFT_PARTICLES, TheGlobalData->m_softParticles);
	setEntry(E_HEAT_DISTORTION, TheGlobalData->m_heatDistortion);
	setEntry(E_TEMPORAL_AA, TheGlobalData->m_temporalAA);
	setEntry(E_SURFACE_DETAIL, TheGlobalData->m_surfaceDetail);
	setEntry(E_CLOSEUP_DETAIL, TheGlobalData->m_closeupDetail);
	setEntry(E_NEW_GROUND, TheGlobalData->m_newGround);
	setEntry(E_GAS_CLOUDS, TheGlobalData->m_gasClouds);
	setEntry(E_ENERGY_BEAMS, TheGlobalData->m_energyBeams);
	setEntry(E_SUPERWEAPONS, TheGlobalData->m_superweapons);
	setEntry(E_FULLER_TREES, TheGlobalData->m_fullerTrees);
	setEntry(E_NATURAL_LIGHT, TheGlobalData->m_naturalLight);
	setEntry(E_SURFACE_REFLECTIONS, TheGlobalData->m_surfaceReflections);
	setEntry(E_NEW_MODELS, TheGlobalData->m_newModels);
	setEntry(E_NEW_ANIMATIONS, TheGlobalData->m_newAnimations);
	setEntry(E_WIDE_VIEW, TheGlobalData->m_wideView);
	setEntry(E_AI_UPSCALING, TheGlobalData->m_aiUpscaling);
	setEntry(E_WATER_DETAIL, TheGlobalData->m_waterDetail);
	setEntry(E_CLOUD_SHADOWS, TheGlobalData->m_cloudShadows);
	setEntry(E_WET_GROUND, TheGlobalData->m_wetGround);
	setEntry(E_DAY_NIGHT, TheGlobalData->m_dayNightCycle);
	setEntry(E_WEATHER, TheGlobalData->m_dynamicWeather);
	setEntry(E_RAIN, TheGlobalData->m_rain);
	setEntry(E_WIND_SWAY, TheGlobalData->m_windSway);
	setEntry(E_SPARKS, TheGlobalData->m_sparks);
	setEntry(E_FIREBALLS, TheGlobalData->m_fireballs);
	setEntry(E_BATTLE_DAMAGE, TheGlobalData->m_battleDamage);
	setEntry(E_DEPTH_OF_FIELD, TheGlobalData->m_depthOfField);
	setEntry(E_MOTION_BLUR, TheGlobalData->m_motionBlur);
	setEntry(E_LIT_SMOKE, TheGlobalData->m_litSmoke);
	setEntry(E_VOLUMETRIC_SMOKE, TheGlobalData->m_volumetricSmoke);
	setEntry(E_DUST_DEBRIS, TheGlobalData->m_dustDebris);
	setEntry(E_MATERIALS, TheGlobalData->m_materials);
	setEntry(E_WORLD_REACTIONS, TheGlobalData->m_worldReactions);
	setEntry(E_GROUND_DETAIL, TheGlobalData->m_groundDetail);
	setEntry(E_COMBAT_LIGHTING, TheGlobalData->m_combatLighting);
	setEntry(E_NIGHT_LIGHTS, TheGlobalData->m_nightLights);
	setEntry(E_DYNAMIC_SKY, TheGlobalData->m_dynamicSky);
	setEntry(E_LIVING_FOLIAGE, TheGlobalData->m_livingFoliage);
	setEntry(E_DESTRUCTION, TheGlobalData->m_destruction);
	setEntry(E_TEXTURE_UPGRADES, TheGlobalData->m_textureUpgrades);
	setEntry(E_DYNAMIC_GRADING, TheGlobalData->m_dynamicGrading);
	setEntry(E_AUTO_EXPOSURE, TheGlobalData->m_autoExposure);
	setEntry(E_FIRE_GLOW, TheGlobalData->m_fireGlow);
	setEntry(E_FIRE_LIGHTS, TheGlobalData->m_fireLights);
	setEntry(E_SHOCKWAVES, TheGlobalData->m_shockwaves);
	setLevel(E_UPSCALING, TheGlobalData->m_upscaling);
	setEntry(E_HDR_OUTPUT, TheGlobalData->m_hdrOutput);
	for (Entry &e : s_entries)
		if (e.strengthId >= 0)
			setStrength(e, TheGlobalData->m_graphicsStrength[e.strengthId]);
}

void setDefaults()
{
	const GraphicsAbility::Start start = GraphicsAbility::start();
	setEntry(E_POST_PROCESSING, TRUE);
	setLevel(E_SUN_SHADOWS, start.sunShadows);
	setLevel(E_RAY_TRACING, 0);
	setLevel(E_AMBIENT_OCCLUSION, start.ambientOcclusion);
	setEntry(E_PER_PIXEL_LIGHTING, TRUE);
	setEntry(E_DYNAMIC_LIGHTS, TRUE);
	setEntry(E_WATER_REFLECTIONS, TRUE);
	setEntry(E_BLOOM, TRUE);
	setEntry(E_FILMIC, TRUE);
	setEntry(E_COLOUR_GRADING, TRUE);
	setEntry(E_SHARPEN, TRUE);
	setEntry(E_VIGNETTE, FALSE);
	setEntry(E_FXAA, TRUE);
	setLevel(E_GLOBAL_ILLUMINATION, 0);
	setEntry(E_LIGHT_SHAFTS, start.lightShafts);
	setEntry(E_ATMOSPHERIC_HAZE, TRUE);
	setEntry(E_SOFT_PARTICLES, TRUE);
	setEntry(E_HEAT_DISTORTION, TRUE);
	setEntry(E_TEMPORAL_AA, TRUE);
	setEntry(E_SURFACE_DETAIL, TRUE);
	setEntry(E_CLOSEUP_DETAIL, TRUE);
	setEntry(E_NEW_GROUND, TRUE);
	setEntry(E_GAS_CLOUDS, TRUE);
	setEntry(E_ENERGY_BEAMS, TRUE);
	setEntry(E_SUPERWEAPONS, TRUE);
	setEntry(E_FULLER_TREES, TRUE);
	setEntry(E_NATURAL_LIGHT, TRUE);
	setEntry(E_SURFACE_REFLECTIONS, start.surfaceReflections);
	setEntry(E_NEW_MODELS, TRUE);
	setEntry(E_NEW_ANIMATIONS, TRUE);
	setEntry(E_WIDE_VIEW, TRUE);
	setEntry(E_AI_UPSCALING, TRUE);
	setEntry(E_WATER_DETAIL, TRUE);
	setEntry(E_CLOUD_SHADOWS, TRUE);
	setEntry(E_WET_GROUND, TRUE);
	setEntry(E_DAY_NIGHT, TRUE);
	setEntry(E_WEATHER, TRUE);
	setEntry(E_RAIN, TRUE);
	setEntry(E_WIND_SWAY, TRUE);
	setEntry(E_SPARKS, TRUE);
	setEntry(E_FIREBALLS, TRUE);
	setEntry(E_BATTLE_DAMAGE, TRUE);
	setEntry(E_DEPTH_OF_FIELD, FALSE);
	setEntry(E_MOTION_BLUR, FALSE);
	setEntry(E_LIT_SMOKE, TRUE);
	setEntry(E_VOLUMETRIC_SMOKE, start.volumetricSmoke);
	setEntry(E_DUST_DEBRIS, TRUE);
	setEntry(E_MATERIALS, TRUE);
	setEntry(E_WORLD_REACTIONS, TRUE);
	setEntry(E_GROUND_DETAIL, TRUE);
	setEntry(E_COMBAT_LIGHTING, TRUE);
	setEntry(E_NIGHT_LIGHTS, TRUE);
	setEntry(E_DYNAMIC_SKY, TRUE);
	setEntry(E_LIVING_FOLIAGE, TRUE);
	setEntry(E_DESTRUCTION, TRUE);
	setEntry(E_TEXTURE_UPGRADES, TRUE);
	setEntry(E_DYNAMIC_GRADING, TRUE);
	setEntry(E_AUTO_EXPOSURE, TRUE);
	setEntry(E_FIRE_GLOW, TRUE);
	setEntry(E_FIRE_LIGHTS, TRUE);
	setEntry(E_SHOCKWAVES, TRUE);
	setLevel(E_UPSCALING, start.upscaling);
	setEntry(E_HDR_OUTPUT, TRUE);
	for (Entry &e : s_entries)
		setStrength(e, GraphicsStrength::kDefault);
}

void save(OptionPreferences *pref)
{
	if (!TheWritableGlobalData || !s_entries[E_POST_PROCESSING].window)
		return;
	GlobalData *g = TheWritableGlobalData;
	g->m_enablePostProcessing = isChecked(s_entries[E_POST_PROCESSING]);
	g->m_sunShadows = s_entries[E_SUN_SHADOWS].level;
	g->m_rayTracing = s_entries[E_RAY_TRACING].level;
	g->m_ambientOcclusion = s_entries[E_AMBIENT_OCCLUSION].level;
	g->m_perPixelLighting = isChecked(s_entries[E_PER_PIXEL_LIGHTING]);
	g->m_dynamicLights = isChecked(s_entries[E_DYNAMIC_LIGHTS]);
	g->m_waterReflections = isChecked(s_entries[E_WATER_REFLECTIONS]);
	g->m_postProcessBloom = isChecked(s_entries[E_BLOOM]);
	g->m_postProcessFilmic = isChecked(s_entries[E_FILMIC]);
	g->m_colourGrading = isChecked(s_entries[E_COLOUR_GRADING]);
	for (const Entry &e : s_entries)
		if (e.strengthId >= 0 && e.slider)
			g->m_graphicsStrength[e.strengthId] = getStrength(e);
	g->m_postProcessSharpen = isChecked(s_entries[E_SHARPEN]);
	g->m_postProcessVignette = isChecked(s_entries[E_VIGNETTE]);
	g->m_postProcessFXAA = isChecked(s_entries[E_FXAA]);
	g->m_globalIllumination = s_entries[E_GLOBAL_ILLUMINATION].level;
	g->m_lightShafts = isChecked(s_entries[E_LIGHT_SHAFTS]);
	g->m_atmosphericHaze = isChecked(s_entries[E_ATMOSPHERIC_HAZE]);
	g->m_softParticles = isChecked(s_entries[E_SOFT_PARTICLES]);
	g->m_heatDistortion = isChecked(s_entries[E_HEAT_DISTORTION]);
	g->m_temporalAA = isChecked(s_entries[E_TEMPORAL_AA]);
	g->m_surfaceDetail = isChecked(s_entries[E_SURFACE_DETAIL]);
	g->m_closeupDetail = isChecked(s_entries[E_CLOSEUP_DETAIL]);
	g->m_newGround = isChecked(s_entries[E_NEW_GROUND]);
	g->m_gasClouds = isChecked(s_entries[E_GAS_CLOUDS]);
	g->m_energyBeams = isChecked(s_entries[E_ENERGY_BEAMS]);
	g->m_superweapons = isChecked(s_entries[E_SUPERWEAPONS]);
	g->m_fullerTrees = isChecked(s_entries[E_FULLER_TREES]);
	g->m_naturalLight = isChecked(s_entries[E_NATURAL_LIGHT]);
	g->m_surfaceReflections = isChecked(s_entries[E_SURFACE_REFLECTIONS]);
	g->m_newModels = isChecked(s_entries[E_NEW_MODELS]);
	g->m_newAnimations = isChecked(s_entries[E_NEW_ANIMATIONS]);
	g->m_wideView = isChecked(s_entries[E_WIDE_VIEW]);
	g->m_aiUpscaling = isChecked(s_entries[E_AI_UPSCALING]);
	g->m_waterDetail = isChecked(s_entries[E_WATER_DETAIL]);
	g->m_cloudShadows = isChecked(s_entries[E_CLOUD_SHADOWS]);
	g->m_wetGround = isChecked(s_entries[E_WET_GROUND]);
	g->m_dayNightCycle = isChecked(s_entries[E_DAY_NIGHT]);
	g->m_dynamicWeather = isChecked(s_entries[E_WEATHER]);
	g->m_rain = isChecked(s_entries[E_RAIN]);
	g->m_windSway = isChecked(s_entries[E_WIND_SWAY]);
	g->m_sparks = isChecked(s_entries[E_SPARKS]);
	g->m_fireballs = isChecked(s_entries[E_FIREBALLS]);
	g->m_battleDamage = isChecked(s_entries[E_BATTLE_DAMAGE]);
	g->m_depthOfField = isChecked(s_entries[E_DEPTH_OF_FIELD]);
	g->m_motionBlur = isChecked(s_entries[E_MOTION_BLUR]);
	g->m_litSmoke = isChecked(s_entries[E_LIT_SMOKE]);
	g->m_volumetricSmoke = isChecked(s_entries[E_VOLUMETRIC_SMOKE]);
	g->m_dustDebris = isChecked(s_entries[E_DUST_DEBRIS]);
	g->m_materials = isChecked(s_entries[E_MATERIALS]);
	g->m_worldReactions = isChecked(s_entries[E_WORLD_REACTIONS]);
	g->m_groundDetail = isChecked(s_entries[E_GROUND_DETAIL]);
	g->m_combatLighting = isChecked(s_entries[E_COMBAT_LIGHTING]);
	g->m_nightLights = isChecked(s_entries[E_NIGHT_LIGHTS]);
	g->m_dynamicSky = isChecked(s_entries[E_DYNAMIC_SKY]);
	g->m_livingFoliage = isChecked(s_entries[E_LIVING_FOLIAGE]);
	g->m_destruction = isChecked(s_entries[E_DESTRUCTION]);
	g->m_textureUpgrades = isChecked(s_entries[E_TEXTURE_UPGRADES]);
	g->m_dynamicGrading = isChecked(s_entries[E_DYNAMIC_GRADING]);
	g->m_autoExposure = isChecked(s_entries[E_AUTO_EXPOSURE]);
	g->m_fireGlow = isChecked(s_entries[E_FIRE_GLOW]);
	g->m_fireLights = isChecked(s_entries[E_FIRE_LIGHTS]);
	g->m_shockwaves = isChecked(s_entries[E_SHOCKWAVES]);
	g->m_upscaling = s_entries[E_UPSCALING].level;
	g->m_hdrOutput = isChecked(s_entries[E_HDR_OUTPUT]);
	if (pref)
	{
		pref->setEnablePostProcessing(g->m_enablePostProcessing);
		pref->setSunShadows(g->m_sunShadows);
		pref->setRayTracing(g->m_rayTracing);
		pref->setAmbientOcclusion(g->m_ambientOcclusion);
		pref->setPerPixelLighting(g->m_perPixelLighting);
		pref->setDynamicLights(g->m_dynamicLights);
		pref->setWaterReflections(g->m_waterReflections);
		pref->setPostProcessBloom(g->m_postProcessBloom);
		pref->setPostProcessFilmic(g->m_postProcessFilmic);
		pref->setPostProcessSharpen(g->m_postProcessSharpen);
		pref->setPostProcessVignette(g->m_postProcessVignette);
		pref->setPostProcessFXAA(g->m_postProcessFXAA);
		pref->setGlobalIllumination(g->m_globalIllumination);
		pref->setLightShafts(g->m_lightShafts);
		pref->setAtmosphericHaze(g->m_atmosphericHaze);
		pref->setSoftParticles(g->m_softParticles);
		pref->setHeatDistortion(g->m_heatDistortion);
		pref->setTemporalAA(g->m_temporalAA);
		pref->setColourGrading(g->m_colourGrading);
		pref->setSurfaceDetail(g->m_surfaceDetail);
		pref->setCloseupDetail(g->m_closeupDetail);
		pref->setNewGround(g->m_newGround);
		pref->setGasClouds(g->m_gasClouds);
		pref->setEnergyBeams(g->m_energyBeams);
		pref->setSuperweapons(g->m_superweapons);
		pref->setFullerTrees(g->m_fullerTrees);
		pref->setNaturalLight(g->m_naturalLight);
		pref->setSurfaceReflections(g->m_surfaceReflections);
		pref->setNewModels(g->m_newModels);
		pref->setNewAnimations(g->m_newAnimations);
		pref->setWideView(g->m_wideView);
		pref->setAiUpscaling(g->m_aiUpscaling);
		pref->setWaterDetail(g->m_waterDetail);
		pref->setCloudShadows(g->m_cloudShadows);
		pref->setWetGround(g->m_wetGround);
		pref->setDayNightCycle(g->m_dayNightCycle);
		pref->setDynamicWeather(g->m_dynamicWeather);
		pref->setRain(g->m_rain);
		pref->setWindSway(g->m_windSway);
		pref->setSparks(g->m_sparks);
		pref->setFireballs(g->m_fireballs);
		pref->setBattleDamage(g->m_battleDamage);
		pref->setDepthOfField(g->m_depthOfField);
		pref->setMotionBlur(g->m_motionBlur);
		pref->setLitSmoke(g->m_litSmoke);
		pref->setVolumetricSmoke(g->m_volumetricSmoke);
		pref->setFireGlow(g->m_fireGlow);
		pref->setFireLights(g->m_fireLights);
		pref->setDustDebris(g->m_dustDebris);
		pref->setMaterials(g->m_materials);
		pref->setWorldReactions(g->m_worldReactions);
		pref->setGroundDetail(g->m_groundDetail);
		pref->setCombatLighting(g->m_combatLighting);
		pref->setNightLights(g->m_nightLights);
		pref->setDynamicSky(g->m_dynamicSky);
		pref->setLivingFoliage(g->m_livingFoliage);
		pref->setDestruction(g->m_destruction);
		pref->setTextureUpgrades(g->m_textureUpgrades);
		pref->setDynamicGrading(g->m_dynamicGrading);
		pref->setAutoExposure(g->m_autoExposure);
		pref->setShockwaves(g->m_shockwaves);
		pref->setUpscaling(g->m_upscaling);
		pref->setHDROutput(g->m_hdrOutput);
		for (Int i = 0; i < GraphicsStrength::COUNT; ++i)
			pref->setGraphicsStrength(i, g->m_graphicsStrength[i]);
	}
}

Bool handleSelected(GameWindow *control)
{
	if (!control)
		return FALSE;
	if (control == s_pageSwitch && s_pageSwitch)
	{
		showPage(!s_onEnhancedPage);
		return TRUE;
	}
	for (Int t = 0; t < TAB_COUNT; ++t)
	{
		if (s_tabs[t].window != control)
			continue;
		s_tab = t;
		showTab();
		tick();
		return TRUE;
	}
	if (control == s_prepareButton && s_prepareButton)
	{
		pressPrepare();
		tick();
		return TRUE;
	}
	for (Entry &e : s_entries)
	{
		if (e.window != control)
			continue;
		if (e.kind == KIND_LEVEL)
		{
			e.level = (e.level + 1) % 4;
			refreshLevel(e);
		}
		refreshSlider(e);
		return TRUE;
	}
	return FALSE;
}

// Starts it (it carries on in the menus after the options close), or pauses it.
void pressPrepare()
{
	if (!TheDisplay)
		return;
	const Int progress = TheDisplay->famPrepareAllProgress();
	TheDisplay->famPrepareAllTextures(progress < 0 || progress >= 100 ? TRUE : FALSE);
}

UnicodeString prepareLabel()
{
	const Int progress = TheDisplay ? TheDisplay->famPrepareAllProgress() : -1;
	UnicodeString label;
	if (progress >= 100)
		label = TheGameText->fetch("GUI:FAMTexturesPrepared");
	else if (progress >= 0)
	{
		Int done = 0, total = 0, minutes = -1;
		TheDisplay->famPrepareAllStatus(done, total, minutes);
		if (minutes >= 60)
			label.format(TheGameText->fetch("GUI:FAMPreparingTexturesHours").str(), done, total, minutes / 60, minutes % 60);
		else if (minutes >= 0)
			label.format(TheGameText->fetch("GUI:FAMPreparingTexturesMinutes").str(), done, total, minutes);
		else
			label.format(TheGameText->fetch("GUI:FAMPreparingTextures").str(), done, total);
	}
	else if (!TheGlobalData->isAiUpscaling())
		label = TheGameText->fetch("GUI:FAMPrepareTexturesOff");
	else
		label = TheGameText->fetch("GUI:FAMPrepareTextures");
	return label;
}

void tick()
{
	updateHelp();
	if (!s_prepareButton || !TheGameText || s_prepareButton->winIsHidden())
		return;
	const UnicodeString label = prepareLabel();
	if (label.compare(s_prepareLabel) != 0)
	{
		s_prepareLabel = label;
		GadgetButtonSetText(s_prepareButton, label);
	}
}

Bool ready() { return s_entries[E_POST_PROCESSING].window != nullptr; }

Int tabCount() { return TAB_COUNT; }

const char *tabLabel(Int tab) { return s_tabs[tab].label; }

Int settingCount(Int tab) { return (Int)s_tabs[tab].entries.size(); }

Setting setting(Int tab, Int index)
{
	const Entry &e = s_entries[s_tabs[tab].entries[index]];
	const EnhancedGraphicsHelp::Help *help = EnhancedGraphicsHelp::find(e.name);
	Setting made;
	made.label = e.label;
	made.measure = help ? help->measure : L"";
	made.help = help ? help->text : L"";
	made.levels = e.kind == KIND_LEVEL;
	made.level = made.levels ? e.level : (Int)isChecked(e);
	made.strength = e.slider ? getStrength(e) : -1;
	made.most = GraphicsStrength::most(e.strengthId);
	const GraphicsAbility::Need need = needOf(e);
	made.able = GraphicsAbility::has(need);
	if (!made.able)
	{
		made.why = GraphicsAbility::briefly(need).c_str();
		made.reason = GraphicsAbility::reason(need).c_str();
	}
	return made;
}

void change(Int tab, Int index, Int level, Int strength)
{
	const Int which = s_tabs[tab].entries[index];
	Entry &e = s_entries[which];
	if (e.kind == KIND_LEVEL)
		setLevel(which, level);
	else
		setEntry(which, level != 0);
	if (strength >= 0)
		setStrength(e, strength);
}

UnicodeString modeLine() { return UnicodeString(GraphicsAbility::line().c_str()); }

void tellOnce()
{
	static Bool s_asked = FALSE;
	if (s_asked)
		return;
	s_asked = TRUE;
	if (!GraphicsAbility::isMissing())
		return;
	AsciiString number;
	number.format("%d", GraphicsAbility::messageNumber());
	OptionPreferences pref;
	AsciiString &shown = pref["GraphicsMessageShown"];
	if (shown == number)
		return;
	shown = number;
	pref.write();
	MessageBoxOk(UnicodeString(L"Some graphics features are off"), UnicodeString(GraphicsAbility::message().c_str()), nullptr);
}

void usePreset(Preset preset)
{
	setDefaults();
	if (preset == PRESET_FAST)
	{
		for (Int level : { E_UPSCALING, E_SUN_SHADOWS, E_AMBIENT_OCCLUSION })
			setLevel(level, 1);
		for (Int off : { E_LIGHT_SHAFTS, E_SURFACE_REFLECTIONS, E_WATER_REFLECTIONS, E_GROUND_DETAIL, E_FULLER_TREES, E_CLOSEUP_DETAIL })
			setEntry(off, FALSE);
	}
	else if (preset == PRESET_BEST)
	{
		for (Int level : { E_UPSCALING, E_SUN_SHADOWS, E_AMBIENT_OCCLUSION, E_RAY_TRACING, E_GLOBAL_ILLUMINATION })
			setLevel(level, 3);
	}
}

void shutdown()
{
	// Leave a reused layout on its stock page.
	showPage(false);
	forget();
}

void windowsGone()
{
	forget();
}

} // namespace EnhancedGraphicsOptions
