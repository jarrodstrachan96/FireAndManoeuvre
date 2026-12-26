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

// FILE: W3DMenuPictures.cpp /////////////////////////////////////////////////////
// Fire & Manoeuvre: the menus' pictures of units and buildings; see W3DMenuPictures.h.
// GeneralsX @feature Jarrod Strachan 23/12/2026 Photographic menu pictures of our own designs.
/////////////////////////////////////////////////////////////////////////////////

#include <windows.h>
#include "Common/ModuleFactory.h"
#include "Common/ThingFactory.h"
#include "Common/ThingTemplate.h"
#include "GameClient/ControlBar.h"
#include "GameClient/Image.h"
#include "W3DDevice/GameClient/Module/W3DModelDraw.h"
#include "W3DDevice/GameClient/W3DMenuPictures.h"
#include "W3DDevice/GameClient/W3DNewModels.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/texture.h"
#include "WW3D2/ww3d.h"

#include "GraphicsDriver/FamModel.h"
#include "GraphicsDriver/FamLogs.h"
#include "GraphicsDriver/PostFX.h"

#include <SDL3/SDL_filesystem.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_JPEG
#define STBI_WINDOWS_UTF8 // (as SDL gives the folder)
#include <stb_image.h>

namespace
{
namespace FamModel = GeneralsX::Graphics::FamModel;

const Real SHAPE = 1.25f; // width to height of what a picture shows; the file itself is square
const Int SIZE = 512;

std::unordered_map<const Image *, Int> s_designOf;
std::map<Int, TextureClass *> s_textures; // by design; null: there is none

std::string folder()
{
	const char *base = SDL_GetBasePath();
	const std::string beside = base ? base : "";
	for (const char *way : { "../menu-pictures/", "menu-pictures/" })
		if (SDL_GetPathInfo((beside + way).c_str(), nullptr))
			return beside + way;
	return "";
}

// How a thing looks when nothing has happened to it, if we have a design for that.
const ModelConditionInfo *plainState(const ThingTemplate *thing)
{
	const ModuleInfo &draw = thing->getDrawModuleInfo();
	for (Int m = 0; m < draw.getCount(); ++m)
	{
		const ModuleData *data = draw.getNthData(m);
		const W3DModelDrawModuleData *model = data ? data->getAsW3DModelDrawModuleData() : nullptr;
		if (model == nullptr)
			continue;
		for (const ModelConditionInfo &state : model->m_conditionStates)
		{
			Bool plain = FALSE;
			for (const ModelConditionFlags &flags : state.m_conditionsYesVec)
				plain = plain || !flags.any();
			FamModel::Look look;
			if (plain && !state.m_modelName.isEmpty() && FamModel::find(state.m_modelName.str(), look) >= 0)
				return &state;
		}
	}
	return nullptr;
}

// menu-pictures.log: which design each of the game's pictures stands for (this machine only).
void writeDown(const std::unordered_map<const Image *, std::set<Int>> &built, const std::unordered_map<const Image *, std::set<Int>> &shown)
{
	const std::string &logs = GeneralsX::Graphics::logFolder();
	FILE *file = logs.empty() ? nullptr : fopen((logs + "/menu-pictures.log").c_str(), "w");
	if (file == nullptr)
		return;
	const auto list = [file](const char *what, const std::set<Int> &all) {
		fprintf(file, "  %s:", what);
		for (const Int design : all)
			fprintf(file, " %s", FamModel::name(design));
	};
	const std::string from = folder();
	for (const auto &[image, all] : shown)
	{
		const auto own = s_designOf.find(image);
		const char *design = own != s_designOf.end() ? FamModel::name(own->second) : nullptr;
		const Bool ours = design != nullptr && SDL_GetPathInfo((from + design + ".jpg").c_str(), nullptr);
		fprintf(file, "%s  %s  %s", image->getName().str(), design ? design : "-", design == nullptr ? "stands for too many things" : ours ? "ours" : "no picture yet");
		const auto buttons = built.find(image);
		if (buttons != built.end())
			list("built", buttons->second);
		list("all", all);
		fprintf(file, "\n");
	}
	fclose(file);
}

// Which picture of the game's shows which design.
void findImages()
{
	s_designOf.clear();
	if (TheThingFactory == nullptr)
		return;
	std::unordered_map<const Image *, std::set<Int>> designs, built;
	const auto add = [&](const Image *image, const ThingTemplate *thing) {
		const ModelConditionInfo *state = image && thing ? plainState(thing) : nullptr;
		if (state == nullptr)
			return;
		FamModel::Look look;
		const Int design = FamModel::find(state->m_modelName.str(), look);
		designs[image].insert(design);
		s_designOf.emplace(image, design);
	};
	// The build buttons first: what one builds is what it should show.
	if (TheControlBar != nullptr)
		for (const CommandButton *button = TheControlBar->getCommandButtons(); button != nullptr; button = button->getNext())
			if (button->getCommandType() == GUI_COMMAND_UNIT_BUILD || button->getCommandType() == GUI_COMMAND_DOZER_CONSTRUCT)
				add(button->getButtonImage(), button->getThingTemplate());
	built = designs;
	for (const ThingTemplate *t = TheThingFactory->firstTemplate(); t != nullptr; t = t->friend_getNextTemplate())
	{
		add(t->getButtonImage(), t);
		add(t->getSelectedPortraitImage(), t);
	}
	// GeneralsX @bugfix Jarrod Strachan 25/12/2026 Two sides' dozers share a picture: it shows the one of the side it is named for.
	for (auto &[image, design] : s_designOf)
	{
		const char *name = image->getName().str();
		const auto buttons = built.find(image);
		const char side = name[0] == 'S' ? Char(tolower(name[1])) : '\0';
		if (side != 'a' && side != 'n' && side != 'u')
			continue;
		for (const Int other : buttons != built.end() ? buttons->second : designs[image])
			if (FamModel::name(design)[0] != side && FamModel::name(other)[0] == side)
				design = other;
	}
	// One that stands for all sorts of things shows none of them. On a build button only what is
	// built there counts: other forms of a unit, with its upgrades say, may share its picture.
	for (const auto &[image, all] : designs)
	{
		const auto buttons = built.find(image);
		if ((buttons != built.end() ? buttons->second : all).size() > 3)
			s_designOf.erase(image);
	}
	writeDown(built, designs);
}

TextureClass *load(Int design)
{
	static const std::string s_folder = folder();
	if (s_folder.empty())
		return nullptr;
	Int width = 0, height = 0, channels = 0;
	stbi_uc *rgba = stbi_load((s_folder + FamModel::name(design) + ".jpg").c_str(), &width, &height, &channels, 4);
	if (rgba == nullptr)
		return nullptr;
	FamModel::Picture packed;
	if (width == SIZE && height == SIZE)
	{
		std::vector<uint8_t> bgra(rgba, rgba + size_t(SIZE) * SIZE * 4);
		for (size_t i = 0; i < bgra.size(); i += 4)
			std::swap(bgra[i], bgra[i + 2]);
		FamModel::packPortrait(std::move(bgra), SIZE, packed);
	}
	stbi_image_free(rgba);
	IDirect3DTexture8 *d3d = packed.color.empty() ? nullptr : DX8Wrapper::_Create_DX8_Texture(64, 64, WW3D_FORMAT_A8R8G8B8, MIP_LEVELS_ALL);
	if (d3d == nullptr)
		return nullptr;
	TextureClass *texture = nullptr;
	if (GeneralsX::Graphics::setTextureSurface(d3d, packed.size, packed.color, 0, {}))
	{
		texture = NEW_REF(TextureClass, (d3d));
		texture->Set_Texture_Name(StringClass((std::string("fam_menu_") + FamModel::name(design) + ".tga").c_str(), true));
		texture->Get_Filter().Set_U_Addr_Mode(TextureFilterClass::TEXTURE_ADDRESS_CLAMP);
		texture->Get_Filter().Set_V_Addr_Mode(TextureFilterClass::TEXTURE_ADDRESS_CLAMP);
	}
	d3d->Release();
	return texture;
}
}

namespace FamMenu
{

TextureClass *pictureOf(const Image *image, Region2D &uv)
{
	if (!FamModels::enabled())
		return nullptr;
	// GeneralsX @bugfix Jarrod Strachan 25/12/2026 The main menu came before any match had looked them up, and showed the game's own.
	// (while the game starts they have no pictures yet: asked again the next frame)
	static UnsignedInt s_looked = ~0u;
	if (s_designOf.empty() && s_looked != WW3D::Get_Frame_Count() && TheControlBar != nullptr && TheThingFactory != nullptr)
	{
		s_looked = WW3D::Get_Frame_Count();
		findImages();
	}
	const auto at = s_designOf.find(image);
	if (at == s_designOf.end())
		return nullptr;
	auto have = s_textures.find(at->second);
	if (have == s_textures.end())
		have = s_textures.emplace(at->second, load(at->second)).first; // (only in menus: a match has them all)
	// The middle of it, in the shape of the one it stands in for.
	Real w = Real(image->getImageWidth()), h = Real(image->getImageHeight());
	if (BitIsSet(image->getStatus(), IMAGE_STATUS_ROTATED_90_CLOCKWISE))
		std::swap(w, h);
	const Real shape = w > 0.0f && h > 0.0f ? w / h / SHAPE : 1.0f;
	const Real across = std::min(shape, 1.0f), down = std::min(1.0f / shape, 1.0f);
	uv.lo.x = 0.5f - across * 0.5f;
	uv.hi.x = 0.5f + across * 0.5f;
	uv.lo.y = 0.5f - down * 0.5f;
	uv.hi.y = 0.5f + down * 0.5f;
	return have->second;
}

void prepareMatch()
{
	findImages();
	// GeneralsX @tweak Jarrod Strachan 24/12/2026 All of them now, some 5 ms each and only once, or the game's own would be seen first.
	for (const auto &[image, design] : s_designOf)
		if (s_textures.count(design) == 0)
			s_textures.emplace(design, load(design));
}

}
