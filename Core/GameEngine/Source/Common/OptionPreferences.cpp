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

///////////////////////////////////////////////////////////////////////////////////////
// FILE: OptionPreferences.cpp
// Author: Matthew D. Campbell, April 2002
// Description: Saving/Loading of option preferences
///////////////////////////////////////////////////////////////////////////////////////

// INCLUDES ///////////////////////////////////////////////////////////////////////////////////////
#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/AudioSettings.h"
#include "Common/GameAudio.h"
#include "Common/GameLOD.h"
#include "Common/GlobalData.h"
#include "Common/GraphicsStrength.h"
#include "Common/OptionPreferences.h"

#include "GameClient/ClientInstance.h"
#include "GameClient/Display.h"
#include "GameClient/LookAtXlat.h"
#include "GameClient/Mouse.h"

#include "GameLogic/ScriptEngine.h"

#include "GameNetwork/IPEnumeration.h"

OptionPreferences::OptionPreferences()
{
	loadFromIniFile();
}

OptionPreferences::~OptionPreferences()
{
}

Bool OptionPreferences::loadFromIniFile()
{
	if (rts::ClientInstance::getInstanceId() > 1u)
	{
		AsciiString fname;
		fname.format("Options_Instance%.2u.ini", rts::ClientInstance::getInstanceId());
		return load(fname);
	}

	return load("Options.ini");
}

WW3D::MultiSampleModeEnum OptionPreferences::getAntiAliasing() const
{
	OptionPreferences::const_iterator it = find("AntiAliasing");
	if (it == end())
		return WW3D::MULTISAMPLE_MODE_NONE;

	WW3D::MultiSampleModeEnum level = (WW3D::MultiSampleModeEnum)atoi(it->second.str());
	level = clamp(WW3D::MULTISAMPLE_MODE_NONE, level, WW3D::MULTISAMPLE_MODE_8X);
	level = highestBit(level);

	return level;
}

TextureFilterClass::TextureFilterMode OptionPreferences::getTextureFilterMode() const
{
	OptionPreferences::const_iterator it = find("TextureFilter");
	if (it == end())
		return TextureFilterClass::TEXTURE_FILTER_BILINEAR;

	return TextureFilterClass::getTextureFilterMode(it->second.str());
}

TextureFilterClass::AnisotropicFilterMode OptionPreferences::getTextureAnisotropyLevel() const
{
	OptionPreferences::const_iterator it = find("AnisotropyLevel");
	if (it == end())
		return TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC_2X;

	TextureFilterClass::AnisotropicFilterMode level = (TextureFilterClass::AnisotropicFilterMode)atoi(it->second.str());
	level = clamp(TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC_2X, level, TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC_16X);
	level = highestBit(level);

	return level;
}

Int OptionPreferences::getCampaignDifficulty()
{
	OptionPreferences::const_iterator it = find("CampaignDifficulty");
	if (it == end())
		return TheScriptEngine->getGlobalDifficulty();

	Int factor = atoi(it->second.str());
	if (factor < DIFFICULTY_EASY)
		factor = DIFFICULTY_EASY;
	if (factor > DIFFICULTY_HARD)
		factor = DIFFICULTY_HARD;

	return factor;
}

void OptionPreferences::setCampaignDifficulty(Int diff)
{
	AsciiString prefString;
	prefString.format("%d", diff);
	(*this)["CampaignDifficulty"] = prefString;
}

UnsignedInt OptionPreferences::getLANIPAddress()
{
	AsciiString selectedIP = (*this)["IPAddress"];
	IPEnumeration IPs;
	EnumeratedIP *IPlist = IPs.getAddresses();
	while (IPlist)
	{
		if (selectedIP.compareNoCase(IPlist->getIPstring()) == 0)
		{
			return IPlist->getIP();
		}
		IPlist = IPlist->getNext();
	}
	return TheGlobalData->m_defaultIP;
}

void OptionPreferences::setLANIPAddress(AsciiString IP)
{
	(*this)["IPAddress"] = IP;
}

void OptionPreferences::setLANIPAddress(UnsignedInt IP)
{
	AsciiString tmp;
	tmp.format("%d.%d.%d.%d", PRINTF_IP_AS_4_INTS(IP));
	(*this)["IPAddress"] = tmp;
}

UnsignedInt OptionPreferences::getOnlineIPAddress()
{
	AsciiString selectedIP = (*this)["GameSpyIPAddress"];
	IPEnumeration IPs;
	EnumeratedIP *IPlist = IPs.getAddresses();
	while (IPlist)
	{
		if (selectedIP.compareNoCase(IPlist->getIPstring()) == 0)
		{
			return IPlist->getIP();
		}
		IPlist = IPlist->getNext();
	}
	return TheGlobalData->m_defaultIP;
}

void OptionPreferences::setOnlineIPAddress(AsciiString IP)
{
	(*this)["GameSpyIPAddress"] = IP;
}

void OptionPreferences::setOnlineIPAddress(UnsignedInt IP)
{
	AsciiString tmp;
	tmp.format("%d.%d.%d.%d", PRINTF_IP_AS_4_INTS(IP));
	(*this)["GameSpyIPAddress"] = tmp;
}

Bool OptionPreferences::getArchiveReplaysEnabled() const
{
	OptionPreferences::const_iterator it = find("ArchiveReplays");
	if (it == end())
		return FALSE;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getAlternateMouseModeEnabled()
{
	OptionPreferences::const_iterator it = find("UseAlternateMouse");
	if (it == end())
		return TheGlobalData->m_useAlternateMouse;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getRightMouseScrollWithAlternateMouseEnabled() const
{
	OptionPreferences::const_iterator it = find("UseRightMouseScrollWithAlternateMouse");
	if (it == end())
		return TheGlobalData->m_useRightMouseScrollWithAlternateMouse;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

// GeneralsX @feature fbraz3 20/11/2026 Option to enable/disable Command+Left-Click-Drag map panning on macOS
Bool OptionPreferences::getCommandDragScrollEnabled() const
{
	OptionPreferences::const_iterator it = find("UseCommandDragScroll");
	if (it == end())
		return TheGlobalData->m_useCommandDragScroll;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

void OptionPreferences::setCommandDragScrollEnabled(Bool val)
{
	(*this)["UseCommandDragScroll"] = val ? "yes" : "no";
}

// GeneralsX @feature ClaudeCode 22/11/2026 Hor+ camera projection switch for displays wider than 16:9.
// The GENERALSX_ULTRAWIDE_HORPLUS environment variable overrides the Options.ini key UltrawideHorPlus.
Bool OptionPreferences::getUltrawideHorPlusEnabled() const
{
	const char *value = getenv("GENERALSX_ULTRAWIDE_HORPLUS");
	if (value == nullptr || value[0] == '\0')
	{
		OptionPreferences::const_iterator it = find("UltrawideHorPlus");
		if (it == end())
			return TheGlobalData->m_ultrawideHorPlus;

		value = it->second.str();
	}

	if (stricmp(value, "no") == 0 || stricmp(value, "0") == 0 || stricmp(value, "false") == 0 || stricmp(value, "off") == 0)
		return FALSE;

	return TRUE;
}

void OptionPreferences::setUltrawideHorPlusEnabled(Bool val)
{
	(*this)["UltrawideHorPlus"] = val ? "yes" : "no";
}

// GeneralsX @feature ClaudeCode 22/11/2026 Upper limit in degrees for the Hor+ horizontal field of view.
// The GENERALSX_ULTRAWIDE_MAX_HFOV environment variable overrides the Options.ini key UltrawideMaxHorizontalFOV.
Real OptionPreferences::getUltrawideMaxHorizontalFOV() const
{
	constexpr const Real minFOV = 50.0f;
	constexpr const Real maxFOV = 170.0f;

	Real fov = TheGlobalData->m_ultrawideMaxHorizontalFOV;

	const char *value = getenv("GENERALSX_ULTRAWIDE_MAX_HFOV");
	if (value != nullptr && value[0] != '\0')
	{
		fov = (Real)atof(value);
	}
	else
	{
		OptionPreferences::const_iterator it = find("UltrawideMaxHorizontalFOV");
		if (it != end())
			fov = (Real)atof(it->second.str());
	}

	if (!(fov >= minFOV))
		fov = minFOV;
	else if (fov > maxFOV)
		fov = maxFOV;

	return fov;
}

void OptionPreferences::setUltrawideMaxHorizontalFOV(Real val)
{
	if (!(val >= 50.0f))
		val = 50.0f;
	else if (val > 170.0f)
		val = 170.0f;
	AsciiString s;
	s.format("%.1f", val);
	(*this)["UltrawideMaxHorizontalFOV"] = s;
}

// GeneralsX @feature ClaudeCode 22/11/2026 Centred 16:9 layout for menus and the HUD on displays wider than 16:9.
// The GENERALSX_ULTRAWIDE_UI environment variable overrides the Options.ini key UltrawideUI.
Bool OptionPreferences::getUltrawideUIEnabled() const
{
	const char *value = getenv("GENERALSX_ULTRAWIDE_UI");
	if (value == nullptr || value[0] == '\0')
	{
		OptionPreferences::const_iterator it = find("UltrawideUI");
		if (it == end())
			return TheGlobalData->m_ultrawideUI;

		value = it->second.str();
	}

	if (stricmp(value, "no") == 0 || stricmp(value, "0") == 0 || stricmp(value, "false") == 0 || stricmp(value, "off") == 0)
		return FALSE;

	return TRUE;
}

void OptionPreferences::setUltrawideUIEnabled(Bool val)
{
	(*this)["UltrawideUI"] = val ? "yes" : "no";
}

Bool OptionPreferences::getRetaliationModeEnabled()
{
	OptionPreferences::const_iterator it = find("Retaliation");
	if (it == end())
		return TheGlobalData->m_clientRetaliationModeEnabled;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getDoubleClickAttackMoveEnabled()
{
	OptionPreferences::const_iterator it = find("UseDoubleClickAttackMove");
	if( it == end() )
		return TheGlobalData->m_doubleClickAttackMove;

	if( stricmp( it->second.str(), "yes" ) == 0 )
		return TRUE;

	return FALSE;
}

Int OptionPreferences::getJpegQuality() const
{
	OptionPreferences::const_iterator it = find("JpegQuality");
	if (it == end())
		return DEFAULT_JPEG_QUALITY;

	// TheSuperHackers @info bobtista 14/07/2026 Clamp the quality to 50-95: above 95 the file
	// size increases significantly with no visible benefit, below 50 the image degrades visibly.
	const Int quality = atoi(it->second.str());
	return clamp(50, quality, 95);
}

Real OptionPreferences::getScrollFactor()
{
	OptionPreferences::const_iterator it = find("ScrollFactor");
	if (it == end())
		return TheGlobalData->m_keyboardDefaultScrollFactor;

	Int factor = atoi(it->second.str());

	// TheSuperHackers @tweak xezon 11/07/2025
	// No longer caps the upper limit to 100, because the options setting can go beyond that.
	// No longer caps the lower limit to 0, because that would mean standstill.
	if (factor < 1)
		factor = 1;

	return factor/100.0f;
}

Bool OptionPreferences::getDrawScrollAnchor()
{
	OptionPreferences::const_iterator it = find("DrawScrollAnchor");
	// TheSuperHackers @info this default is based on the same variable within InGameUi.ini
	if (it == end())
		return FALSE;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getMoveScrollAnchor()
{
	OptionPreferences::const_iterator it = find("MoveScrollAnchor");
	// TheSuperHackers @info this default is based on the same variable within InGameUi.ini
	if (it == end())
		return TRUE;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getCursorCaptureEnabledInWindowedGame() const
{
	OptionPreferences::const_iterator it = find("CursorCaptureEnabledInWindowedGame");
	if (it == end())
		return (CursorCaptureMode_Default & CursorCaptureMode_EnabledInWindowedGame) != 0;

	if (stricmp(it->second.str(), "yes") == 0)
		return TRUE;

	return FALSE;
}

Bool OptionPreferences::getCursorCaptureEnabledInWindowedMenu() const
{
	OptionPreferences::const_iterator it = find("CursorCaptureEnabledInWindowedMenu");
	if (it == end())
		return (CursorCaptureMode_Default & CursorCaptureMode_EnabledInWindowedMenu) != 0;

	if (stricmp(it->second.str(), "yes") == 0)
		return TRUE;

	return FALSE;
}

Bool OptionPreferences::getCursorCaptureEnabledInFullscreenGame() const
{
	OptionPreferences::const_iterator it = find("CursorCaptureEnabledInFullscreenGame");
	if (it == end())
		return (CursorCaptureMode_Default & CursorCaptureMode_EnabledInFullscreenGame) != 0;

	if (stricmp(it->second.str(), "yes") == 0)
		return TRUE;

	return FALSE;
}

Bool OptionPreferences::getCursorCaptureEnabledInFullscreenMenu() const
{
	OptionPreferences::const_iterator it = find("CursorCaptureEnabledInFullscreenMenu");
	if (it == end())
		return (CursorCaptureMode_Default & CursorCaptureMode_EnabledInFullscreenMenu) != 0;

	if (stricmp(it->second.str(), "yes") == 0)
		return TRUE;

	return FALSE;
}

CursorCaptureMode OptionPreferences::getCursorCaptureMode() const
{
	CursorCaptureMode mode = 0;
	mode |= getCursorCaptureEnabledInWindowedGame() ? CursorCaptureMode_EnabledInWindowedGame : 0;
	mode |= getCursorCaptureEnabledInWindowedMenu() ? CursorCaptureMode_EnabledInWindowedMenu : 0;
	mode |= getCursorCaptureEnabledInFullscreenGame() ? CursorCaptureMode_EnabledInFullscreenGame : 0;
	mode |= getCursorCaptureEnabledInFullscreenMenu() ? CursorCaptureMode_EnabledInFullscreenMenu : 0;
	return mode;
}

Bool OptionPreferences::getScreenEdgeScrollEnabledInWindowedApp() const
{
	OptionPreferences::const_iterator it = find("ScreenEdgeScrollEnabledInWindowedApp");
	if (it == end())
		return (ScreenEdgeScrollMode_Default & ScreenEdgeScrollMode_EnabledInWindowedApp) != 0;

	if (stricmp(it->second.str(), "yes") == 0)
		return TRUE;

	return FALSE;
}

Bool OptionPreferences::getScreenEdgeScrollEnabledInFullscreenApp() const
{
	OptionPreferences::const_iterator it = find("ScreenEdgeScrollEnabledInFullscreenApp");
	if (it == end())
		return (ScreenEdgeScrollMode_Default & ScreenEdgeScrollMode_EnabledInFullscreenApp) != 0;

	if (stricmp(it->second.str(), "yes") == 0)
		return TRUE;

	return FALSE;
}

ScreenEdgeScrollMode OptionPreferences::getScreenEdgeScrollMode() const
{
	ScreenEdgeScrollMode mode = 0;
	mode |= getScreenEdgeScrollEnabledInWindowedApp() ? ScreenEdgeScrollMode_EnabledInWindowedApp : 0;
	mode |= getScreenEdgeScrollEnabledInFullscreenApp() ? ScreenEdgeScrollMode_EnabledInFullscreenApp : 0;
	return mode;
}

Bool OptionPreferences::usesSystemMapDir()
{
	OptionPreferences::const_iterator it = find("UseSystemMapDir");
	if (it == end())
		return TRUE;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::saveCameraInReplays()
{
	OptionPreferences::const_iterator it = find("SaveCameraInReplays");
	if (it == end())
		return TRUE;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::useCameraInReplays()
{
	OptionPreferences::const_iterator it = find("UseCameraInReplays");
	if (it == end())
		return TRUE;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getPlayerObserverEnabled() const
{
	OptionPreferences::const_iterator it = find("PlayerObserverEnabled");
	if (it == end())
		return TRUE;

	if (stricmp(it->second.str(), "yes") == 0)
		return TRUE;

	return FALSE;
}

Int OptionPreferences::getIdealStaticGameDetail()
{
	OptionPreferences::const_iterator it = find("IdealStaticGameLOD");
	if (it == end())
		return STATIC_GAME_LOD_UNKNOWN;

	return TheGameLODManager->getStaticGameLODIndex(it->second);
}

Int OptionPreferences::getStaticGameDetail()
{
	OptionPreferences::const_iterator it = find("StaticGameLOD");
	if (it == end())
		return TheGameLODManager->getStaticLODLevel();

	return TheGameLODManager->getStaticGameLODIndex(it->second);
}

Int OptionPreferences::getFirewallBehavior()
{
	OptionPreferences::const_iterator it = find("FirewallBehavior");
	if (it == end())
		return TheGlobalData->m_firewallBehavior;

	Int behavior = atoi(it->second.str());
	if (behavior < 0)
	{
		behavior = 0;
	}
	return behavior;
}

Short OptionPreferences::getFirewallPortAllocationDelta()
{
	OptionPreferences::const_iterator it = find("FirewallPortAllocationDelta");
	if (it == end()) {
		return TheGlobalData->m_firewallPortAllocationDelta;
	}

	Short delta = atoi(it->second.str());
	return delta;
}

UnsignedShort OptionPreferences::getFirewallPortOverride()
{
	OptionPreferences::const_iterator it = find("FirewallPortOverride");
	if (it == end()) {
		return TheGlobalData->m_firewallPortOverride;
	}

	Int portOverride = atoi(it->second.str());
	if (portOverride < 0 || portOverride > 65535)
		portOverride = 0;
	return portOverride;
}

Bool OptionPreferences::getFirewallNeedToRefresh()
{
	OptionPreferences::const_iterator it = find("FirewallNeedToRefresh");
	if (it == end()) {
		return FALSE;
	}

	Bool retval = FALSE;
	AsciiString str = it->second;
	if (str.compareNoCase("TRUE") == 0) {
		retval = TRUE;
	}
	return retval;
}

AsciiString OptionPreferences::getPreferred3DProvider()
{
	OptionPreferences::const_iterator it = find("3DAudioProvider");
	if (it == end())
		return TheAudio->getAudioSettings()->m_preferred3DProvider[MAX_HW_PROVIDERS];
	return it->second;
}

AsciiString OptionPreferences::getSpeakerType()
{
	OptionPreferences::const_iterator it = find("SpeakerType");
	if (it == end())
		return TheAudio->translateUnsignedIntToSpeakerType(TheAudio->getAudioSettings()->m_defaultSpeakerType2D);
	return it->second;
}

Real OptionPreferences::getSoundVolume()
{
	OptionPreferences::const_iterator it = find("SFXVolume");
	if (it == end())
	{
		Real relative = TheAudio->getAudioSettings()->m_relative2DVolume;
		if( relative < 0 )
		{
			Real scale = 1.0f + relative;
			return TheAudio->getAudioSettings()->m_defaultSoundVolume * 100.0f * scale;
		}
		return TheAudio->getAudioSettings()->m_defaultSoundVolume * 100.0f;
	}

	Real volume = (Real) atof(it->second.str());
	if (volume < 0.0f)
	{
		volume = 0.0f;
	}
	return volume;
}

Real OptionPreferences::get3DSoundVolume()
{
	OptionPreferences::const_iterator it = find("SFX3DVolume");
	if (it == end())
	{
		Real relative = TheAudio->getAudioSettings()->m_relative2DVolume;
		if( relative > 0 )
		{
			Real scale = 1.0f - relative;
			return TheAudio->getAudioSettings()->m_default3DSoundVolume * 100.0f * scale;
		}
		return TheAudio->getAudioSettings()->m_default3DSoundVolume * 100.0f;
	}

	Real volume = (Real) atof(it->second.str());
	if (volume < 0.0f)
	{
		volume = 0.0f;
	}
	return volume;
}

Real OptionPreferences::getSpeechVolume()
{
	OptionPreferences::const_iterator it = find("VoiceVolume");
	if (it == end())
		return TheAudio->getAudioSettings()->m_defaultSpeechVolume * 100.0f;

	Real volume = (Real) atof(it->second.str());
	if (volume < 0.0f)
	{
		volume = 0.0f;
	}
	return volume;
}

Bool OptionPreferences::getCloudShadowsEnabled()
{
	OptionPreferences::const_iterator it = find("UseCloudMap");
	if (it == end())
		return TheGlobalData->m_useCloudMap;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getLightmapEnabled()
{
	OptionPreferences::const_iterator it = find("UseLightMap");
	if (it == end())
		return TheGlobalData->m_useLightMap;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getSmoothWaterEnabled()
{
	OptionPreferences::const_iterator it = find("ShowSoftWaterEdge");
	if (it == end())
		return TheGlobalData->m_showSoftWaterEdge;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getTreesEnabled()
{
	OptionPreferences::const_iterator it = find("ShowTrees");
	if (it == end())
		return TheGlobalData->m_useTrees;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getExtraAnimationsDisabled()
{
	OptionPreferences::const_iterator it = find("ExtraAnimations");
	if (it == end())
		return TheGlobalData->m_useDrawModuleLOD;

	if (stricmp(it->second.str(), "yes") == 0) {
		return FALSE;	//we are enabling extra animations, so disabled LOD
	}
	return TRUE;
}

Bool OptionPreferences::getUseHeatEffects()
{
	OptionPreferences::const_iterator it = find("HeatEffects");
	if (it == end())
		return TheGlobalData->m_useHeatEffects;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getDynamicLODEnabled()
{
	OptionPreferences::const_iterator it = find("DynamicLOD");
	if (it == end())
		return TheGlobalData->m_enableDynamicLOD;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getFPSLimitEnabled()
{
	OptionPreferences::const_iterator it = find("FPSLimit");
	if (it == end())
	{
		// GeneralsX @bugfix Copilot 11/05/2026 Keep the FPS limiter enabled by default when no explicit preference exists.
		return TRUE;
	}

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::get3DShadowsEnabled()
{
	OptionPreferences::const_iterator it = find("UseShadowVolumes");
	if (it == end())
		return TheGlobalData->m_useShadowVolumes;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::get2DShadowsEnabled()
{
	OptionPreferences::const_iterator it = find("UseShadowDecals");
	if (it == end())
		return TheGlobalData->m_useShadowDecals;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Bool OptionPreferences::getBuildingOcclusionEnabled()
{
	OptionPreferences::const_iterator it = find("BuildingOcclusion");
	if (it == end())
		return TheGlobalData->m_enableBehindBuildingMarkers;

	if (stricmp(it->second.str(), "yes") == 0) {
		return TRUE;
	}
	return FALSE;
}

Int OptionPreferences::getParticleCap()
{
	OptionPreferences::const_iterator it = find("MaxParticleCount");
	if (it == end())
		return TheGlobalData->m_maxParticleCount;

	Int factor = (Int) atoi(it->second.str());
	if (factor < 100)	//clamp to at least 100 particles.
		factor = 100;

	return factor;
}

Int OptionPreferences::getTextureReduction()
{
	OptionPreferences::const_iterator it = find("TextureReduction");
	if (it == end())
		return -1;	//unknown texture reduction

	Int factor = (Int) atoi(it->second.str());
	if (factor > 2)	//clamp it.
		factor=2;
	return factor;
}

Real OptionPreferences::getGammaValue()
{
	OptionPreferences::const_iterator it = find("Gamma");
	if (it == end())
		return 50.0f;

	Real gamma = (Real) atoi(it->second.str());
	return gamma;
}

void OptionPreferences::getResolution(Int *xres, Int *yres)
{
	*xres = TheGlobalData->m_xResolution;
	*yres = TheGlobalData->m_yResolution;

	OptionPreferences::const_iterator it = find("Resolution");
	if (it == end())
		return;

	Int selectedXRes,selectedYRes;
	if (sscanf(it->second.str(),"%d%d", &selectedXRes, &selectedYRes) != 2)
		return;

	*xres=selectedXRes;
	*yres=selectedYRes;
}

Real OptionPreferences::getMusicVolume()
{
	OptionPreferences::const_iterator it = find("MusicVolume");
	if (it == end())
		return TheAudio->getAudioSettings()->m_defaultMusicVolume * 100.0f;

	Real volume = (Real) atof(it->second.str());
	if (volume < 0.0f)
	{
		volume = 0.0f;
	}
	return volume;
}

Real OptionPreferences::getMoneyTransactionVolume() const
{
	OptionPreferences::const_iterator it = find("MoneyTransactionVolume");
	if (it == end())
		return TheAudio->getAudioSettings()->m_defaultMoneyTransactionVolume * 100.0f;

	Real volume = (Real) atof(it->second.str());
	if (volume < 0.0f)
		volume = 0.0f;

	return volume;
}

Bool OptionPreferences::getPlayAudioInBackground() const
{
	OptionPreferences::const_iterator it = find("PlayAudioInBackground");
	if (it == end())
		return TheAudio->getAudioSettings()->m_playAudioInBackground;

	if (stricmp(it->second.str(), "yes") == 0)
	{
		return TRUE;
	}
	return FALSE;
}

Int OptionPreferences::getNetworkLatencyFontSize()
{
	OptionPreferences::const_iterator it = find("NetworkLatencyFontSize");
	if (it == end())
		return 8;

	Int fontSize = atoi(it->second.str());
	if (fontSize < 0)
	{
		fontSize = 0;
	}
	return fontSize;
}

Int OptionPreferences::getRenderFpsFontSize()
{
	OptionPreferences::const_iterator it = find("RenderFpsFontSize");
	if (it == end())
		return 8;

	Int fontSize = atoi(it->second.str());
	if (fontSize < 0)
	{
		fontSize = 0;
	}
	return fontSize;
}

Int OptionPreferences::getSystemTimeFontSize()
{
	OptionPreferences::const_iterator it = find("SystemTimeFontSize");
	if (it == end())
		return 8;

	Int fontSize = atoi(it->second.str());
	if (fontSize < 0)
	{
		fontSize = 0;
	}
	return fontSize;
}

Int OptionPreferences::getGameTimeFontSize()
{
	OptionPreferences::const_iterator it = find("GameTimeFontSize");
	if (it == end())
		return 8;

	Int fontSize = atoi(it->second.str());
	if (fontSize < 0)
	{
		fontSize = 0;
	}
	return fontSize;
}

Int OptionPreferences::getPlayerInfoListFontSize()
{
	OptionPreferences::const_iterator it = find("PlayerInfoListFontSize");
	if (it == end())
		return 8;

	Int fontSize = atoi(it->second.str());
	if (fontSize < 0)
	{
		fontSize = 0;
	}
	return fontSize;
}

Real OptionPreferences::getResolutionFontAdjustment()
{
	OptionPreferences::const_iterator it = find("ResolutionFontAdjustment");
	if (it == end())
		return -1.0f;

	Real fontScale = (Real)atof(it->second.str()) / 100.0f;
	if (fontScale < 0.0f)
	{
		fontScale = -1.0f;
	}
	return fontScale;
}

Bool OptionPreferences::getShowMoneyPerMinute() const
{
	OptionPreferences::const_iterator it = find("ShowMoneyPerMinute");
	if (it == end())
		return TheGlobalData->m_showMoneyPerMinute;

	if (stricmp(it->second.str(), "yes") == 0)
	{
		return TRUE;
	}
	return FALSE;
}

// GeneralsX @bugfix fbraz3 15/10/2026 Guard against non-finite values for cross-platform determinism
Real OptionPreferences::getMaxCameraHeight() const
{
	OptionPreferences::const_iterator it = find("MaxCameraHeight");
	if (it == end())
	{
		return TheGlobalData ? TheGlobalData->m_maxCameraHeight : 300.0f;
	}

	Real val = (Real)atof(it->second.str());
	if (!isFinite(val) || val < 100.0f)
		val = 100.0f;
	else if (val > 1000.0f)
		val = 1000.0f;
	return val;
}

// GeneralsX @feature grege117 20/11/2026 Wheel zoom step count (Options.ini preference, clamped 1-20).
Int OptionPreferences::getWheelZoomStepCount() const
{
	OptionPreferences::const_iterator it = find("WheelZoomStepCount");
	if (it == end())
	{
		return TheGlobalData ? TheGlobalData->m_wheelZoomStepCount : 6;
	}

	Int val = atoi(it->second.str());
	if (val < 1)
		val = 1;
	else if (val > 20)
		val = 20;
	return val;
}

Real OptionPreferences::getMinCameraHeight() const
{
	OptionPreferences::const_iterator it = find("MinCameraHeight");
	if (it == end())
	{
		Real fallback = TheGlobalData ? TheGlobalData->m_minCameraHeight : 50.0f;
		if (!isFinite(fallback) || fallback < 50.0f)
			fallback = 50.0f;
		else if (fallback > 300.0f)
			fallback = 300.0f;
		return fallback;
	}

	Real val = (Real)atof(it->second.str());
	if (!isFinite(val) || val < 50.0f)
		val = 50.0f;
	else if (val > 300.0f)
		val = 300.0f;
	return val;
}

Real OptionPreferences::getCameraPitch() const
{
	OptionPreferences::const_iterator it = find("CameraPitch");
	if (it == end())
	{
		Real fallback = TheGlobalData ? TheGlobalData->m_cameraPitch : 37.5f;
		if (!isFinite(fallback) || fallback < 20.0f)
			fallback = 20.0f;
		else if (fallback > 60.0f)
			fallback = 60.0f;
		return fallback;
	}

	Real val = (Real)atof(it->second.str());
	if (!isFinite(val) || val < 20.0f)
		val = 20.0f;
	else if (val > 60.0f)
		val = 60.0f;
	return val;
}

Real OptionPreferences::getTerrainDrawDistanceScale() const
{
	OptionPreferences::const_iterator it = find("TerrainDrawDistanceScale");
	if (it == end())
	{
		return TheGlobalData ? TheGlobalData->m_terrainDrawDistanceScale : 1.0f;
	}

	Real val = (Real)atof(it->second.str());
	if (!isFinite(val) || val < 1.0f)
		val = 1.0f;
	else if (val > 2.0f)
		val = 2.0f;
	return val;
}

// GeneralsX @feature fbraz3 14/10/2026 Camera height preference setter
void OptionPreferences::setMaxCameraHeight(Real val)
{
	if (!isFinite(val) || val < 100.0f)
		val = 100.0f;
	else if (val > 1000.0f)
		val = 1000.0f;
	AsciiString s;
	s.format("%.1f", val);
	(*this)["MaxCameraHeight"] = s;
}

// GeneralsX @feature fbraz3 14/10/2026 Terrain draw distance scale preference setter
void OptionPreferences::setTerrainDrawDistanceScale(Real val)
{
	if (!isFinite(val) || val < 1.0f)
		val = 1.0f;
	else if (val > 2.0f)
		val = 2.0f;
	AsciiString s;
	s.format("%.2f", val);
	(*this)["TerrainDrawDistanceScale"] = s;
}

Real OptionPreferences::getGameWindowTransitionSpeedMultiplier() const
{
	OptionPreferences::const_iterator it = find("GameWindowTransitionSpeedMultiplier");
	if (it == end())
		return 1.0f;

	Real speed = (Real) atof(it->second.str());
	return clamp(1.0f, speed, 1000.0f);
}

// GeneralsX @feature felipebraz 17/09/2026 Skirmish simulation tick rate configuration (#281)
// GeneralsX @feature Codex 26/11/2026 Interpret saved skirmish speeds on the original scale, with 30 as normal.
Int OptionPreferences::getSkirmishTickRate() const
{
	OptionPreferences::const_iterator it = find("TickRate");
	if (it == end())
	{
		it = find("GameSpeed");
	}
	if (it == end())
	{
		it = find("SkirmishTickRate");
	}
	if (it == end())
	{
		return BaseFps;
	}

	Int rate = atoi(it->second.str());
	if (rate <= 0)
	{
		return BaseFps;
	}

	return clamp(5, rate, 120);
}

// GeneralsX @feature Captain97r 12/12/2026 Use the build default until a supported offline simulation rate is selected.
Int OptionPreferences::getNativeSimulationRate() const
{
	const_iterator it = find("NativeSimulationRate");
	if (it != end())
	{
		if (it->second == "30")
			return 30;
		if (it->second == "60")
			return 60;
	}
	return DefaultSimulationRate;
}

void OptionPreferences::setNativeSimulationRate(Int rate)
{
	(*this)["NativeSimulationRate"] = rate == 60 ? "60" : "30";
}

// GeneralsX @feature fbraz3 08/10/2026 Enhanced graphics & lighting options helpers
static Bool parsePrefBool(OptionPreferences::const_iterator it, OptionPreferences::const_iterator endIt, Bool defaultVal)
{
	if (it == endIt)
		return defaultVal;
	AsciiString str = it->second;
	if (str.compareNoCase("yes") == 0 || str.compareNoCase("true") == 0 || str.compareNoCase("1") == 0)
		return TRUE;
	if (str.compareNoCase("no") == 0 || str.compareNoCase("false") == 0 || str.compareNoCase("0") == 0)
		return FALSE;
	return defaultVal;
}

Bool OptionPreferences::getAdvancedShadows(Bool defaultVal) const
{
	return parsePrefBool(find("AdvancedShadows"), end(), defaultVal);
}

Bool OptionPreferences::getAdvancedLighting(Bool defaultVal) const
{
	return parsePrefBool(find("AdvancedLighting"), end(), defaultVal);
}

Bool OptionPreferences::getUseShadowVolumesForSkins(Bool defaultVal) const
{
	return parsePrefBool(find("UseShadowVolumesForSkins"), end(), defaultVal);
}

Bool OptionPreferences::getExtendedShadowFrustumCulling(Bool defaultVal) const
{
	return parsePrefBool(find("ExtendedShadowFrustumCulling"), end(), defaultVal);
}

Bool OptionPreferences::getNaturalSunElevation(Bool defaultVal) const
{
	return parsePrefBool(find("NaturalSunElevation"), end(), defaultVal);
}

Bool OptionPreferences::getShadowsForProjectiles(Bool defaultVal) const
{
	return parsePrefBool(find("ShadowsForProjectiles"), end(), defaultVal);
}

Bool OptionPreferences::getShadowsForProps(Bool defaultVal) const
{
	return parsePrefBool(find("ShadowsForProps"), end(), defaultVal);
}

Bool OptionPreferences::getBridgeShadows(Bool defaultVal) const
{
	return parsePrefBool(find("BridgeShadows"), end(), defaultVal);
}

Bool OptionPreferences::getWaterReflections(Bool defaultVal) const
{
	return parsePrefBool(find("WaterReflections"), end(), defaultVal);
}

Bool OptionPreferences::getExplosionDynamicLights(Bool defaultVal) const
{
	return parsePrefBool(find("ExplosionDynamicLights"), end(), defaultVal);
}

Bool OptionPreferences::getVehicleHeadlights(Bool defaultVal) const
{
	return parsePrefBool(find("VehicleHeadlights"), end(), defaultVal);
}

Bool OptionPreferences::getEnablePostProcessing(Bool defaultVal) const
{
	return parsePrefBool(find("EnablePostProcessing"), end(), defaultVal);
}

Bool OptionPreferences::getPostProcessBloom(Bool defaultVal) const
{
	return parsePrefBool(find("PostProcessBloom"), end(), defaultVal);
}

Bool OptionPreferences::getPostProcessHDR(Bool defaultVal) const
{
	return parsePrefBool(find("PostProcessHDR"), end(), defaultVal);
}

Bool OptionPreferences::getPostProcessFXAA(Bool defaultVal) const
{
	return parsePrefBool(find("PostProcessFXAA"), end(), defaultVal);
}

// Fire & Manoeuvre: modern post-processing preferences
// Quality levels are stored as Off / Low / Medium / High (0..3); yes/no and numbers are accepted.
static Int parseQualityLevel(const OptionPreferences &prefs, const char *key, Int defaultVal)
{
	OptionPreferences::const_iterator it = prefs.find(key);
	if (it == prefs.end())
		return defaultVal;
	const AsciiString &value = it->second;
	if (value.compareNoCase("off") == 0 || value.compareNoCase("no") == 0)
		return 0;
	if (value.compareNoCase("low") == 0)
		return 1;
	if (value.compareNoCase("medium") == 0 || value.compareNoCase("yes") == 0)
		return 2;
	if (value.compareNoCase("high") == 0)
		return 3;
	const Int level = atoi(value.str());
	return (level < 0) ? 0 : (level > 3 ? 3 : level);
}

Int OptionPreferences::getAmbientOcclusion(Int defaultVal) const
{
	return parseQualityLevel(*this, "AmbientOcclusion", defaultVal);
}

Int OptionPreferences::getSunShadows(Int defaultVal) const
{
	return parseQualityLevel(*this, "SunShadows", defaultVal);
}

Int OptionPreferences::getRayTracing(Int defaultVal) const
{
	return parseQualityLevel(*this, "RayTracing", defaultVal);
}

Bool OptionPreferences::getPerPixelLighting(Bool defaultVal) const
{
	return parsePrefBool(find("PerPixelLighting"), end(), defaultVal);
}

Bool OptionPreferences::getDynamicLights(Bool defaultVal) const
{
	return parsePrefBool(find("DynamicLights"), end(), defaultVal);
}

Int OptionPreferences::getGlobalIllumination(Int defaultVal) const
{
	return parseQualityLevel(*this, "GlobalIllumination", defaultVal);
}

Bool OptionPreferences::getTemporalAA(Bool defaultVal) const
{
	return parsePrefBool(find("TemporalAA"), end(), defaultVal);
}

Bool OptionPreferences::getSoftParticles(Bool defaultVal) const
{
	return parsePrefBool(find("SoftParticles"), end(), defaultVal);
}

Bool OptionPreferences::getHeatDistortion(Bool defaultVal) const
{
	return parsePrefBool(find("HeatDistortion"), end(), defaultVal);
}

Bool OptionPreferences::getLightShafts(Bool defaultVal) const
{
	return parsePrefBool(find("LightShafts"), end(), defaultVal);
}

Bool OptionPreferences::getAtmosphericHaze(Bool defaultVal) const
{
	return parsePrefBool(find("AtmosphericHaze"), end(), defaultVal);
}

Bool OptionPreferences::getPostProcessFilmic(Bool defaultVal) const
{
	return parsePrefBool(find("PostProcessFilmic"), end(), defaultVal);
}

Bool OptionPreferences::getPostProcessSharpen(Bool defaultVal) const
{
	return parsePrefBool(find("PostProcessSharpen"), end(), defaultVal);
}

Bool OptionPreferences::getPostProcessVignette(Bool defaultVal) const
{
	return parsePrefBool(find("PostProcessVignette"), end(), defaultVal);
}

void OptionPreferences::setAmbientOcclusion(Int level)
{
	static const char *const kNames[] = { "Off", "Low", "Medium", "High" };
	(*this)["AmbientOcclusion"] = kNames[(level < 0) ? 0 : (level > 3 ? 3 : level)];
}

void OptionPreferences::setSunShadows(Int level)
{
	static const char *const kNames[] = { "Off", "Low", "Medium", "High" };
	(*this)["SunShadows"] = kNames[(level < 0) ? 0 : (level > 3 ? 3 : level)];
}

void OptionPreferences::setRayTracing(Int level)
{
	static const char *const kNames[] = { "Off", "Low", "Medium", "High" };
	(*this)["RayTracing"] = kNames[(level < 0) ? 0 : (level > 3 ? 3 : level)];
}

void OptionPreferences::setPerPixelLighting(Bool val)
{
	(*this)["PerPixelLighting"] = val ? "yes" : "no";
}

void OptionPreferences::setDynamicLights(Bool val)
{
	(*this)["DynamicLights"] = val ? "yes" : "no";
}

void OptionPreferences::setGlobalIllumination(Int level)
{
	static const char *const kNames[] = { "Off", "Low", "Medium", "High" };
	(*this)["GlobalIllumination"] = kNames[(level < 0) ? 0 : (level > 3 ? 3 : level)];
}

void OptionPreferences::setTemporalAA(Bool val)
{
	(*this)["TemporalAA"] = val ? "yes" : "no";
}

void OptionPreferences::setSoftParticles(Bool val)
{
	(*this)["SoftParticles"] = val ? "yes" : "no";
}

Bool OptionPreferences::getHDROutput(Bool defaultVal) const
{
	return parsePrefBool(find("HDROutput"), end(), defaultVal);
}

void OptionPreferences::setHDROutput(Bool val)
{
	(*this)["HDROutput"] = val ? "yes" : "no";
}

Bool OptionPreferences::getShockwaves(Bool defaultVal) const
{
	return parsePrefBool(find("Shockwaves"), end(), defaultVal);
}

void OptionPreferences::setShockwaves(Bool val)
{
	(*this)["Shockwaves"] = val ? "yes" : "no";
}

Bool OptionPreferences::getLitSmoke(Bool defaultVal) const
{
	return parsePrefBool(find("LitSmoke"), end(), defaultVal);
}

void OptionPreferences::setLitSmoke(Bool val)
{
	(*this)["LitSmoke"] = val ? "yes" : "no";
}

Bool OptionPreferences::getWaterDetail(Bool defaultVal) const
{
	return parsePrefBool(find("WaterDetail"), end(), defaultVal);
}

void OptionPreferences::setWaterDetail(Bool val)
{
	(*this)["WaterDetail"] = val ? "yes" : "no";
}

Bool OptionPreferences::getSurfaceDetail(Bool defaultVal) const
{
	return parsePrefBool(find("SurfaceDetail"), end(), defaultVal);
}

void OptionPreferences::setSurfaceDetail(Bool val)
{
	(*this)["SurfaceDetail"] = val ? "yes" : "no";
}

Bool OptionPreferences::getCloseupDetail(Bool defaultVal) const
{
	return parsePrefBool(find("CloseupDetail"), end(), defaultVal);
}

void OptionPreferences::setCloseupDetail(Bool val)
{
	(*this)["CloseupDetail"] = val ? "yes" : "no";
}

Bool OptionPreferences::getNewGround(Bool defaultVal) const
{
	return parsePrefBool(find("NewGround"), end(), defaultVal);
}

void OptionPreferences::setNewGround(Bool val)
{
	(*this)["NewGround"] = val ? "yes" : "no";
}

Bool OptionPreferences::getGasClouds(Bool defaultVal) const
{
	return parsePrefBool(find("GasClouds"), end(), defaultVal);
}

void OptionPreferences::setGasClouds(Bool val)
{
	(*this)["GasClouds"] = val ? "yes" : "no";
}

Bool OptionPreferences::getEnergyBeams(Bool defaultVal) const
{
	return parsePrefBool(find("EnergyBeams"), end(), defaultVal);
}

void OptionPreferences::setEnergyBeams(Bool val)
{
	(*this)["EnergyBeams"] = val ? "yes" : "no";
}

Bool OptionPreferences::getSuperweapons(Bool defaultVal) const
{
	return parsePrefBool(find("Superweapons"), end(), defaultVal);
}

void OptionPreferences::setSuperweapons(Bool val)
{
	(*this)["Superweapons"] = val ? "yes" : "no";
}

Bool OptionPreferences::getNaturalLight(Bool defaultVal) const
{
	return parsePrefBool(find("NaturalLight"), end(), defaultVal);
}

void OptionPreferences::setNaturalLight(Bool val)
{
	(*this)["NaturalLight"] = val ? "yes" : "no";
}

Bool OptionPreferences::getSurfaceReflections(Bool defaultVal) const
{
	return parsePrefBool(find("SurfaceReflections"), end(), defaultVal);
}

void OptionPreferences::setSurfaceReflections(Bool val)
{
	(*this)["SurfaceReflections"] = val ? "yes" : "no";
}

Bool OptionPreferences::getFullerTrees(Bool defaultVal) const
{
	return parsePrefBool(find("FullerTrees"), end(), defaultVal);
}

void OptionPreferences::setFullerTrees(Bool val)
{
	(*this)["FullerTrees"] = val ? "yes" : "no";
}

Bool OptionPreferences::getNewModels(Bool defaultVal) const
{
	return parsePrefBool(find("NewModels"), end(), defaultVal);
}

void OptionPreferences::setNewModels(Bool val)
{
	(*this)["NewModels"] = val ? "yes" : "no";
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 New Animations: new movement for people, vehicles and structures.
Bool OptionPreferences::getNewAnimations(Bool defaultVal) const
{
	return parsePrefBool(find("NewAnimations"), end(), defaultVal);
}

void OptionPreferences::setNewAnimations(Bool val)
{
	(*this)["NewAnimations"] = val ? "yes" : "no";
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 Wider View: the camera sees more of the map at once.
Bool OptionPreferences::getWideView(Bool defaultVal) const
{
	return parsePrefBool(find("WideView"), end(), defaultVal);
}

void OptionPreferences::setWideView(Bool val)
{
	(*this)["WideView"] = val ? "yes" : "no";
}

Bool OptionPreferences::getAiUpscaling(Bool defaultVal) const
{
	return parsePrefBool(find("AiUpscaling"), end(), defaultVal);
}

void OptionPreferences::setAiUpscaling(Bool val)
{
	(*this)["AiUpscaling"] = val ? "yes" : "no";
}

Bool OptionPreferences::getCloudShadows(Bool defaultVal) const
{
	return parsePrefBool(find("CloudShadows"), end(), defaultVal);
}

void OptionPreferences::setCloudShadows(Bool val)
{
	(*this)["CloudShadows"] = val ? "yes" : "no";
}

Bool OptionPreferences::getWetGround(Bool defaultVal) const
{
	return parsePrefBool(find("WetGround"), end(), defaultVal);
}

void OptionPreferences::setWetGround(Bool val)
{
	(*this)["WetGround"] = val ? "yes" : "no";
}

Bool OptionPreferences::getDayNightCycle(Bool defaultVal) const
{
	return parsePrefBool(find("DayNightCycle"), end(), defaultVal);
}

void OptionPreferences::setDayNightCycle(Bool val)
{
	(*this)["DayNightCycle"] = val ? "yes" : "no";
}

Bool OptionPreferences::getDynamicWeather(Bool defaultVal) const
{
	return parsePrefBool(find("DynamicWeather"), end(), defaultVal);
}

void OptionPreferences::setDynamicWeather(Bool val)
{
	(*this)["DynamicWeather"] = val ? "yes" : "no";
}

Bool OptionPreferences::getRain(Bool defaultVal) const
{
	return parsePrefBool(find("RainAndLightning"), end(), defaultVal);
}

void OptionPreferences::setRain(Bool val)
{
	(*this)["RainAndLightning"] = val ? "yes" : "no";
}

Bool OptionPreferences::getWindSway(Bool defaultVal) const
{
	return parsePrefBool(find("WindSway"), end(), defaultVal);
}

void OptionPreferences::setWindSway(Bool val)
{
	(*this)["WindSway"] = val ? "yes" : "no";
}

Bool OptionPreferences::getSparks(Bool defaultVal) const
{
	return parsePrefBool(find("SparksAndEmbers"), end(), defaultVal);
}

void OptionPreferences::setSparks(Bool val)
{
	(*this)["SparksAndEmbers"] = val ? "yes" : "no";
}

Bool OptionPreferences::getFireballs(Bool defaultVal) const
{
	return parsePrefBool(find("Fireballs"), end(), defaultVal);
}

void OptionPreferences::setFireballs(Bool val)
{
	(*this)["Fireballs"] = val ? "yes" : "no";
}

Bool OptionPreferences::getBattleDamage(Bool defaultVal) const
{
	return parsePrefBool(find("BattleDamage"), end(), defaultVal);
}

void OptionPreferences::setBattleDamage(Bool val)
{
	(*this)["BattleDamage"] = val ? "yes" : "no";
}

Bool OptionPreferences::getDepthOfField(Bool defaultVal) const
{
	return parsePrefBool(find("DepthOfField"), end(), defaultVal);
}

void OptionPreferences::setDepthOfField(Bool val)
{
	(*this)["DepthOfField"] = val ? "yes" : "no";
}

Bool OptionPreferences::getMotionBlur(Bool defaultVal) const
{
	return parsePrefBool(find("MotionBlur"), end(), defaultVal);
}

void OptionPreferences::setMotionBlur(Bool val)
{
	(*this)["MotionBlur"] = val ? "yes" : "no";
}

Bool OptionPreferences::getVolumetricSmoke(Bool defaultVal) const
{
	return parsePrefBool(find("VolumetricSmoke"), end(), defaultVal);
}

void OptionPreferences::setVolumetricSmoke(Bool val)
{
	(*this)["VolumetricSmoke"] = val ? "yes" : "no";
}

Bool OptionPreferences::getFireGlow(Bool defaultVal) const
{
	return parsePrefBool(find("FireGlow"), end(), defaultVal);
}

void OptionPreferences::setFireGlow(Bool val)
{
	(*this)["FireGlow"] = val ? "yes" : "no";
}

Bool OptionPreferences::getFireLights(Bool defaultVal) const
{
	return parsePrefBool(find("FireLights"), end(), defaultVal);
}

void OptionPreferences::setFireLights(Bool val)
{
	(*this)["FireLights"] = val ? "yes" : "no";
}

Bool OptionPreferences::getDustDebris(Bool defaultVal) const
{
	return parsePrefBool(find("DustDebris"), end(), defaultVal);
}

void OptionPreferences::setDustDebris(Bool val)
{
	(*this)["DustDebris"] = val ? "yes" : "no";
}

Bool OptionPreferences::getMaterials(Bool defaultVal) const
{
	return parsePrefBool(find("Materials"), end(), defaultVal);
}

void OptionPreferences::setMaterials(Bool val)
{
	(*this)["Materials"] = val ? "yes" : "no";
}

Bool OptionPreferences::getWorldReactions(Bool defaultVal) const
{
	return parsePrefBool(find("WorldReactions"), end(), defaultVal);
}

void OptionPreferences::setWorldReactions(Bool val)
{
	(*this)["WorldReactions"] = val ? "yes" : "no";
}

Bool OptionPreferences::getGroundDetail(Bool defaultVal) const
{
	return parsePrefBool(find("GroundDetail"), end(), defaultVal);
}

void OptionPreferences::setGroundDetail(Bool val)
{
	(*this)["GroundDetail"] = val ? "yes" : "no";
}

Bool OptionPreferences::getCombatLighting(Bool defaultVal) const
{
	return parsePrefBool(find("CombatLighting"), end(), defaultVal);
}

void OptionPreferences::setCombatLighting(Bool val)
{
	(*this)["CombatLighting"] = val ? "yes" : "no";
}

Bool OptionPreferences::getNightLights(Bool defaultVal) const
{
	return parsePrefBool(find("NightLights"), end(), defaultVal);
}

void OptionPreferences::setNightLights(Bool val)
{
	(*this)["NightLights"] = val ? "yes" : "no";
}

Bool OptionPreferences::getDynamicSky(Bool defaultVal) const
{
	return parsePrefBool(find("DynamicSky"), end(), defaultVal);
}

void OptionPreferences::setDynamicSky(Bool val)
{
	(*this)["DynamicSky"] = val ? "yes" : "no";
}

Bool OptionPreferences::getLivingFoliage(Bool defaultVal) const
{
	return parsePrefBool(find("LivingFoliage"), end(), defaultVal);
}

void OptionPreferences::setLivingFoliage(Bool val)
{
	(*this)["LivingFoliage"] = val ? "yes" : "no";
}

Bool OptionPreferences::getDestruction(Bool defaultVal) const
{
	return parsePrefBool(find("Destruction"), end(), defaultVal);
}

void OptionPreferences::setDestruction(Bool val)
{
	(*this)["Destruction"] = val ? "yes" : "no";
}

Bool OptionPreferences::getTextureUpgrades(Bool defaultVal) const
{
	return parsePrefBool(find("TextureUpgrades"), end(), defaultVal);
}

void OptionPreferences::setTextureUpgrades(Bool val)
{
	(*this)["TextureUpgrades"] = val ? "yes" : "no";
}

Bool OptionPreferences::getDynamicGrading(Bool defaultVal) const
{
	return parsePrefBool(find("DynamicGrading"), end(), defaultVal);
}

void OptionPreferences::setDynamicGrading(Bool val)
{
	(*this)["DynamicGrading"] = val ? "yes" : "no";
}

Bool OptionPreferences::getAutoExposure(Bool defaultVal) const
{
	return parsePrefBool(find("AutoExposure"), end(), defaultVal);
}

void OptionPreferences::setAutoExposure(Bool val)
{
	(*this)["AutoExposure"] = val ? "yes" : "no";
}

Int OptionPreferences::getUpscaling(Int defaultVal) const
{
	return parseQualityLevel(*this, "Upscaling", defaultVal);
}

void OptionPreferences::setUpscaling(Int level)
{
	static const char *const kNames[] = { "Off", "Low", "Medium", "High" };
	(*this)["Upscaling"] = kNames[(level < 0) ? 0 : (level > 3 ? 3 : level)];
}

void OptionPreferences::setHeatDistortion(Bool val)
{
	(*this)["HeatDistortion"] = val ? "yes" : "no";
}

void OptionPreferences::setLightShafts(Bool val)
{
	(*this)["LightShafts"] = val ? "yes" : "no";
}

void OptionPreferences::setAtmosphericHaze(Bool val)
{
	(*this)["AtmosphericHaze"] = val ? "yes" : "no";
}

Bool OptionPreferences::getColourGrading(Bool defaultVal) const
{
	return parsePrefBool(find("ColourGrading"), end(), defaultVal);
}

void OptionPreferences::setColourGrading(Bool val)
{
	(*this)["ColourGrading"] = val ? "yes" : "no";
}

Int OptionPreferences::getGraphicsStrength(Int id, Int defaultVal) const
{
	const char *key = GraphicsStrength::optionKey(id);
	if (!*key)
		return defaultVal;
	OptionPreferences::const_iterator it = find(key);
	if (it == end())
		return GraphicsStrength::clampPercent(id, defaultVal);
	return GraphicsStrength::clampPercent(id, atoi(it->second.str()));
}

void OptionPreferences::setGraphicsStrength(Int id, Int percent)
{
	const char *key = GraphicsStrength::optionKey(id);
	if (!*key)
		return;
	AsciiString value;
	value.format("%d", GraphicsStrength::clampPercent(id, percent));
	(*this)[key] = value;
}

void OptionPreferences::setWaterReflections(Bool val)
{
	(*this)["WaterReflections"] = val ? "yes" : "no";
}

void OptionPreferences::setPostProcessFilmic(Bool val)
{
	(*this)["PostProcessFilmic"] = val ? "yes" : "no";
}

void OptionPreferences::setPostProcessSharpen(Bool val)
{
	(*this)["PostProcessSharpen"] = val ? "yes" : "no";
}

void OptionPreferences::setPostProcessVignette(Bool val)
{
	(*this)["PostProcessVignette"] = val ? "yes" : "no";
}

// GeneralsX @feature Mr. Meeseeks 16/10/2026 Option to toggle air unit ground indicator
Bool OptionPreferences::getAirUnitGroundIndicator(Bool defaultVal) const
{
	return parsePrefBool(find("AirUnitGroundIndicator"), end(), defaultVal);
}

void OptionPreferences::setAdvancedShadows(Bool val)
{
	(*this)["AdvancedShadows"] = val ? "yes" : "no";
}

void OptionPreferences::setAdvancedLighting(Bool val)
{
	(*this)["AdvancedLighting"] = val ? "yes" : "no";
}

void OptionPreferences::setUseShadowVolumesForSkins(Bool val)
{
	(*this)["UseShadowVolumesForSkins"] = val ? "yes" : "no";
}

void OptionPreferences::setExtendedShadowFrustumCulling(Bool val)
{
	(*this)["ExtendedShadowFrustumCulling"] = val ? "yes" : "no";
}

void OptionPreferences::setNaturalSunElevation(Bool val)
{
	(*this)["NaturalSunElevation"] = val ? "yes" : "no";
}

void OptionPreferences::setShadowsForProjectiles(Bool val)
{
	(*this)["ShadowsForProjectiles"] = val ? "yes" : "no";
}

void OptionPreferences::setShadowsForProps(Bool val)
{
	(*this)["ShadowsForProps"] = val ? "yes" : "no";
}

void OptionPreferences::setBridgeShadows(Bool val)
{
	(*this)["BridgeShadows"] = val ? "yes" : "no";
}

void OptionPreferences::setExplosionDynamicLights(Bool val)
{
	(*this)["ExplosionDynamicLights"] = val ? "yes" : "no";
}

void OptionPreferences::setVehicleHeadlights(Bool val)
{
	(*this)["VehicleHeadlights"] = val ? "yes" : "no";
}

void OptionPreferences::setEnablePostProcessing(Bool val)
{
	(*this)["EnablePostProcessing"] = val ? "yes" : "no";
}

void OptionPreferences::setPostProcessBloom(Bool val)
{
	(*this)["PostProcessBloom"] = val ? "yes" : "no";
}

void OptionPreferences::setPostProcessHDR(Bool val)
{
	(*this)["PostProcessHDR"] = val ? "yes" : "no";
}

void OptionPreferences::setPostProcessFXAA(Bool val)
{
	(*this)["PostProcessFXAA"] = val ? "yes" : "no";
}

void OptionPreferences::setAirUnitGroundIndicator(Bool val)
{
	(*this)["AirUnitGroundIndicator"] = val ? "yes" : "no";
}

// GeneralsX @feature Mr. Meeseeks 12/06/2026 Audio driver selection preference
AsciiString OptionPreferences::getAudioDriver() const
{
	OptionPreferences::const_iterator it = find("AudioDriver");
	if (it == end() || it->second.isEmpty())
		return AsciiString("auto");

	return it->second;
}

void OptionPreferences::setAudioDriver(const AsciiString &driver)
{
	(*this)["AudioDriver"] = driver.isEmpty() ? AsciiString("auto") : driver;
}

// GeneralsX @feature Mr. Meeseeks 08/12/2026 Graphics driver selection preference
AsciiString OptionPreferences::getGraphicsDriver() const
{
	OptionPreferences::const_iterator it = find("GraphicsDriver");
	if (it == end() || it->second.isEmpty())
		return AsciiString("auto");

	return it->second;
}

void OptionPreferences::setGraphicsDriver(const AsciiString &driver)
{
	(*this)["GraphicsDriver"] = driver.isEmpty() ? AsciiString("auto") : driver;
}


