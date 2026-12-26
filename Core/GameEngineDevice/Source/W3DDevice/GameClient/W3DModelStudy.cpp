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

// FILE: W3DModelStudy.cpp ///////////////////////////////////////////////////////
// Fire & Manoeuvre: see W3DModelStudy.h.
/////////////////////////////////////////////////////////////////////////////////

#include <windows.h>
#include "Common/ModuleFactory.h"
#include "Common/NameKeyGenerator.h"
#include "Common/ThingFactory.h"
#include "Common/ThingTemplate.h"
#include "GameLogic/GameLogic.h"
#include "W3DDevice/GameClient/Module/W3DModelDraw.h"
#include "W3DDevice/GameClient/Module/W3DPropDraw.h"
#include "W3DDevice/GameClient/W3DAssetManager.h"
#include "W3DDevice/GameClient/W3DDisplay.h"
#include "W3DDevice/GameClient/W3DModelStudy.h"
#include "W3DDevice/GameClient/W3DNewModels.h"
#include "WW3D2/camera.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/hanim.h"
#include "WW3D2/htree.h"
#include "WW3D2/light.h"
#include "WW3D2/mesh.h"
#include "WW3D2/meshmdl.h"
#include "WW3D2/scene.h"
#include "WW3D2/texture.h"
#include "WW3D2/textureloader.h"
#include "WW3D2/ww3d.h"

#include "GraphicsDriver/FamLogs.h"
#include "GraphicsDriver/PostFX.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace FamStudy
{
namespace
{
struct Item
{
	std::string model, anim;
	Real scale = 1.0f;
	std::vector<std::pair<std::string, Bool>> hide; // parts this state hides or shows
};
std::vector<Item> s_items;
size_t s_next = 0, s_failed = 0;
Bool s_running = FALSE;
Bool s_adding = FALSE; // all were studied before: only what has no picture yet
char s_status[96] = "";
const char *const WANTED = "wanted.txt"; // models met in matches that no design of ours stands in for
std::string s_dir;
FILE *s_list = nullptr;
SimpleSceneClass *s_scene = nullptr;
LightClass *s_sun = nullptr;
CameraClass *s_camera = nullptr;

const Int TEAM = 0xff1a40d9; // the same blue on all of them

void line(const char *format, ...)
{
	if (s_list == nullptr)
		return;
	va_list args;
	va_start(args, format);
	vfprintf(s_list, format, args);
	va_end(args);
}

std::string keyName(NameKeyType key)
{
	return key == NAMEKEY_INVALID ? std::string() : std::string(KEYNAME(key).str());
}

std::string smallName(const AsciiString &model)
{
	std::string name = model.str();
	for (char &c : name)
		c = char(tolower((unsigned char)c));
	return name;
}

std::string folder()
{
	const std::string &logs = GeneralsX::Graphics::logFolder();
	return logs.empty() ? std::string() : logs + "/model-study";
}

Bool hasPicture(const std::string &model)
{
	std::error_code ec;
	return std::filesystem::exists(folder() + "/" + model + ".png", ec);
}

void add(const std::string &model, std::set<std::string> &seen)
{
	if (!seen.insert(model).second || (s_adding && hasPicture(model)))
		return;
	Item item;
	item.model = model;
	s_items.push_back(item);
}

// The model of a thing that is nothing but a prop: a rock, a barrel.
std::string propModel(const ModuleInfo &draw, Int module)
{
	const ModuleData *data = draw.getNthData(module);
	if (data == nullptr || draw.getNthName(module).compareNoCase("W3DPropDraw") != 0)
		return std::string();
	const AsciiString &model = static_cast<const W3DPropDrawModuleData *>(data)->m_modelName;
	return model.isNone() ? std::string() : smallName(model);
}

// Whether any state of what a thing is drawn with has a model that is...
template <class F> Bool anyModel(const ThingTemplate *t, const F &is)
{
	const ModuleInfo &draw = t->getDrawModuleInfo();
	for (Int m = 0; m < draw.getCount(); ++m)
	{
		const ModuleData *data = draw.getNthData(m);
		const W3DModelDrawModuleData *model = data ? data->getAsW3DModelDrawModuleData() : nullptr;
		if (model == nullptr)
		{
			const std::string prop = propModel(draw, m);
			if (!prop.empty() && is(prop))
				return TRUE;
			continue;
		}
		for (const ModelConditionInfo &s : model->m_conditionStates)
			if (!s.m_modelName.isEmpty() && !s.m_modelName.isNone() && is(smallName(s.m_modelName)))
				return TRUE;
	}
	return FALSE;
}

// One state of a thing: which model shows it, how it moves, and which of its joints do what.
void listState(const char *what, const ModelConditionInfo &s, Real scale, std::set<std::string> &seen)
{
	std::string when;
	if (!s.m_conditionsYesVec.empty())
		for (Int i = 0; i < Int(ModelConditionFlags::NumBits); ++i)
			if (s.m_conditionsYesVec.front().test(i))
				when += std::string(when.empty() ? "" : " ") + ModelConditionFlags::getNameFromSingleBit(i);
	line("    %s [%s] %s", what, when.c_str(), s.m_modelName.isEmpty() ? "(none)" : s.m_modelName.str());
	for (const W3DAnimationInfo &a : s.m_animations)
		line(" anim:%s", a.getName().str());
	for (Int t = 0; t < MAX_TURRETS; ++t)
	{
		const std::string turn = keyName(s.m_turrets[t].m_turretAngleNameKey), pitch = keyName(s.m_turrets[t].m_turretPitchNameKey);
		if (!turn.empty() || !pitch.empty())
			line(" turret%d:%s/%s", t, turn.c_str(), pitch.c_str());
	}
	for (Int w = 0; w < WEAPONSLOT_COUNT; ++w)
	{
		if (s.m_weaponRecoilBoneName[w].isNotEmpty()) line(" recoil%d:%s", w, s.m_weaponRecoilBoneName[w].str());
		if (s.m_weaponFireFXBoneName[w].isNotEmpty()) line(" fire%d:%s", w, s.m_weaponFireFXBoneName[w].str());
		if (s.m_weaponMuzzleFlashName[w].isNotEmpty()) line(" flash%d:%s", w, s.m_weaponMuzzleFlashName[w].str());
		if (s.m_weaponProjectileLaunchBoneName[w].isNotEmpty()) line(" launch%d:%s", w, s.m_weaponProjectileLaunchBoneName[w].str());
		if (s.m_weaponProjectileHideShowName[w].isNotEmpty()) line(" shots%d:%s", w, s.m_weaponProjectileHideShowName[w].str());
	}
	for (const auto &h : s.m_hideShowVec)
		line(" %s:%s", h.hide ? "hide" : "show", h.subObjName.str());
	for (const ParticleSysBoneInfo &p : s.m_particleSysBones)
		line(" smoke:%s", p.boneName.str());
	line("\n");

	if (s.m_modelName.isEmpty() || s.m_modelName.isNone())
		return;
	const std::string name = smallName(s.m_modelName);
	if (!seen.insert(name).second || (s_adding && hasPicture(name)))
		return;
	Item item;
	item.model = name;
	item.scale = scale;
	if (!s.m_animations.empty())
		item.anim = s.m_animations.front().getName().str();
	for (const auto &h : s.m_hideShowVec)
		item.hide.push_back({ h.subObjName.str(), h.hide });
	s_items.push_back(item);
}

void listThings()
{
	std::set<std::string> seen;
	Int things = 0;
	for (const ThingTemplate *t = TheThingFactory->firstTemplate(); t != nullptr; t = t->friend_getNextTemplate())
	{
		const char *side = t->getDefaultOwningSide().str();
		// GeneralsX @tweak Jarrod Strachan 23/12/2026 Towns, props and the craft of the main menu too: all but what grows.
		if (t->isKindOf(KINDOF_SHRUBBERY))
			continue;
		if (s_adding && !anyModel(t, [](const std::string &name) { return !hasPicture(name); }))
			continue;
		static const std::pair<KindOfType, const char *> kinds[] = { { KINDOF_INFANTRY, "infantry" }, { KINDOF_VEHICLE, "vehicle" }, { KINDOF_AIRCRAFT, "aircraft" },
			{ KINDOF_HUGE_VEHICLE, "huge" }, { KINDOF_DRONE, "drone" }, { KINDOF_STRUCTURE, "structure" }, { KINDOF_HULK, "wreck" }, { KINDOF_PROJECTILE, "projectile" },
			{ KINDOF_MINE, "mine" }, { KINDOF_PARACHUTE, "parachute" }, { KINDOF_FS_BASE_DEFENSE, "defence" } };
		std::string kind;
		for (const auto &k : kinds)
			if (t->isKindOf(k.first))
				kind += std::string(kind.empty() ? "" : " ") + k.second;
		const ModuleInfo &draw = t->getDrawModuleInfo();
		Bool any = FALSE;
		for (Int m = 0; m < draw.getCount(); ++m)
		{
			const ModuleData *data = draw.getNthData(m);
			const W3DModelDrawModuleData *model = data ? data->getAsW3DModelDrawModuleData() : nullptr;
			const std::string prop = model == nullptr ? propModel(draw, m) : std::string();
			if (model == nullptr && prop.empty())
				continue;
			if (!any)
				line("%s  side %s  [%s]  scale %.3f\n", t->getName().str(), side, kind.c_str(), t->getAssetScale());
			any = TRUE;
			if (model == nullptr)
			{
				line("  W3DPropDraw\n    state [] %s\n", prop.c_str());
				add(prop, seen);
				continue;
			}
			line("  %s", draw.getNthName(m).str());
			if (model->m_attachToDrawableBone.isNotEmpty())
				line(" on:%s", model->m_attachToDrawableBone.str());
			for (const AsciiString &b : model->m_extraPublicBones)
				line(" bone:%s", b.str());
			line("\n");
			for (const ModelConditionInfo &s : model->m_conditionStates)
				listState("state", s, t->getAssetScale(), seen);
			for (const auto &s : model->m_transitionMap)
				listState("change", s.second, t->getAssetScale(), seen);
		}
		things += any ? 1 : 0;
	}
	// What no thing names, such as the scraps that explosions throw.
	if (FILE *wanted = fopen((folder() + "/" + WANTED).c_str(), "r"))
	{
		char row[256];
		while (fgets(row, sizeof(row), wanted) != nullptr)
		{
			row[strcspn(row, "\r\n")] = '\0';
			if (row[0] != '\0')
				add(row, seen);
		}
		fclose(wanted);
	}
	line("\n%d things, %d models\n\n", things, Int(s_items.size()));
}

// The parts of a model at rest: what hangs on which joint, and how large it is.
void listParts(RenderObjClass *robj, const Item &item)
{
	const HTreeClass *tree = robj->Get_HTree();
	line("model %s scale %.3f\n", item.model.c_str(), item.scale);
	if (tree != nullptr)
		for (Int b = 1; b < tree->Num_Pivots(); ++b)
		{
			const Matrix3D &at = robj->Get_Bone_Transform(b);
			const Vector3 p = at.Get_Translation(), x = at.Get_X_Vector(), z = at.Get_Z_Vector();
			line("  joint %3d %-18s on %3d  at %.2f %.2f %.2f  x %.2f %.2f %.2f  z %.2f %.2f %.2f\n", b, tree->Get_Bone_Name(b), tree->Get_Parent_Index(b), p.X, p.Y, p.Z, x.X, x.Y, x.Z, z.X, z.Y, z.Z);
		}
	const Int count = robj->Get_Num_Sub_Objects();
	for (Int i = 0; i < std::max(count, 1); ++i)
	{
		RenderObjClass *sub = count ? robj->Get_Sub_Object(i) : robj;
		if (sub == nullptr)
			continue;
		const Int bone = count ? robj->Get_Sub_Object_Bone_Index(sub) : 0;
		if (sub->Class_ID() == RenderObjClass::CLASSID_MESH)
		{
			MeshClass *mesh = static_cast<MeshClass *>(sub);
			MeshModelClass *model = mesh->Peek_Model();
			const Bool skin = model->Get_Flag(MeshGeometryClass::SKIN);
			Vector3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
			const Vector3 *v = model->Get_Vertex_Array();
			for (Int k = 0; !skin && k < model->Get_Vertex_Count(); ++k)
			{
				Vector3 p;
				Matrix3D::Transform_Vector(count ? robj->Get_Bone_Transform(bone) : robj->Get_Transform(), v[k], &p);
				lo.Update_Min(p);
				hi.Update_Max(p);
			}
			line("  part %-30s on %3d  %5d triangles%s%s%s", sub->Get_Name(), bone, model->Get_Polygon_Count(), skin ? " skin" : "",
				(mesh->Is_Alpha() || mesh->Is_Translucent()) ? " see-through" : "", sub->Is_Hidden() ? " hidden" : "");
			if (!skin)
				line("  %.2f %.2f %.2f .. %.2f %.2f %.2f", lo.X, lo.Y, lo.Z, hi.X, hi.Y, hi.Z);
			line("\n");
		}
		else
			line("  part %-30s on %3d  kind %d\n", sub->Get_Name(), bone, sub->Class_ID());
		if (count)
			REF_PTR_RELEASE(sub);
	}
}

// Everything drawn now is drawn with its textures: none may still be on its way.
void loadTextures()
{
	HashTemplateIterator<StringClass, TextureClass *> it(W3DDisplay::m_assetManager->Texture_Hash());
	std::vector<TextureClass *> waiting;
	for (it.First(); !it.Is_Done(); it.Next())
		if (it.Peek_Value() != nullptr && !it.Peek_Value()->Is_Initialized())
			waiting.push_back(it.Peek_Value());
	for (TextureClass *texture : waiting)
		TextureLoader::Request_Foreground_Loading(texture);
}

Bool photograph(RenderObjClass *robj, const Item &item)
{
	const SphereClass &ball = robj->Get_Bounding_Sphere();
	const Vector3 c = ball.Center;
	const Real r = std::max(ball.Radius, 0.5f);
	// As the game's camera sees it from the front left, then from behind on the right, from the side, from above.
	static const Real from[4][3] = { { 0.72f, 0.60f, 0.62f }, { -0.72f, -0.60f, 0.62f }, { 0.0f, 1.0f, 0.08f }, { -0.002f, 0.0f, 1.0f } };
	if (WW3D::Begin_Render(true, true, Vector3(0.42f, 0.42f, 0.44f)) != WW3D_ERROR_OK)
		return FALSE;
	for (Int i = 0; i < 4; ++i)
	{
		Vector3 d(from[i][0], from[i][1], from[i][2]);
		d.Normalize();
		const Real away = r / sinf(DEG_TO_RADF(9.0f));
		Matrix3D at;
		at.Look_At(c + d * away, c, 0.0f);
		s_camera->Set_Transform(at);
		s_camera->Set_Viewport(Vector2((i & 1) * 0.5f, (i >> 1) * 0.5f), Vector2((i & 1) * 0.5f + 0.5f, (i >> 1) * 0.5f + 0.5f));
		s_camera->Set_Clip_Planes(std::max(away - r * 2.0f, 0.5f), away + r * 2.0f);
		WW3D::Render(s_scene, s_camera);
	}
	Bool good = FALSE;
	IDirect3DDevice8 *device = DX8Wrapper::_Get_D3D_Device8();
	IDirect3DSurface8 *screen = nullptr, *copy = nullptr;
	if (SUCCEEDED(device->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &screen)) && screen != nullptr)
	{
		D3DSURFACE_DESC desc;
		screen->GetDesc(&desc);
		D3DLOCKED_RECT locked;
		if (SUCCEEDED(device->CreateImageSurface(desc.Width, desc.Height, desc.Format, &copy)) && copy != nullptr &&
				SUCCEEDED(device->CopyRects(screen, nullptr, 0, copy, nullptr)) && SUCCEEDED(copy->LockRect(&locked, nullptr, D3DLOCK_READONLY)))
		{
			const UnsignedInt by = std::max(1u, UnsignedInt(desc.Width / 2000u)), w = desc.Width / by, h = desc.Height / by;
			std::vector<uint8_t> rgb(size_t(w) * h * 3);
			for (UnsignedInt y = 0; y < h; ++y)
				for (UnsignedInt x = 0; x < w; ++x)
				{
					UnsignedInt sum[3] = { 0, 0, 0 };
					for (UnsignedInt j = 0; j < by * by; ++j)
					{
						const uint8_t *p = static_cast<const uint8_t *>(locked.pBits) + size_t(y * by + j / by) * locked.Pitch + size_t(x * by + j % by) * 4;
						for (Int k = 0; k < 3; ++k)
							sum[k] += p[2 - k];
					}
					for (Int k = 0; k < 3; ++k)
						rgb[(size_t(y) * w + x) * 3 + k] = uint8_t(sum[k] / (by * by));
				}
			copy->UnlockRect();
			good = GeneralsX::Graphics::savePng((s_dir + "/" + item.model + ".png").c_str(), w, h, rgb.data());
		}
	}
	if (copy)
		copy->Release();
	if (screen)
		screen->Release();
	WW3D::End_Render(false);
	return good;
}

void study(const Item &item)
{
	RenderObjClass *robj = W3DDisplay::m_assetManager->Create_Render_Obj(item.model.c_str(), item.scale, TEAM);
	if (robj == nullptr)
	{
		line("model %s: could not be made\n", item.model.c_str());
		++s_failed;
		return;
	}
	robj->Set_Transform(Matrix3D(true));
	for (Int i = 0; i < robj->Get_Num_Sub_Objects(); ++i)
	{
		RenderObjClass *sub = robj->Get_Sub_Object(i);
		const char *name = sub ? strchr(sub->Get_Name(), '.') : nullptr;
		for (const auto &h : item.hide)
			if (name != nullptr && _stricmp(name + 1, h.first.c_str()) == 0)
				sub->Set_Hidden(h.second);
		REF_PTR_RELEASE(sub);
	}
	listParts(robj, item);
	HAnimClass *anim = item.anim.empty() ? nullptr : W3DDisplay::m_assetManager->Get_HAnim(item.anim.c_str());
	if (anim != nullptr)
		robj->Set_Animation(anim, 0.0f);
	s_scene->Add_Render_Object(robj);
	loadTextures();
	if (!photograph(robj, item))
	{
		line("  no picture\n");
		++s_failed;
	}
	s_scene->Remove_Render_Object(robj);
	REF_PTR_RELEASE(anim);
	REF_PTR_RELEASE(robj);
}

void finish(const char *how)
{
	s_running = FALSE;
	line("\n%s: %d of %d models, %d without a picture\n", how, Int(s_next), Int(s_items.size()), Int(s_failed));
	snprintf(s_status, sizeof(s_status), "%s: %d of %d", how, Int(s_next), Int(s_items.size()));
	if (s_list != nullptr)
		fclose(s_list);
	s_list = nullptr;
	s_items.clear();
	REF_PTR_RELEASE(s_scene);
	REF_PTR_RELEASE(s_sun);
	REF_PTR_RELEASE(s_camera);
}
}

bool running() { return s_running != FALSE; }
const char *statusText() { return s_status; }

void want(const std::string &model)
{
	// Only where models were studied before: nobody else has a use for the list.
	std::error_code ec;
	if (!std::filesystem::is_directory(folder(), ec) || hasPicture(model))
		return;
	std::set<std::string> known;
	char row[256];
	if (FILE *before = fopen((folder() + "/" + WANTED).c_str(), "r"))
	{
		while (fgets(row, sizeof(row), before) != nullptr)
		{
			row[strcspn(row, "\r\n")] = '\0';
			known.insert(row);
		}
		fclose(before);
	}
	if (known.count(model) != 0)
		return;
	if (FILE *list = fopen((folder() + "/" + WANTED).c_str(), "a"))
	{
		fprintf(list, "%s\n", model.c_str());
		fclose(list);
	}
}

void toggle()
{
	if (s_running)
	{
		finish("Stopped");
		return;
	}
	// Never in a network game: the others would have to wait for this computer.
	if (folder().empty() || TheThingFactory == nullptr || W3DDisplay::m_assetManager == nullptr || (TheGameLogic != nullptr && TheGameLogic->isInMultiplayerGame()))
	{
		snprintf(s_status, sizeof(s_status), "Not available here");
		return;
	}
	s_dir = folder();
	std::error_code ec;
	std::filesystem::create_directories(s_dir, ec);
	s_adding = FALSE;
	if (FILE *before = fopen((s_dir + "/models.txt").c_str(), "r"))
	{
		char row[512];
		while (fgets(row, sizeof(row), before) != nullptr)
			s_adding |= strncmp(row, "Done: ", 6) == 0;
		fclose(before);
	}
	s_list = fopen((s_dir + "/models.txt").c_str(), s_adding ? "a" : "w");
	if (s_list == nullptr)
	{
		snprintf(s_status, sizeof(s_status), "Could not write the files");
		return;
	}
	s_items.clear();
	s_next = s_failed = 0;
	listThings();
	if (s_items.empty())
	{
		fclose(s_list);
		s_list = nullptr;
		snprintf(s_status, sizeof(s_status), "Nothing new here");
		return;
	}
	s_scene = NEW_REF(SimpleSceneClass, ());
	s_scene->Set_Ambient_Light(Vector3(0.5f, 0.5f, 0.54f));
	s_sun = NEW_REF(LightClass, (LightClass::DIRECTIONAL));
	s_sun->Set_Ambient(Vector3(0.0f, 0.0f, 0.0f));
	s_sun->Set_Diffuse(Vector3(0.9f, 0.87f, 0.8f));
	Matrix3D sun;
	// GeneralsX @bugfix Jarrod Strachan 23/12/2026 A light shines along its z axis, away from what it looks at: the first pictures were lit from below.
	sun.Look_At(Vector3(0.0f, 0.0f, 0.0f), Vector3(20.0f, 45.0f, 60.0f), 0.0f);
	s_sun->Set_Transform(sun);
	s_scene->Add_Render_Object(s_sun);
	s_camera = NEW_REF(CameraClass, ());
	s_camera->Set_View_Plane(DEG_TO_RADF(32.0f), DEG_TO_RADF(18.0f));
	s_running = TRUE;
	snprintf(s_status, sizeof(s_status), "0%%");
}

void tick()
{
	if (!s_running)
		return;
	if (W3DDisplay::m_assetManager == nullptr || (TheGameLogic != nullptr && (TheGameLogic->isInMultiplayerGame() || TheGameLogic->isLoadingMap())))
	{
		finish("Stopped");
		return;
	}
	GeneralsX::Graphics::pauseAiTextureUpscaling(true);
	const auto start = std::chrono::steady_clock::now();
	do
		study(s_items[s_next++]);
	while (s_next < s_items.size() && std::chrono::steady_clock::now() - start < std::chrono::milliseconds(45));
	GeneralsX::Graphics::pauseAiTextureUpscaling(false);
	if (s_list != nullptr)
		fflush(s_list);
	if (s_next >= s_items.size())
		finish("Done");
	else
		snprintf(s_status, sizeof(s_status), "%d%% (Enter stops)", Int(s_next * 100 / s_items.size()));
}

}
