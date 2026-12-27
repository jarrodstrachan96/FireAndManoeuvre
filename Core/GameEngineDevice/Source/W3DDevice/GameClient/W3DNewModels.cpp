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

// FILE: W3DNewModels.cpp ////////////////////////////////////////////////////////
// Fire & Manoeuvre: New Models; see W3DNewModels.h.
/////////////////////////////////////////////////////////////////////////////////

#include <windows.h>
#include "Common/GlobalData.h"
#include "Common/MapObject.h"
#include "Common/ModuleFactory.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/ThingFactory.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "W3DDevice/GameClient/Module/W3DModelDraw.h"
#include "W3DDevice/GameClient/W3DMenuPictures.h"
#include "W3DDevice/GameClient/W3DModelStudy.h"
#include "W3DDevice/GameClient/W3DNewModels.h"
#include "W3DDevice/GameClient/W3DNightLights.h"
#include "W3DDevice/GameClient/W3DAssetManager.h"
#include "W3DDevice/GameClient/W3DDisplay.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/hlod.h"
#include "WW3D2/htree.h"
#include "WW3D2/mesh.h"
#include "WW3D2/meshmdl.h"
#include "WW3D2/texture.h"
#include "WW3D2/w3d_file.h"
#include "WW3D2/ww3d.h"
#include "RAMFILE.h"

#include "GraphicsDriver/FamModel.h"
#include "GraphicsDriver/FamLogs.h"
#include "GraphicsDriver/FamSimplify.h"
#include "GraphicsDriver/PostFX.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

#ifdef _WIN32 // (windows.h takes these words for itself)
#undef far
#endif

namespace
{
namespace FamModel = GeneralsX::Graphics::FamModel;
namespace FamSimplify = GeneralsX::Graphics::FamSimplify;

const char *const PREFIX = "FMT"; // all our models' names begin with it

// models.log: what was found on the game's model and what took its place (this machine only).
void logLine(const char *format, ...)
{
	static Bool s_first = TRUE;
	const std::string &logs = GeneralsX::Graphics::logFolder();
	if (logs.empty())
		return;
	FILE *file = fopen((logs + "/models.log").c_str(), s_first ? "w" : "a");
	s_first = FALSE;
	if (file == nullptr)
		return;
	va_list args;
	va_start(args, format);
	vfprintf(file, format, args);
	va_end(args);
	fclose(file);
}

// A W3D file written in memory, for the loader every other model goes through.
class Writer
{
public:
	std::vector<char> data;
	void put(const void *p, size_t n) { const char *c = static_cast<const char *>(p); data.insert(data.end(), c, c + n); }
	template <class T> void put(const T &v) { put(&v, sizeof(v)); }
	size_t open(uint32 id) { put(id); put(uint32(0)); return data.size(); }
	void close(size_t start, Bool holdsChunks = FALSE)
	{
		const uint32 size = uint32(data.size() - start) | (holdsChunks ? 0x80000000u : 0u);
		memcpy(&data[start - 4], &size, 4);
	}
	template <class T> void chunk(uint32 id, const T &v) { const size_t c = open(id); put(v); close(c); }
	void text(uint32 id, const char *s) { const size_t c = open(id); put(s, strlen(s) + 1); close(c); }
};

std::string textureName(Int picture)
{
	return "fam_" + FamModel::pictureName(picture) + ".tga";
}

// joints: for a skin, which joint each corner hangs on (each is then in the space of its own), and
// box: how far it reaches at rest (low, high).
void writeMesh(Writer &w, const char *container, Int picture, const FamModel::Part &part, const std::vector<uint16> *joints = nullptr, const float *box = nullptr, const std::vector<W3dFamBlendStruct> *blends = nullptr)
{
	const size_t mesh = w.open(W3D_CHUNK_MESH);

	W3dMeshHeader3Struct header;
	memset(&header, 0, sizeof(header));
	header.Version = W3D_CURRENT_MESH_VERSION;
	const Bool lattice = (part.surface == FamModel::Lattice), leaves = (part.surface == FamModel::Leaves);
	header.Attributes = (joints ? W3D_MESH_FLAG_GEOMETRY_TYPE_SKIN : W3D_MESH_FLAG_GEOMETRY_TYPE_NORMAL) | W3D_MESH_FLAG_CAST_SHADOW | (lattice || leaves ? W3D_MESH_FLAG_TWO_SIDED : 0);
	strlcpy(header.MeshName, part.name, sizeof(header.MeshName));
	strlcpy(header.ContainerName, container, sizeof(header.ContainerName));
	header.NumTris = uint32(part.index.size() / 3);
	header.NumVertices = uint32(part.vertices.size());
	header.NumMaterials = 1;
	header.SortLevel = SORT_LEVEL_NONE;
	header.VertexChannels = W3D_VERTEX_CHANNEL_LOCATION | W3D_VERTEX_CHANNEL_NORMAL | W3D_VERTEX_CHANNEL_TEXCOORD | W3D_VERTEX_CHANNEL_COLOR | (joints ? W3D_VERTEX_CHANNEL_BONEID : 0);
	header.FaceChannels = W3D_FACE_CHANNEL_FACE;
	float lo[3] = { 1e9f, 1e9f, 1e9f }, hi[3] = { -1e9f, -1e9f, -1e9f };
	for (const FamModel::Vertex &v : part.vertices)
		for (Int k = 0; k < 3; ++k)
		{
			lo[k] = std::min(lo[k], v.position[k]);
			hi[k] = std::max(hi[k], v.position[k]);
		}
	for (Int k = 0; box != nullptr && k < 3; ++k)
	{
		lo[k] = box[k];
		hi[k] = box[k + 3];
	}
	header.Min.X = lo[0]; header.Min.Y = lo[1]; header.Min.Z = lo[2];
	header.Max.X = hi[0]; header.Max.Y = hi[1]; header.Max.Z = hi[2];
	header.SphCenter.X = (lo[0] + hi[0]) * 0.5f;
	header.SphCenter.Y = (lo[1] + hi[1]) * 0.5f;
	header.SphCenter.Z = (lo[2] + hi[2]) * 0.5f;
	header.SphRadius = 0.5f * sqrtf((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]) + (hi[2] - lo[2]) * (hi[2] - lo[2]));
	w.chunk(W3D_CHUNK_MESH_HEADER3, header);

	size_t c = w.open(W3D_CHUNK_VERTICES);
	for (const FamModel::Vertex &v : part.vertices)
		w.put(v.position, 12);
	w.close(c);
	c = w.open(W3D_CHUNK_VERTEX_NORMALS);
	for (const FamModel::Vertex &v : part.vertices)
		w.put(v.normal, 12);
	w.close(c);
	if (joints != nullptr)
	{
		c = w.open(W3D_CHUNK_VERTEX_INFLUENCES);
		for (const uint16 joint : *joints)
		{
			W3dVertInfStruct influence;
			memset(&influence, 0, sizeof(influence));
			influence.BoneIdx = joint;
			w.put(influence);
		}
		w.close(c);
	}
	if (blends != nullptr && !blends->empty())
	{
		c = w.open(W3D_CHUNK_FAM_BLENDS);
		w.put(blends->data(), uint32(blends->size() * sizeof(W3dFamBlendStruct)));
		w.close(c);
	}
	c = w.open(W3D_CHUNK_TRIANGLES);
	for (size_t i = 0; i + 2 < part.index.size(); i += 3)
	{
		W3dTriStruct t;
		memset(&t, 0, sizeof(t));
		const float *p[3];
		for (Int k = 0; k < 3; ++k)
		{
			t.Vindex[k] = part.index[i + k];
			p[k] = part.vertices[part.index[i + k]].position;
		}
		Vector3 a(p[0][0], p[0][1], p[0][2]), n;
		Vector3::Cross_Product(Vector3(p[1][0], p[1][1], p[1][2]) - a, Vector3(p[2][0], p[2][1], p[2][2]) - a, &n);
		n.Normalize();
		t.Normal.X = n.X; t.Normal.Y = n.Y; t.Normal.Z = n.Z;
		t.Dist = Vector3::Dot_Product(n, a);
		w.put(t);
	}
	w.close(c);

	W3dMaterialInfoStruct info;
	info.PassCount = info.VertexMaterialCount = info.ShaderCount = info.TextureCount = 1;
	w.chunk(W3D_CHUNK_MATERIAL_INFO, info);

	W3dShaderStruct shader;
	memset(&shader, 0, sizeof(shader));
	shader.DepthCompare = W3DSHADER_DEPTHCOMPARE_PASS_LEQUAL;
	shader.DepthMask = W3DSHADER_DEPTHMASK_WRITE_ENABLE;
	shader.DestBlend = W3DSHADER_DESTBLENDFUNC_ZERO;
	shader.SrcBlend = W3DSHADER_SRCBLENDFUNC_ONE;
	shader.PriGradient = W3DSHADER_PRIGRADIENT_MODULATE;
	shader.SecGradient = W3DSHADER_SECGRADIENT_DISABLE;
	shader.Texturing = W3DSHADER_TEXTURING_ENABLE;
	shader.AlphaTest = lattice || leaves ? W3DSHADER_ALPHATEST_ENABLE : W3DSHADER_ALPHATEST_DISABLE;
	w.chunk(W3D_CHUNK_SHADERS, shader);

	const size_t materials = w.open(W3D_CHUNK_VERTEX_MATERIALS), material = w.open(W3D_CHUNK_VERTEX_MATERIAL);
	w.text(W3D_CHUNK_VERTEX_MATERIAL_NAME, part.name);
	W3dVertexMaterialStruct vm;
	memset(&vm, 0, sizeof(vm));
	const Bool track = (part.surface == FamModel::Track);
	if (track) // W3DTankDraw rolls these
		vm.Attributes = W3DVERTMAT_STAGE0_MAPPING_LINEAR_OFFSET;
	vm.Ambient.R = vm.Ambient.G = vm.Ambient.B = 255;
	vm.Diffuse.R = vm.Diffuse.G = vm.Diffuse.B = 255;
	if (part.surface == FamModel::Light)
		vm.Emissive.R = vm.Emissive.G = vm.Emissive.B = 255;
	vm.Shininess = 1.0f;
	vm.Opacity = 1.0f;
	w.chunk(W3D_CHUNK_VERTEX_MATERIAL_INFO, vm);
	if (track)
		w.text(W3D_CHUNK_VERTEX_MAPPER_ARGS0, "UPerSec=0.0\r\nVPerSec=0.0\r\n");
	w.close(material, TRUE);
	w.close(materials, TRUE);

	const size_t textures = w.open(W3D_CHUNK_TEXTURES), texture = w.open(W3D_CHUNK_TEXTURE);
	w.text(W3D_CHUNK_TEXTURE_NAME, textureName(track ? FamModel::kTracks : lattice ? FamModel::kLattice : leaves ? FamModel::kLeaves : part.surface == FamModel::Rock ? FamModel::kRock : picture).c_str());
	w.close(texture, TRUE);
	w.close(textures, TRUE);

	const size_t pass = w.open(W3D_CHUNK_MATERIAL_PASS);
	w.chunk(W3D_CHUNK_VERTEX_MATERIAL_IDS, uint32(0));
	w.chunk(W3D_CHUNK_SHADER_IDS, uint32(0));
	c = w.open(W3D_CHUNK_DCG);
	for (const FamModel::Vertex &v : part.vertices)
	{
		W3dRGBAStruct color;
		color.R = v.color[0]; color.G = v.color[1]; color.B = v.color[2]; color.A = 255;
		w.put(color);
	}
	w.close(c);
	const size_t stage = w.open(W3D_CHUNK_TEXTURE_STAGE);
	w.chunk(W3D_CHUNK_TEXTURE_IDS, uint32(0));
	c = w.open(W3D_CHUNK_STAGE_TEXCOORDS);
	for (const FamModel::Vertex &v : part.vertices)
	{
		W3dTexCoordStruct uv;
		uv.U = v.uv[0];
		uv.V = 1.0f - v.uv[1]; // the loader turns it over
		w.put(uv);
	}
	w.close(c);
	w.close(stage, TRUE);
	w.close(pass, TRUE);
	w.close(mesh, TRUE);
}

// The pictures of the surfaces. A crew of threads makes them all once, starting when the game first draws anything (the
// main menu), and keeps them in the player's folder; after that it only reads the ones a match asks for.
// GeneralsX @performance Jarrod Strachan 26/12/2026 The first time takes the whole processor now: in the menu whatever the
// game itself leaves, on a loading screen all of it, and only a little while a match is played. It used to be one thread
// and its helpers in the menu, too.
class Pictures
{
public:
	typedef std::shared_ptr<FamModel::Picture> Ptr;

	Pictures()
	{
		m_folder = TheGlobalData->getPath_UserData().str();
		if (!m_folder.empty() && m_folder.back() != '/' && m_folder.back() != '\\')
			m_folder += '/';
		m_folder += "ModelCache";
		// What the thread uses has to outlive this.
		FamModel::Look look;
		FamModel::find("", look);
		FamModel::pictureKey(0);
		// (more can read than make: a picture being made takes several hundred megabytes, and more than one thread)
		const UnsignedInt crew = std::clamp(m_cores / 2u, 2u, 8u);
		for (UnsignedInt i = 0; i < crew; ++i)
			m_crew.emplace_back([this] { work(); });
	}
	~Pictures()
	{
		{
			const std::lock_guard<std::mutex> hold(m_lock);
			m_stop = true;
		}
		FamModel::leaveUnfinished();
		m_wake.notify_all();
		for (std::thread &t : m_crew)
			t.join();
	}
	// A loading screen waits, for the next second at least.
	void hurry()
	{
		const std::lock_guard<std::mutex> hold(m_lock);
		const Bool already = isWaitedFor();
		m_waitedUntil = std::chrono::steady_clock::now() + std::chrono::seconds(1);
		if (!already)
			m_wake.notify_all();
	}
	void setPlaying(Bool playing)
	{
		if (m_playing == playing)
			return; // (only the game's own thread changes it)
		const std::lock_guard<std::mutex> hold(m_lock);
		m_playing = playing;
		m_wake.notify_all();
	}
	Bool isMade(Int picture) const
	{
		return FamModel::hasPicture(m_folder.c_str(), picture);
	}
	// The picture once it is there; else null, and it is on its way.
	Ptr take(Int picture)
	{
		const std::lock_guard<std::mutex> hold(m_lock);
		const auto ready = m_ready.find(picture);
		if (ready != m_ready.end())
		{
			Ptr p = ready->second;
			m_ready.erase(ready);
			m_wanted.erase(picture);
			m_wake.notify_all();
			return p;
		}
		if (m_wanted.insert(picture).second)
		{
			m_asked.push_back(picture);
			m_wake.notify_all();
		}
		return nullptr;
	}
	// needed: what is still there of others, nobody came for. soon: to be made next when nobody waits for any.
	void startMatch(const std::set<Int> &needed, const std::vector<Int> &soon)
	{
		const std::lock_guard<std::mutex> hold(m_lock);
		for (auto it = m_ready.begin(); it != m_ready.end();)
			if (needed.count(it->first) == 0)
			{
				m_wanted.erase(it->first);
				it = m_ready.erase(it);
			}
			else
				++it;
		m_soon.assign(soon.begin(), soon.end());
		m_wake.notify_all();
	}

private:
	Bool isWaitedFor() const { return std::chrono::steady_clock::now() < m_waitedUntil; }
	// (not faster than they are handed on: each is some ten megabytes)
	Bool canRead() const { return !m_asked.empty() && (!isWaitedFor() || m_ready.size() < 64u); }
	UnsignedInt makersNow() const
	{
		return isWaitedFor() ? 1u + std::clamp(m_cores / 4u, 1u, 3u) : m_playing ? 1u : std::clamp(m_cores / 4u, 1u, 3u);
	}

	void work()
	{
		enum { READ, MAKE, AHEAD } task = READ;
		for (;;)
		{
			Int picture = 0;
			Bool waitedFor = FALSE, playing = FALSE;
			{
				std::unique_lock<std::mutex> hold(m_lock);
				m_wake.wait(hold, [&] {
					return m_stop || canRead() || (m_making < makersNow() && (!m_toMake.empty() || !m_soon.empty() || m_next < FamModel::pictures()));
				});
				if (m_stop)
					return;
				if (canRead())
				{
					task = READ;
					picture = m_asked.front();
					m_asked.pop_front();
				}
				else if (!m_toMake.empty())
				{
					task = MAKE;
					picture = m_toMake.front();
					m_toMake.pop_front();
				}
				else
				{
					task = AHEAD;
					if (!m_soon.empty())
					{
						picture = m_soon.front();
						m_soon.pop_front();
					}
					else if (picture = m_next++; !FamModel::isMadeAhead(picture))
						continue;
				}
				if (!m_busy.insert(picture).second)
					continue; // whoever is at it hands it over
				if (task != READ)
					++m_making;
				waitedFor = isWaitedFor();
				playing = m_playing;
			}
			Ptr p;
			Bool absent = FALSE;
			// GeneralsX @bugfix Jarrod Strachan 26/12/2026 Out of memory, or a folder that cannot be used, ended the game here
			try
			{
				if (task == READ)
				{
					FamModel::setPace(FamModel::Pace::Hurry);
					p = std::make_shared<FamModel::Picture>();
					if (!FamModel::loadPicture(m_folder.c_str(), picture, *p))
					{
						p = nullptr;
						absent = TRUE;
					}
				}
				else if (task == MAKE || !isMade(picture))
				{
					FamModel::setPace(waitedFor ? FamModel::Pace::Hurry : playing ? FamModel::Pace::Gentle : FamModel::Pace::Spare);
					FamModel::useThreads(playing && !waitedFor ? std::clamp(m_cores / 4u, 1u, 4u) : std::clamp(m_cores / 2u, 1u, 8u));
					p = std::make_shared<FamModel::Picture>();
					FamModel::makePicture(picture, *p);
					{
						const std::lock_guard<std::mutex> hold(m_lock);
						if (m_stop)
							return;
					}
					FamModel::savePicture(m_folder.c_str(), picture, *p);
				}
			}
			catch (const std::exception &e)
			{
				logLine("picture %d is not made: %s\n", picture, e.what());
				if (task != AHEAD && (p == nullptr || p->color.empty()))
					p = std::make_shared<FamModel::Picture>(); // (an empty one: nobody waits for it any longer, and the original stays)
				else if (p != nullptr && p->color.empty())
					p = nullptr;
			}
			const std::lock_guard<std::mutex> hold(m_lock);
			m_busy.erase(picture);
			if (task != READ)
				--m_making;
			if (m_wanted.count(picture) != 0)
			{
				if (p != nullptr)
					m_ready[picture] = p;
				else if (absent)
					m_toMake.push_back(picture);
				else // asked for while this only looked whether it was there
					m_asked.push_front(picture);
			}
			m_wake.notify_all();
		}
	}

	const UnsignedInt m_cores = std::max(1u, std::thread::hardware_concurrency());
	std::string m_folder;
	std::mutex m_lock;
	std::condition_variable m_wake;
	std::deque<Int> m_asked, m_toMake, m_soon; // to be read; found missing; nobody waits for
	Int m_next = Int(FamModel::kRock);         // the rest of those made ahead, in their order
	UnsignedInt m_making = 0;
	std::set<Int> m_wanted, m_busy; // asked for and not handed over yet; being made or read
	std::map<Int, Ptr> m_ready;
	std::chrono::steady_clock::time_point m_waitedUntil;
	Bool m_playing = FALSE;
	Bool m_stop = FALSE;
	std::vector<std::thread> m_crew;
};

Pictures &pictures()
{
	static Pictures s_pictures;
	return s_pictures;
}

struct Held
{
	TextureClass *texture = nullptr; // (none: it could not be had)
	uint64_t bytes = 0;              // what it was to take of the graphics card's memory
};
std::map<Int, Held> s_textures; // held on to: the manager lets go of all between maps

// GeneralsX @performance Jarrod Strachan 27/12/2026 They are no larger than the camera can show, so a match takes about a
// gigabyte. A card that has not even that to spare gets their smaller levels, rather than being filled to the brim.
UnsignedInt mostFor(const std::set<Int> &wanted, uint64_t &bytes)
{
	const uint64_t share = GeneralsX::Graphics::surfaceMemoryShare();
	UnsignedInt most = 4096u;
	for (;; most /= 2u)
	{
		bytes = 0;
		for (const Int picture : wanted)
			bytes += FamModel::bytesOf(picture, most);
		if (bytes <= share || most <= 256u)
			return most;
	}
}
// (before the first match there are only the few of the main menu)
UnsignedInt &mostNow()
{
	static UnsignedInt s_most = 4096u;
	return s_most;
}

// Puts a picture where the asset manager looks for it by name. One a frame at most, unless a
// loading screen is up: it is several megabytes for the graphics card.
FamModels::Attached provideTexture(Int picture, Bool loading = FALSE)
{
	const StringClass name(textureName(picture).c_str(), true);
	auto &known = W3DDisplay::m_assetManager->Texture_Hash();
	const auto held = s_textures.find(picture);
	const uint64_t bytes = FamModel::bytesOf(picture, mostNow());
	TextureClass *old = nullptr; // is there, but in the size of another match
	if (held != s_textures.end() && held->second.texture != nullptr && held->second.bytes != bytes)
		old = held->second.texture;
	else if (known.Get(name) != nullptr)
		return FamModels::ATTACHED;
	else if (held != s_textures.end())
	{
		if (held->second.texture == nullptr)
			return FamModels::NONE;
		held->second.texture->Add_Ref();
		known.Insert(name, held->second.texture);
		return FamModels::ATTACHED;
	}
	static UnsignedInt s_frame = ~0u;
	if (!loading && s_frame == WW3D::Get_Frame_Count())
		return FamModels::LATER;
	const Pictures::Ptr made = pictures().take(picture);
	if (made == nullptr)
		return FamModels::LATER;
	s_frame = WW3D::Get_Frame_Count();
	const auto start = std::chrono::steady_clock::now();
	s_textures[picture] = { old, bytes };
	IDirect3DTexture8 *d3d = old != nullptr ? old->Peek_D3D_Texture() : DX8Wrapper::_Create_DX8_Texture(64, 64, WW3D_FORMAT_A8R8G8B8, MIP_LEVELS_ALL);
	if (d3d == nullptr)
		return FamModels::NONE;
	FamModel::shrink(*made, mostNow());
	const auto handOver = [&]() -> Bool { return GeneralsX::Graphics::setTextureSurface(d3d, made->size, made->color, made->materialSize, made->material); };
	Bool taken = handOver();
	// The card has less room than it said (other programs have some of it): rather a coarse one than none.
	while (!taken && old == nullptr && made->size > 256u)
	{
		FamModel::shrink(*made, made->size / 2u);
		taken = handOver();
	}
	if (old == nullptr)
	{
		if (taken)
		{
			TextureClass *texture = NEW_REF(TextureClass, (d3d));
			texture->Set_Texture_Name(name);
			s_textures[picture].texture = texture;
			texture->Add_Ref();
			known.Insert(name, texture);
		}
		d3d->Release();
	}
	else if (known.Get(name) == nullptr)
	{
		old->Add_Ref();
		known.Insert(name, old);
	}
	logLine("%s: %u pixels, %s, %.1f ms to hand over\n", textureName(picture).c_str(), made->size, taken ? "taken" : "NOT TAKEN",
		std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
	return taken || old != nullptr ? FamModels::ATTACHED : FamModels::NONE;
}

// The pictures it has in common with others.
std::vector<Int> sharedBy(Int design)
{
	if (FamModel::isRemade(design))
		return { FamModel::kRock, FamModel::kLeaves };
	return { FamModel::isTree(design) ? FamModel::kLeaves : FamModel::isStructure(design) ? FamModel::kLattice : FamModel::kTracks };
}

// A mesh of the game's model that ours stands in for: its body, not a flash, a beam or a glow.
// whole: of a structure, a soldier or a tree, what is seen through and skins as well.
Bool standsForAll(Int design) { return FamModel::isSoldier(design) || FamModel::isStructure(design) || FamModel::isTree(design); }
MeshClass *bodyMesh(RenderObjClass *sub, Bool whole)
{
	if (sub == nullptr || sub->Class_ID() != RenderObjClass::CLASSID_MESH)
		return nullptr;
	MeshClass *mesh = static_cast<MeshClass *>(sub);
	const char *name = strchr(mesh->Get_Name(), '.');
	name = name ? name + 1 : mesh->Get_Name();
	if (_strnicmp(mesh->Get_Name(), PREFIX, strlen(PREFIX)) == 0 || mesh->Peek_Model() == nullptr)
		return nullptr;
	if (whole)
	{
		if (mesh->Is_Additive() || mesh->Peek_Model()->Get_Single_Shader().Get_Dst_Blend_Func() == ShaderClass::DSTBLEND_ONE)
			return nullptr;
	}
	else if (mesh->Is_Alpha() || mesh->Is_Translucent() || mesh->Peek_Model()->Get_Flag(MeshGeometryClass::SKIN))
		return nullptr;
	// (Ours have no knife of their own; and the cracks before an avalanche lie on ours as they did.)
	for (const char *other : { "MUZZLE", "FLASH", "HEADLIGHT", "FX", "KNIFE", "CRACKS" })
		if (strstr(name, other) != nullptr)
			return nullptr;
	return mesh;
}

// How a track's picture runs along it: how much of it per unit of length, and whether it grows
// towards the front on the ground (+) or towards the back (-). 0: cannot tell.
Real treadRun(MeshClass *mesh)
{
	MeshModelClass *model = mesh->Peek_Model();
	const Vector2 *uv = model->Get_UV_Array(0, 0);
	const Vector3 *v = model->Get_Vertex_Array();
	const TriIndex *tri = model->Get_Polygon_Array();
	if (uv == nullptr || v == nullptr || tri == nullptr)
		return 0.0f;
	Real low = 1e9f, high = -1e9f;
	for (Int i = 0; i < model->Get_Vertex_Count(); ++i)
	{
		low = std::min(low, v[i].Z);
		high = std::max(high, v[i].Z);
	}
	Real length = 0.0f, run = 0.0f, way = 0.0f;
	for (Int i = 0; i < model->Get_Polygon_Count(); ++i)
		for (Int k = 0; k < 3; ++k)
		{
			const Int a = tri[i][k], b = tri[i][(k + 1) % 3];
			const Vector3 d = v[b] - v[a];
			if (fabsf(d.X) < 0.3f || fabsf(d.Y) + fabsf(d.Z) > 0.3f * fabsf(d.X))
				continue;
			const Real du = uv[b].X - uv[a].X;
			length += fabsf(d.X);
			run += fabsf(du);
			const Real side = (v[a].Z + v[b].Z) * 0.5f < (low + high) * 0.5f ? 1.0f : -1.0f;
			way += side * (d.X > 0.0f ? du : -du);
		}
	return length > 0.0f ? (way < 0.0f ? -run : run) / length : 0.0f;
}

// What was made for one of the game's models, at one scale and colour.
struct Made
{
	struct Mesh
	{
		std::string name;     // ours
		Int bone;             // it hangs on
		std::string original; // the part of the game's model it stands in for; empty: none in particular
		Bool light;           // seen after dark
		MeshClass::FamRange range = MeshClass::FAM_ALWAYS;
	};
	Bool good = FALSE, tried = FALSE;
	std::vector<Mesh> meshes;
};
std::map<std::string, Made> s_made;

const char *partName(RenderObjClass *sub)
{
	const char *name = strchr(sub->Get_Name(), '.');
	return name ? name + 1 : sub->Get_Name();
}

// Calls with each name in "A|B|C" until one is taken.
template <class F> Bool firstOf(const char *names, F takes)
{
	for (const char *at = names; at != nullptr && *at != 0;)
	{
		const char *end = strchr(at, '|');
		if (takes(end ? std::string(at, end) : std::string(at)))
			return TRUE;
		at = end ? end + 1 : nullptr;
	}
	return FALSE;
}

// GeneralsX @feature Jarrod Strachan 23/12/2026 Soldiers a little larger than life, so that they can be made
// out from above, and a rifleman who holds his rifle in both hands instead of shouldering it like a
// launcher. Both are done to the pose when it is about to be drawn: the game's own bones at rest, its
// geometry and what it counts as a hit know nothing of it.
const Real SOLDIER_SIZE = 1.18f;
// Animals and those who drive them are skins over a skeleton, too, but as large as they were; so is the
// column on the bridge, 24 men in one model, who would be pushed apart, a parachute and a cargo net.
Real figureSize(const char *modelName)
{
	return _strnicmp(modelName, "cv", 2) == 0 || _strnicmp(modelName, "ciox", 4) == 0 || _strnicmp(modelName, "inf4brg", 7) == 0
		|| _strnicmp(modelName, "avchinook", 9) == 0 || _strnicmp(modelName, "pmparacht", 9) == 0 ? 1.0f : SOLDIER_SIZE;
}

// GeneralsX @feature Jarrod Strachan 25/12/2026 People move as FamFigure has them, not as the game's animations do.
class SoldierPose : public FamPoseClass
{
public:
	SoldierPose() = default;
	SoldierPose(const SoldierPose &o) : on(o.on), hung(o.hung), size(o.size), hangs(o.hangs), weapon(o.weapon), thrown(o.thrown), finder(o.finder),
		figure(o.figure ? new FamFigure::Figure(*o.figure) : nullptr) {}

	Bool on = FALSE;		// ours is the one that is seen
	Bool hung = FALSE;	// from a parachute
	Real size = SOLDIER_SIZE;	// how much larger than the game's own he is drawn
	Int hangs = 0;			// the joint a parachute holds him by
	std::vector<Int> weapon, thrown, finder; // the sub-objects of the game's own that are it: he has it while one of them is to be seen
	std::unique_ptr<FamFigure::Figure> figure; // none: an animal, or a crowd in one model

	FamPoseClass *Clone() const override { return new SoldierPose(*this); }

	void Apply(PivotClass *p, int count) override
	{
		if (!on)
			return;
		if (figure && figure->driven() && animated())
			return figure->apply(p, count);
		const Vector3 about = p[hung && hangs > 0 ? hangs : 0].Transform.Get_Translation();
		for (Int i = 1; i < count; ++i)
			p[i].Transform.Set_Translation(about + (p[i].Transform.Get_Translation() - about) * size);
	}
	static Bool animated() { return TheGlobalData == nullptr || TheGlobalData->isNewAnimations(); }
};

// Every render object has a tree of its own; the engine only gives it out to be read.
HTreeClass *treeOf(RenderObjClass *robj) { return const_cast<HTreeClass *>(robj->Get_HTree()); }

// Some of their skeletons have arms and legs in one piece: ours bend.
void addJoints(HTreeClass *tree, Real scale)
{
	for (const FamFigure::Missing &joint : FamFigure::missingJoints(tree->Fam_Pivots(), tree->Num_Pivots(), scale))
		tree->Fam_Add_Pivot(joint.name.c_str(), joint.parent, joint.base);
}

SoldierPose *poseOf(RenderObjClass *robj)
{
	HTreeClass *tree = robj ? treeOf(robj) : nullptr;
	return tree ? static_cast<SoldierPose *>(tree->Fam_Peek_Pose()) : nullptr;
}

void givePose(RenderObjClass *robj, const char *modelName, const std::map<std::string, Int> &originals)
{
	HTreeClass *tree = treeOf(robj);
	SoldierPose *pose = new SoldierPose;
	pose->size = figureSize(modelName);
	pose->hangs = tree->Get_Bone_Index("PARA_MAN");
	static UnsignedInt seed = 0;
	if (pose->size != 1.0f)
		pose->figure = FamFigure::Figure::of(tree->Fam_Pivots(), tree->Num_Pivots(), modelName, pose->size, ++seed);
	if (pose->figure)
		for (const auto &[name, i] : originals)
		{
			RenderObjClass *sub = robj->Get_Sub_Object(i);
			const Int joint = robj->Get_Sub_Object_Bone_Index(sub);
			REF_PTR_RELEASE(sub);
			const std::vector<Int> thrown = pose->figure->thrown();
			if (joint > 0 && joint == pose->figure->weapon())
				pose->weapon.push_back(i);
			else if (joint > 0 && joint == pose->figure->finder())
				pose->finder.push_back(i);
			else if (std::find(thrown.begin(), thrown.end(), joint) != thrown.end())
				pose->thrown.push_back(i);
		}
	tree->Fam_Set_Pose(pose);
}

// Where the game's own skin reaches, joint by joint, at rest: to compare ours with.
void logSkin(RenderObjClass *fresh, MeshClass *mesh)
{
	MeshModelClass *model = mesh->Peek_Model();
	const uint16 *joints = model->Get_Vertex_Bone_Links();
	const HTreeClass *tree = fresh->Get_HTree();
	if (joints == nullptr)
		return;
	std::map<Int, std::pair<Vector3, Vector3>> boxes;
	for (Int i = 0; i < model->Get_Vertex_Count(); ++i)
	{
		Vector3 p;
		Matrix3D::Transform_Vector(fresh->Get_Bone_Transform(joints[i]), model->Get_Vertex_Array()[i], &p);
		auto &box = boxes.emplace(joints[i], std::make_pair(p, p)).first->second;
		box.first.Update_Min(p);
		box.second.Update_Max(p);
	}
	for (const auto &[joint, box] : boxes)
		logLine("  %s on %s: %.2f %.2f %.2f .. %.2f %.2f %.2f\n", partName(mesh), tree->Get_Bone_Name(joint), box.first.X, box.first.Y, box.first.Z, box.second.X, box.second.Y, box.second.Z);
}

// The joint of the first of these names there is, or 0.
Int jointOf(const HTreeClass *tree, const std::string &names)
{
	Int joint = 0;
	firstOf(names.c_str(), [&](const std::string &name) {
		joint = tree->Get_Bone_Index(name.c_str());
		return joint > 0;
	});
	return joint;
}

// Moves a corner into the space of the joint it hangs on.
void hang(FamModel::Vertex &v, const Matrix3D &back, Real scale, Real size = 1.0f)
{
	Vector3 p, n;
	Matrix3D::Transform_Vector(back, Vector3(v.position[0] * scale, v.position[1] * scale, v.position[2] * scale), &p);
	Matrix3D::Rotate_Vector(back, Vector3(v.normal[0], v.normal[1], v.normal[2]), &n);
	for (Int k = 0; k < 3; ++k)
	{
		v.position[k] = p[k] * size;
		v.normal[k] = n[k];
	}
}

// GeneralsX @performance Jarrod Strachan 25/12/2026 From the usual height of the camera a soldier is some 60 points tall:
// there a third of his triangles look the same. Which they are is worked out once, whatever his colour.
const size_t WORTH_IT = 4500, FROM_AFAR = 3600; // triangles
std::vector<uint16_t> lighter(Int picture, const FamModel::Part &all)
{
	static std::map<std::array<size_t, 3>, std::vector<uint16_t>> s_known;
	std::vector<uint16_t> &index = s_known[{ size_t(picture), all.vertices.size(), all.index.size() }];
	if (index.empty())
	{
		std::vector<std::array<float, 3>> places;
		for (const FamModel::Vertex &v : all.vertices)
			places.push_back({ v.position[0], v.position[1], v.position[2] });
		for (const uint32_t i : FamSimplify::fewer(places, std::vector<uint32_t>(all.index.begin(), all.index.end()), FROM_AFAR))
			index.push_back(uint16_t(i));
	}
	return index;
}

// A soldier's parts made into one skin, its corners in order of their joints: as many as the
// joints are how often the game changes from one to the next.
// afar: also a lighter one of that name, if it is worth it; gives whether it was written.
Bool writeSkin(Writer &w, const char *container, const char *name, const char *afar, Int picture, const std::vector<const FamModel::Part *> &parts, RenderObjClass *fresh, const char *modelName, Real scale)
{
	const HTreeClass *tree = fresh->Get_HTree();
	const Real size = figureSize(modelName);
	FamModel::Part all;
	all.name = name;
	all.follows = nullptr;
	all.surface = FamModel::Skin;
	struct Hangs { uint16 joint, other; float weight; };
	std::vector<Hangs> joints;
	// Corners that are the same are one: found by a table of twice their number, each at its hash or the next free place.
	using Key = std::array<float, 14>;
	size_t corners = 0, room = 64;
	for (const FamModel::Part *part : parts)
		corners += part->vertices.size();
	while (room < corners * 2)
		room *= 2;
	std::vector<Int> table(room, -1);
	std::vector<Key> keys;
	keys.reserve(corners);
	const auto placeOf = [&](Key &key) {
		UnsignedInt hash = 2166136261u;
		for (float &f : key)
		{
			f += 0.0f; // (one zero, not two)
			UnsignedInt bits;
			memcpy(&bits, &f, sizeof(bits));
			hash = (hash ^ bits) * 16777619u;
			hash ^= hash >> 15;
		}
		size_t at = hash & (room - 1);
		while (table[at] >= 0 && keys[size_t(table[at])] != key)
			at = (at + 1) & (room - 1);
		return at;
	};
	for (const FamModel::Part *one : parts)
	{
		const FamModel::Part &part = *one;
		const Bool nearest = (part.second == "NEAREST"); // each corner goes with the closest of the joints named
		std::vector<Int> among, holds;
		if (nearest)
			firstOf(part.bones.c_str(), [&](const std::string &name) {
				const Int joint = tree->Get_Bone_Index(name.c_str());
				if (joint > 0)
					among.push_back(joint);
				return FALSE;
			});
		const auto named = [&](const std::string &names) {
			holds.push_back(jointOf(tree, names));
			if (holds.back() == 0)
				logLine("  %s: no bone %s in %s\n", part.name, names.c_str(), modelName);
		};
		named(part.bones);
		if (part.second.empty() || nearest)
			holds.push_back(holds[0]);
		else
			named(part.second);
		for (const FamModel::Part::Bend &bend : part.bends)
			named(bend.bones);
		std::vector<uint16_t> place;
		for (const FamModel::Vertex &v : part.vertices)
		{
			Hangs h = { uint16(holds[0]), uint16(holds[0]), 0.0f };
			if (!nearest)
			{
				const FamModel::Held held = FamModel::heldBy(part, v.position);
				h = { uint16(holds[held.a]), uint16(holds[held.b]), held.w };
				if (h.joint == h.other)
					h.weight = 0.0f;
			}
			Real best = 1e30f;
			for (const Int j : among)
			{
				const Real away = (fresh->Get_Bone_Transform(j).Get_Translation() - Vector3(v.position[0], v.position[1], v.position[2]) * scale).Length2();
				if (away < best)
				{
					best = away;
					h.joint = h.other = uint16(j);
				}
			}
			Key is = { v.position[0], v.position[1], v.position[2], v.normal[0], v.normal[1], v.normal[2], v.uv[0], v.uv[1],
				Real(v.color[0]), Real(v.color[1]), Real(v.color[2]), Real(h.joint), Real(h.other), h.weight };
			const size_t at = placeOf(is);
			if (table[at] >= 0)
				place.push_back(uint16_t(table[at]));
			else
			{
				table[at] = Int(keys.size());
				keys.push_back(is);
				place.push_back(uint16_t(table[at]));
				joints.push_back(h);
				all.vertices.push_back(v);
			}
		}
		for (const uint16_t i : part.index)
			all.index.push_back(place[i]);
	}
	std::vector<uint16_t> light = afar != nullptr && all.index.size() / 3 >= WORTH_IT ? lighter(picture, all) : std::vector<uint16_t>();
	std::vector<uint32> order(all.vertices.size()), place(all.vertices.size());
	for (size_t i = 0; i < order.size(); ++i)
		order[i] = uint32(i);
	std::stable_sort(order.begin(), order.end(), [&](uint32 a, uint32 b) { return joints[a].joint < joints[b].joint; });
	std::vector<FamModel::Vertex> vertices;
	std::vector<uint16> sorted;
	std::vector<W3dFamBlendStruct> blends;
	float box[6] = { 1e9f, 1e9f, 1e9f, -1e9f, -1e9f, -1e9f };
	const auto onto = [&](FamModel::Vertex v, Int joint) {
		Matrix3D back;
		fresh->Get_Bone_Transform(joint).Get_Orthogonal_Inverse(back);
		hang(v, back, scale, size);
		return v;
	};
	for (size_t i = 0; i < order.size(); ++i)
	{
		place[order[i]] = uint32(i);
		const FamModel::Vertex &v = all.vertices[order[i]];
		const Hangs &h = joints[order[i]];
		for (Int k = 0; k < 3; ++k)
		{
			box[k] = std::min(box[k], v.position[k] * scale * size);
			box[k + 3] = std::max(box[k + 3], v.position[k] * scale * size);
		}
		sorted.push_back(h.joint);
		vertices.push_back(onto(v, h.joint));
		if (h.weight > 0.0f)
		{
			const FamModel::Vertex o = onto(v, h.other);
			blends.push_back({ uint32(i), h.other, h.weight, { o.position[0], o.position[1], o.position[2] }, { o.normal[0], o.normal[1], o.normal[2] } });
		}
	}
	all.vertices.swap(vertices);
	for (uint16_t &i : all.index)
		i = uint16_t(place[i]);
	writeMesh(w, container, picture, all, &sorted, box, &blends);
	if (light.empty())
		return FALSE;

	// The corners it still has, in the same order.
	std::vector<Int> kept(all.vertices.size(), -1);
	for (uint16_t &i : light)
		kept[i = uint16_t(place[i])] = 0;
	FamModel::Part few;
	few.name = afar;
	few.follows = nullptr;
	few.surface = FamModel::Skin;
	std::vector<uint16> fewSorted;
	for (size_t i = 0; i < kept.size(); ++i)
		if (kept[i] == 0)
		{
			kept[i] = Int(few.vertices.size());
			few.vertices.push_back(all.vertices[i]);
			fewSorted.push_back(sorted[i]);
		}
	for (const uint16_t i : light)
		few.index.push_back(uint16_t(kept[i]));
	std::vector<W3dFamBlendStruct> fewBlends;
	for (W3dFamBlendStruct blend : blends)
		if (kept[blend.Vertex] >= 0)
		{
			blend.Vertex = uint32(kept[blend.Vertex]);
			fewBlends.push_back(blend);
		}
	writeMesh(w, container, picture, few, &fewSorted, box, &fewBlends);
	return TRUE;
}

// The renderer counts the corners of a mesh's triangles in 16 bits, and writes past its buffers when
// there are more: a ruin of tens of thousands of triangles goes to it in pieces.
// GeneralsX @feature Jarrod Strachan 23/12/2026 Structures and skinned soldiers; meshes over the 16-bit index limit are split.
const size_t MOST_CORNERS = 60000; // (whole triangles)

FamModel::Part piece(const FamModel::Part &all, size_t first, const char *name)
{
	FamModel::Part part;
	part.name = name;
	part.bones = all.bones;
	part.follows = all.follows;
	part.surface = all.surface;
	std::vector<Int> place(all.vertices.size(), -1);
	for (size_t i = first; i < std::min(first + MOST_CORNERS, all.index.size()); ++i)
	{
		Int &at = place[all.index[i]];
		if (at < 0)
		{
			at = Int(part.vertices.size());
			part.vertices.push_back(all.vertices[all.index[i]]);
		}
		part.index.push_back(uint16_t(at));
	}
	return part;
}

// GeneralsX @bugfix Jarrod Strachan 25/12/2026 Models that are a single mesh never got ours: they have no joints and no parts to add to.
RenderObjClass *roomFor(RenderObjClass *robj)
{
	if (robj == nullptr || robj->Class_ID() != RenderObjClass::CLASSID_MESH)
		return robj;
	const Matrix3D place = robj->Get_Transform();
	RenderObjClass *one[1] = { robj };
	HLodClass *whole = NEW_REF(HLodClass, (robj->Get_Name(), one, 1));
	whole->Set_ObjectColor(robj->Get_ObjectColor());
	whole->Set_ObjectScale(robj->Get_ObjectScale());
	whole->Set_Transform(place);
	robj->Release_Ref(); // it is held by the whole now
	return whole;
}

// The corners of the box around a part, as it is or put in its place.
struct Extent
{
	Vector3 low = Vector3(1e30f, 1e30f, 1e30f), high = Vector3(-1e30f, -1e30f, -1e30f);

	Extent(MeshClass *mesh, const Matrix3D *place)
	{
		MeshModelClass *model = mesh->Peek_Model();
		for (Int v = 0; v < model->Get_Vertex_Count(); ++v)
		{
			Vector3 p = model->Get_Vertex_Array()[v];
			if (place != nullptr)
				Matrix3D::Transform_Vector(*place, Vector3(p), &p);
			low.Update_Min(p);
			high.Update_Max(p);
		}
	}
	Real from(const Extent &other) const { return (low - other.low).Length() + (high - other.high).Length(); }
};

// GeneralsX @bugfix Jarrod Strachan 25/12/2026 Where the joints of a model were when ours was drawn up for it: that takes our
// parts into their space. Ours is drawn up on one model and stands in for all its kind, and those for night, snow and ruin
// may rest otherwise: a building site's crane by night came apart, each piece as far off as its joint was from the day's.
std::vector<Matrix3D> homesOf(RenderObjClass *fresh, Int design, const char *modelName, Real scale)
{
	const HTreeClass *tree = fresh->Get_HTree();
	std::vector<Matrix3D> homes;
	for (Int i = 0; i < tree->Num_Pivots(); ++i)
		homes.push_back(fresh->Get_Bone_Transform(i));
	// (A soldier's skin and what is remade from the original itself fit the model at hand.)
	const char *first = FamModel::name(design);
	if (FamModel::isSoldier(design) || FamModel::isRemade(design) || _stricmp(first, modelName) == 0)
		return homes;
	RenderObjClass *model = W3DDisplay::m_assetManager->Create_Render_Obj(first, scale, 0);
	const HTreeClass *joints = model != nullptr && model->Class_ID() == RenderObjClass::CLASSID_HLOD ? model->Get_HTree() : nullptr;
	if (joints != nullptr)
	{
		model->Set_Transform(Matrix3D(true));
		// By how much the parts on each joint differ: where they are, and as they hang on it.
		std::vector<Real> place(homes.size(), 0.0f), shape(homes.size(), 0.0f);
		for (Int i = 0; i < fresh->Get_Num_Sub_Objects(); ++i)
		{
			RenderObjClass *sub = fresh->Get_Sub_Object(i);
			RenderObjClass *same = sub->Class_ID() == RenderObjClass::CLASSID_MESH ? model->Get_Sub_Object_By_Name(partName(sub)) : nullptr;
			if (same != nullptr && same->Class_ID() == RenderObjClass::CLASSID_MESH)
			{
				MeshClass *mine = static_cast<MeshClass *>(sub), *its = static_cast<MeshClass *>(same);
				const Int bone = fresh->Get_Sub_Object_Bone_Index(sub), other = model->Get_Sub_Object_Bone_Index(same);
				if (_stricmp(tree->Get_Bone_Name(bone), joints->Get_Bone_Name(other)) == 0)
				{
					place[bone] += Extent(mine, &fresh->Get_Bone_Transform(bone)).from(Extent(its, &model->Get_Bone_Transform(other)));
					shape[bone] += Extent(mine, nullptr).from(Extent(its, nullptr));
				}
			}
			REF_PTR_RELEASE(same);
			REF_PTR_RELEASE(sub);
		}
		Int moved = 0;
		for (Int i = 1; i < Int(homes.size()); ++i)
		{
			const Int other = joints->Get_Bone_Index(tree->Get_Bone_Name(i));
			// Not if the part is where it was and only the joint is elsewhere.
			if (other <= 0 || place[i] < shape[i])
				continue;
			moved += (homes[i].Get_Translation() - model->Get_Bone_Transform(other).Get_Translation()).Length() > scale;
			homes[i] = model->Get_Bone_Transform(other);
		}
		if (moved > 0)
			logLine("  %s: %d joints rest elsewhere than on %s\n", modelName, moved, first);
	}
	REF_PTR_RELEASE(model);
	return homes;
}

Bool make(Made &made, Int design, const char *modelName, Real scale, Int color, const FamModel::Look &look)
{
	const auto start = std::chrono::steady_clock::now();
	// A fresh one, at rest: the one on the map may be aiming somewhere.
	RenderObjClass *fresh = roomFor(W3DDisplay::m_assetManager->Create_Render_Obj(modelName, scale, 0));
	if (fresh == nullptr)
		return FALSE;
	const HTreeClass *tree = fresh->Get_HTree();
	if (fresh->Class_ID() != RenderObjClass::CLASSID_HLOD || tree == nullptr)
	{
		REF_PTR_RELEASE(fresh);
		return FALSE;
	}
	if (FamModel::isSoldier(design))
		addJoints(treeOf(fresh), scale);
	fresh->Set_Transform(Matrix3D(true));

	const std::vector<Matrix3D> homes = homesOf(fresh, design, modelName, scale);

	const Bool soldier = FamModel::isSoldier(design), whole = standsForAll(design);
	const Int picture = FamModel::pictureOf(design, look);
	std::set<std::string> originals, skins; // the parts ours can follow, and those of them that are skins
	Real run[2] = { 0.0f, 0.0f };
	for (Int i = 0; i < fresh->Get_Num_Sub_Objects(); ++i)
	{
		RenderObjClass *sub = fresh->Get_Sub_Object(i);
		if (MeshClass *mesh = bodyMesh(sub, whole))
		{
			const char *name = partName(mesh);
			originals.insert(name);
			if (soldier && mesh->Peek_Model()->Get_Flag(MeshGeometryClass::SKIN))
			{
				skins.insert(name);
				logSkin(fresh, mesh);
			}
			if (_strnicmp(name, "TREADS", 6) == 0)
				run[(name[6] == 'R' || name[6] == 'r') ? 1 : 0] = treadRun(mesh);
		}
		REF_PTR_RELEASE(sub);
	}
	std::vector<FamModel::Original> shapes;
	for (Int i = 0; FamModel::isRemade(design) && i < fresh->Get_Num_Sub_Objects(); ++i)
	{
		RenderObjClass *sub = fresh->Get_Sub_Object(i);
		MeshClass *mesh = bodyMesh(sub, whole);
		if (mesh != nullptr && !mesh->Peek_Model()->Get_Flag(MeshGeometryClass::SKIN))
		{
			MeshModelClass *model = mesh->Peek_Model();
			const Matrix3D &place = fresh->Get_Bone_Transform(fresh->Get_Sub_Object_Bone_Index(sub));
			FamModel::Original shape;
			shape.name = partName(mesh);
			for (Int v = 0; v < model->Get_Vertex_Count(); ++v)
			{
				Vector3 p;
				Matrix3D::Transform_Vector(place, model->Get_Vertex_Array()[v], &p);
				for (Int k = 0; k < 3; ++k)
					shape.position.push_back(p[k] / scale);
			}
			for (Int t = 0; t < model->Get_Polygon_Count(); ++t)
				for (Int k = 0; k < 3; ++k)
					shape.index.push_back(uint32_t(model->Get_Polygon_Array()[t][k]));
			shapes.push_back(std::move(shape));
		}
		REF_PTR_RELEASE(sub);
	}
	const Real most = std::max(fabsf(run[0]), fabsf(run[1]));

	const float team[3] = { ((color >> 16) & 255) / 255.0f, ((color >> 8) & 255) / 255.0f, (color & 255) / 255.0f };
	const float none[3] = { 0.8f, 0.76f, 0.64f }; // nobody's: bare armour
	std::vector<FamModel::Part> parts;
	FamModel::make(design, (color & 0xFFFFFF) ? team : none, look, (most > 0.0f ? std::clamp(most, 0.02f, 0.5f) : 0.262f) * scale, parts);
	if (FamModel::isRemade(design))
		FamModel::remake(shapes, parts);

	static Int s_next = 0;
	char container[W3D_NAME_LEN];
	snprintf(container, sizeof(container), "%s%d", PREFIX, s_next++);
	Writer w;
	size_t triangles = 0;
	std::string left;
	// GeneralsX @bugfix Jarrod Strachan 23/12/2026 The gunner on a technical is there only as long as the
	// game's own is, so all of him follows it. That left his skin without a triangle, which crashes the loader.
	const auto isFree = [](const FamModel::Part &part) { return part.follows == nullptr; };
	std::string body; // the skin the whole of him follows
	if (soldier && std::none_of(parts.begin(), parts.end(), isFree))
		for (FamModel::Part &part : parts)
			firstOf(part.follows, [&](const std::string &name) {
				if (skins.count(name) == 0 || (!body.empty() && name != body))
					return FALSE;
				body = name;
				part.follows = nullptr;
				return TRUE;
			});
	if (soldier && std::any_of(parts.begin(), parts.end(), isFree))
	{
		// A column of two dozen men is more than one mesh can hold: as many whole parts as fit go in each.
		std::vector<std::vector<const FamModel::Part *>> skin(1);
		size_t corners = 0;
		for (const FamModel::Part &part : parts)
		{
			if (!isFree(part))
				continue;
			if (corners + part.index.size() > MOST_CORNERS && !skin.back().empty())
			{
				skin.emplace_back();
				corners = 0;
			}
			corners += part.index.size();
			skin.back().push_back(&part);
		}
		for (size_t i = 0; i < skin.size(); ++i)
		{
			const std::string name = i == 0 ? "BODY" : "BODY" + std::to_string(i + 1);
			const Bool two = writeSkin(w, container, name.c_str(), skin.size() == 1 ? "AFAR" : nullptr, picture, skin[i], fresh, modelName, scale);
			made.meshes.push_back({ std::string(container) + "." + name, 0, body, FALSE, two ? MeshClass::FAM_NEAR : MeshClass::FAM_ALWAYS });
			if (two)
				made.meshes.push_back({ std::string(container) + ".AFAR", 0, body, FALSE, MeshClass::FAM_FAR });
		}
	}
	for (FamModel::Part &part : parts)
	{
		triangles += part.index.size() / 3;
		if (soldier && part.follows == nullptr)
			continue;
		Made::Mesh mesh;
		mesh.name = std::string(container) + "." + part.name;
		mesh.bone = 0;
		mesh.light = (part.surface == FamModel::Light && strncmp(part.name, "LIGHTS", 6) == 0);
		const auto there = [&](const std::string &name) { return originals.count(name) != 0; };
		const Bool onBone = firstOf(part.bones.c_str(), [&](const std::string &name) {
			mesh.bone = tree->Get_Bone_Index(name.c_str());
			if (mesh.bone > 0 && there(name))
				mesh.original = name;
			return mesh.bone > 0;
		});
		if (part.follows != nullptr && !firstOf(part.follows, [&](const std::string &name) { mesh.original = name; return there(name); }))
		{
			left += std::string(" ") + part.name; // this model never has it
			continue;
		}
		if (!onBone && !part.bones.empty())
			logLine("  %s: no bone %s in %s\n", part.name, part.bones.c_str(), modelName);
		// Into the space of the bone it hangs on.
		Matrix3D back;
		homes[mesh.bone].Get_Orthogonal_Inverse(back);
		const Int right = strncmp(part.name, "TREADSR", 7) == 0 ? 1 : 0;
		const Real way = run[right] != 0.0f ? run[right] : run[1 - right];
		for (FamModel::Vertex &v : part.vertices)
		{
			hang(v, back, scale, soldier ? figureSize(modelName) : 1.0f);
			if (part.surface == FamModel::Track && way < 0.0f)
				v.uv[0] = -v.uv[0];
		}
		for (size_t first = 0; first < part.index.size(); first += MOST_CORNERS)
		{
			if (part.index.size() <= MOST_CORNERS)
			{
				writeMesh(w, container, picture, part);
				made.meshes.push_back(mesh);
				break;
			}
			const std::string name = std::string(part.name) + std::to_string(first / MOST_CORNERS + 1);
			writeMesh(w, container, picture, piece(part, first, name.c_str()));
			Made::Mesh one = mesh;
			one.name = std::string(container) + "." + name;
			made.meshes.push_back(one);
		}
	}
	REF_PTR_RELEASE(fresh);
	RAMFileClass file(w.data.data(), int(w.data.size()));
	static_cast<WW3DAssetManager *>(W3DDisplay::m_assetManager)->WW3DAssetManager::Load_3D_Assets(file);
	Bool good = !made.meshes.empty();
	for (const Made::Mesh &m : made.meshes)
		good = good && W3DDisplay::m_assetManager->Render_Obj_Exists(m.name.c_str());
	logLine("%s (%s, scale %.2f, colour %06x): %s %s, %d parts, %d triangles, track %.3f %.3f, %.1f ms%s%s\n", modelName, FamModel::name(design), scale,
		(UnsignedInt)color & 0xFFFFFFu, good ? "ours takes its place," : "OURS DID NOT LOAD,", container, Int(made.meshes.size()), Int(triangles), run[0], run[1],
		std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count(), left.empty() ? "" : "; without", left.c_str());
	return good;
}
}

namespace FamModels
{

Bool enabled()
{
	const Bool on = TheGlobalData && TheGlobalData->isNewModels() && !TheGlobalData->m_headless;
	if (on)
		pictures();
	return on;
}

namespace
{
std::set<std::string> s_withoutOurs;
}

// GeneralsX @feature Jarrod Strachan 23/12/2026 Everything a match can show of ours is made ready on its
// loading screen, so that no model changes in front of the player.
namespace
{
// Made the first time it is asked for.
const Made &madeOf(Int design, const char *modelName, Real scale, Int color, const FamModel::Look &look)
{
	char key[256];
	snprintf(key, sizeof(key), "%s %.3f %06x", modelName, scale, (UnsignedInt)color & 0xFFFFFFu);
	Made &made = s_made[key];
	// The asset manager lets go of everything between maps.
	if (!made.tried || (made.good && !W3DDisplay::m_assetManager->Render_Obj_Exists(made.meshes.front().name.c_str())))
	{
		made = Made();
		made.tried = TRUE;
		made.good = make(made, design, modelName, scale, color, look);
	}
	return made;
}

std::set<Int> s_awaited;
// GeneralsX @performance Jarrod Strachan 25/12/2026 A soldier takes some 40 ms to make, with his lighter copy: the first of
// each kind would hold up the match for as long.
struct Recruit
{
	std::string model;
	Real scale;
	Int color;
	bool operator<(const Recruit &o) const { return std::tie(model, scale, color) < std::tie(o.model, o.scale, o.color); }
};
std::set<Recruit> s_recruits;
std::chrono::steady_clock::time_point s_since;

// The pictures of all models a thing can be drawn with; and the soldiers among them.
void picturesOf(const ThingTemplate *thing, std::set<Int> &needed, std::set<std::string> *soldiers = nullptr)
{
	const Bool snow = (TheGlobalData->m_weather == WEATHER_SNOWY);
	const auto add = [&](const ModelConditionInfo &state) {
		FamModel::Look look;
		const Int design = state.m_modelName.isEmpty() ? -1 : FamModel::find(state.m_modelName.str(), look);
		if (design >= 0 && (snow || !look.snow))
		{
			needed.insert(FamModel::pictureOf(design, look));
			for (const Int shared : sharedBy(design))
				needed.insert(shared);
			if (soldiers != nullptr && FamModel::isSoldier(design))
				soldiers->insert(state.m_modelName.str());
		}
	};
	const ModuleInfo &draw = thing->getDrawModuleInfo();
	for (Int m = 0; m < draw.getCount(); ++m)
	{
		const ModuleData *data = draw.getNthData(m);
		const W3DModelDrawModuleData *model = data ? data->getAsW3DModelDrawModuleData() : nullptr;
		if (model == nullptr)
			continue;
		for (const ModelConditionInfo &state : model->m_conditionStates)
			add(state);
		for (const auto &change : model->m_transitionMap)
			add(change.second);
	}
}

// A player's side, and for a general the one he belongs to, whose things he has as well.
void sidesOf(const std::string &side, std::set<std::string> &sides)
{
	if (side.empty())
		return;
	sides.insert(side);
	for (const char *whole : { "America", "China", "GLA" })
		if (side.compare(0, strlen(whole), whole) == 0 || side.compare(0, 4, "Boss") == 0)
			sides.insert(whole);
}
}

UnsignedInt prepareMatch()
{
	s_awaited.clear();
	if (!enabled() || TheThingFactory == nullptr || ThePlayerList == nullptr)
		return 0;
	s_since = std::chrono::steady_clock::now();
	// What its players can have, what the map lists, and what stands on it already.
	std::set<std::string> sides;
	for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
		if (const Player *player = ThePlayerList->getNthPlayer(i))
			sidesOf(player->getSide().str(), sides);
	std::set<Int> needed = { FamModel::kLattice, FamModel::kTracks }, neutral;
	s_recruits.clear();
	const Bool night = TheGlobalData->m_timeOfDay == TIME_OF_DAY_NIGHT;
	for (const ThingTemplate *t = TheThingFactory->firstTemplate(); t != nullptr; t = t->friend_getNextTemplate())
	{
		if (sides.count(t->getDefaultOwningSide().str()) == 0)
			continue;
		// GeneralsX @performance Jarrod Strachan 26/12/2026 Of the houses that belong to nobody, only those on this map: no one
		// builds them, and those of all the other maps were hundreds of pictures, for a first match to wait for and every
		// one to hold in the graphics card's memory. The rest of it (cars, crates, people) a map may bring in later.
		const Bool nobodys = t->getDefaultOwningSide() == "Civilian";
		if (nobodys && t->isKindOf(KINDOF_STRUCTURE))
			continue;
		std::set<std::string> soldiers;
		picturesOf(t, nobodys ? neutral : needed, &soldiers);
		if (soldiers.empty() || !t->isKindOf(KINDOF_INFANTRY))
			continue;
		for (Int i = 0; i < ThePlayerList->getPlayerCount(); ++i)
		{
			const Player *player = ThePlayerList->getNthPlayer(i);
			std::set<std::string> his;
			sidesOf(player ? player->getSide().str() : "", his);
			if (his.count(t->getDefaultOwningSide().str()) != 0)
				for (const std::string &model : soldiers)
					s_recruits.insert({ model, t->getAssetScale(), Int(night ? player->getPlayerNightColor() : player->getPlayerColor()) });
		}
	}
	std::set<const ThingTemplate *> there;
	for (const MapObject *o = MapObject::getFirstMapObject(); o != nullptr; o = o->getNext())
		there.insert(o->getThingTemplate());
	for (Drawable *d = TheGameClient ? TheGameClient->firstDrawable() : nullptr; d != nullptr; d = d->getNextDrawable())
		there.insert(d->getTemplate());
	for (const ThingTemplate *t : there)
		if (t != nullptr)
			picturesOf(t, needed);

	// What may turn up later is read now as well if it is there; if not, it is made while the match is on.
	std::vector<Int> soon;
	for (const Int picture : neutral)
		if (needed.count(picture) == 0)
		{
			if (s_textures.count(picture) != 0 || pictures().isMade(picture))
				needed.insert(picture);
			else
				soon.push_back(picture);
		}
	pictures().startMatch(needed, soon);

	// Those of the last match that this one has no use for make room; those that found none are tried again.
	for (auto it = s_textures.begin(); it != s_textures.end();)
		if (it->second.texture == nullptr || needed.count(it->first) == 0)
		{
			REF_PTR_RELEASE(it->second.texture);
			it = s_textures.erase(it);
		}
		else
			++it;
	std::set<Int> all = needed;
	all.insert(soon.begin(), soon.end());
	uint64_t bytes = 0;
	mostNow() = mostFor(all, bytes);
	logLine("up to %u pixels: %.2f GB, of %.2f GB there may be; the graphics card has %.2f GB\n", mostNow(),
		double(bytes) / 1e9, double(GeneralsX::Graphics::surfaceMemoryShare()) / 1e9, double(GeneralsX::Graphics::graphicsMemory()) / 1e9);
	pictures().hurry();
	for (const Int picture : needed)
		if (provideTexture(picture, TRUE) == LATER)
			s_awaited.insert(picture);
	std::string names;
	for (const std::string &side : sides)
		names += (names.empty() ? "" : ", ") + side;
	logLine("match of %s: %d pictures, %d to be read or made; %d may follow later; %d soldiers\n", names.c_str(), Int(needed.size()), Int(s_awaited.size()), Int(soon.size()), Int(s_recruits.size()));
	FamMenu::prepareMatch();
	return UnsignedInt(s_awaited.size() + s_recruits.size());
}

void setPlaying(Bool playing)
{
	if (enabled())
		pictures().setPlaying(playing);
}

UnsignedInt matchLeft()
{
	const Bool any = !s_awaited.empty() || !s_recruits.empty();
	if (any)
		pictures().hurry();
	const auto start = std::chrono::steady_clock::now();
	const auto early = [start]() { return std::chrono::steady_clock::now() - start < std::chrono::milliseconds(50); };
	for (auto it = s_awaited.begin(); it != s_awaited.end() && early();)
		it = provideTexture(*it, TRUE) == LATER ? std::next(it) : s_awaited.erase(it);
	while (s_awaited.empty() && !s_recruits.empty() && early()) // (a mesh looks for its picture as it is loaded)
	{
		const Recruit one = *s_recruits.begin();
		s_recruits.erase(s_recruits.begin());
		FamModel::Look look;
		const Int design = FamModel::find(one.model.c_str(), look);
		if (design >= 0)
			madeOf(design, one.model.c_str(), one.scale, one.color, look);
	}
	if (any && s_awaited.empty() && s_recruits.empty())
		logLine("match ready after %.1f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - s_since).count());
	return UnsignedInt(s_awaited.size() + s_recruits.size());
}

Bool sitFor(const char *modelName, const std::vector<std::pair<std::string, Bool>> &hidden, const std::string &idle, FamModel::Sitting &out)
{
	out.design = FamModel::find(modelName, out.look);
	if (out.design < 0)
		return FALSE;
	RenderObjClass *fresh = roomFor(W3DDisplay::m_assetManager->Create_Render_Obj(modelName, 1.0f, 0));
	if (fresh == nullptr)
		return FALSE;
	if (fresh->Class_ID() != RenderObjClass::CLASSID_HLOD || fresh->Get_HTree() == nullptr)
	{
		REF_PTR_RELEASE(fresh);
		return FALSE;
	}
	const Bool soldier = FamModel::isSoldier(out.design), whole = standsForAll(out.design);
	if (soldier)
		addJoints(treeOf(fresh), 1.0f);
	fresh->Set_Transform(Matrix3D(true));
	const HTreeClass *tree = fresh->Get_HTree();
	const Int bones = tree->Num_Pivots(), subs = fresh->Get_Num_Sub_Objects();
	std::vector<Matrix3D> rest(bones);
	for (Int i = 0; i < bones; ++i)
		rest[i] = fresh->Get_Bone_Transform(i);

	// Hidden and shown as W3DModelDraw does it: with a part goes all that hangs on it.
	for (const auto &[name, hide] : hidden)
	{
		RenderObjClass *part = fresh->Get_Sub_Object_By_Name(name.c_str());
		if (part == nullptr)
			continue;
		part->Set_Hidden(hide);
		const Int bone = fresh->Get_Sub_Object_Bone_Index(part);
		REF_PTR_RELEASE(part);
		for (Int i = 0; i < subs; ++i)
		{
			RenderObjClass *sub = fresh->Get_Sub_Object(i);
			for (Int at = fresh->Get_Sub_Object_Bone_Index(sub); at != 0;)
			{
				at = tree->Get_Parent_Index(at);
				if (at == bone)
				{
					sub->Set_Hidden(hide);
					break;
				}
			}
			REF_PTR_RELEASE(sub);
		}
	}
	std::map<std::string, Int> originals;
	for (Int i = 0; i < subs; ++i)
	{
		RenderObjClass *sub = fresh->Get_Sub_Object(i);
		if (MeshClass *mesh = bodyMesh(sub, whole))
			if (originals.emplace(partName(mesh), i).second)
				out.originals.push_back({ partName(mesh), mesh->Is_Hidden() == 0 });
		REF_PTR_RELEASE(sub);
	}

	Bool good = TRUE;
	if (soldier)
	{
		// As he stands about, his rifle in both hands if he has one.
		HAnimClass *stands = idle.empty() ? nullptr : W3DDisplay::m_assetManager->Get_HAnim(idle.c_str());
		good = stands != nullptr;
		if (stands != nullptr)
			fresh->Set_Animation(stands, 0.0f, RenderObjClass::ANIM_MODE_MANUAL);
		REF_PTR_RELEASE(stands);
		givePose(fresh, modelName, originals);
		SoldierPose *pose = poseOf(fresh);
		pose->on = TRUE;
		stand(fresh, FamFigure::Orders());
		good = good || pose->figure != nullptr;
		fresh->Set_Transform(Matrix3D(true));
		for (Int i = 1; i < bones; ++i)
		{
			Matrix3D back, move;
			rest[i].Get_Orthogonal_Inverse(back);
			for (Int r = 0; r < 3; ++r)
				back[r] = back[r] * figureSize(modelName); // see hang()
			Matrix3D::Multiply(fresh->Get_Bone_Transform(i), back, &move);
			FamModel::Sitting::Joint joint;
			joint.name = tree->Get_Bone_Name(i);
			for (Int r = 0; r < 3; ++r)
				for (Int c = 0; c < 4; ++c)
					joint.move[r * 4 + c] = move[r][c];
			if (joint.name.size() > 5 && joint.name.compare(joint.name.size() - 5, 5, " HEAD") == 0)
				out.head = joint.name;
			out.joints.push_back(joint);
		}
	}
	REF_PTR_RELEASE(fresh);
	return good;
}

RenderObjClass *withRoom(RenderObjClass *robj, const char *modelName)
{
	FamModel::Look look;
	return modelName != nullptr && FamModel::find(modelName, look) >= 0 ? roomFor(robj) : robj;
}

Attached attach(RenderObjClass *robj, const char *modelName, Real scale, Int color, Links &links)
{
	links = Links();
	FamModel::Look look;
	const Int design = modelName ? FamModel::find(modelName, look) : -1;
	if (robj != nullptr && design < 0 && modelName != nullptr && modelName[0] != '\0')
	{
		std::string name = modelName;
		for (char &c : name)
			c = char(tolower((unsigned char)c));
		if (s_withoutOurs.insert(name).second)
		{
			logLine("%s: the game's own, none of ours\n", name.c_str());
			FamStudy::want(name);
		}
	}
	if (robj == nullptr || design < 0)
		return NONE;
	if (robj->Class_ID() != RenderObjClass::CLASSID_HLOD || robj->Get_HTree() == nullptr)
	{
		if (s_withoutOurs.insert(modelName).second)
			logLine("%s: there is one of ours, but nothing to hang it on (kind %d)\n", modelName, robj->Class_ID());
		return NONE;
	}
	links.whole = standsForAll(design);
	links.dark = look.dark;
	std::vector<Int> pictures = sharedBy(design);
	pictures.push_back(FamModel::pictureOf(design, look));
	for (const Int needed : pictures)
	{
		const Attached there = provideTexture(needed);
		if (there != ATTACHED)
			return there;
	}

	const Made &made = madeOf(design, modelName, scale, color, look);
	if (!made.good)
		return NONE;

	std::map<std::string, Int> originals;
	for (Int i = 0; i < robj->Get_Num_Sub_Objects(); ++i)
	{
		RenderObjClass *sub = robj->Get_Sub_Object(i);
		if (MeshClass *mesh = bodyMesh(sub, links.whole))
			originals.emplace(partName(mesh), i);
		REF_PTR_RELEASE(sub);
	}
	HLodClass *hlod = static_cast<HLodClass *>(robj);
	if (FamModel::isSoldier(design))
	{
		addJoints(treeOf(robj), scale);
		givePose(robj, modelName, originals);
	}
	// Hanging a part on it makes its collision type again out of its parts', which drops the one the
	// game gave the whole of it: what kinds of click it takes.
	const Int clicks = robj->Get_Collision_Type();
	for (const Made::Mesh &m : made.meshes)
	{
		RenderObjClass *mesh = W3DDisplay::m_assetManager->Create_Render_Obj(m.name.c_str());
		if (mesh == nullptr)
			continue;
		if (mesh->Class_ID() == RenderObjClass::CLASSID_MESH)
			static_cast<MeshClass *>(mesh)->Fam_Set_Range(m.range);
		hlod->Add_Sub_Object_To_Bone(mesh, m.bone);
		const auto original = originals.find(m.original);
		for (Int i = robj->Get_Num_Sub_Objects(); (original != originals.end() || m.light) && i-- > 0;)
		{
			RenderObjClass *sub = robj->Get_Sub_Object(i);
			const Bool found = (sub == mesh);
			REF_PTR_RELEASE(sub);
			if (found)
			{
				if (m.light)
					links.lights.push_back(i);
				else
					links.pairs.push_back({ i, original->second });
				break;
			}
		}
		REF_PTR_RELEASE(mesh);
	}
	robj->Set_Collision_Type(clicks);
	for (Int i = 0; i < robj->Get_Num_Sub_Objects(); ++i)
	{
		RenderObjClass *sub = robj->Get_Sub_Object(i);
		if (sub != nullptr && _strnicmp(sub->Get_Name(), PREFIX, strlen(PREFIX)) == 0)
		{
			const std::string part = partName(sub);
			if (part == "NETUP")
				links.manned.push_back(i);
			else if (part == "NETDOWN")
				links.deserted.push_back(i);
		}
		REF_PTR_RELEASE(sub);
	}
	return ATTACHED;
}

void show(RenderObjClass *robj, Bool ours, const Links &links)
{
	for (Int i = 0; robj != nullptr && i < robj->Get_Num_Sub_Objects(); ++i)
	{
		RenderObjClass *sub = robj->Get_Sub_Object(i);
		if (sub != nullptr && sub->Class_ID() == RenderObjClass::CLASSID_MESH)
		{
			if (_strnicmp(sub->Get_Name(), PREFIX, strlen(PREFIX)) == 0)
				sub->Set_Hidden(!ours);
			else if (MeshClass *mesh = bodyMesh(sub, links.whole))
				mesh->Fam_Set_Stood_In_For(ours != FALSE);
		}
		REF_PTR_RELEASE(sub);
	}
	if (SoldierPose *pose = poseOf(robj))
		pose->on = ours;
	if (ours)
	{
		follow(robj, links);
		crew(robj, links, TRUE);
	}
}

void crew(RenderObjClass *robj, const Links &links, Bool alive)
{
	const auto set = [robj](const std::vector<Int> &parts, Bool seen) {
		for (const Int i : parts)
		{
			RenderObjClass *part = robj->Get_Sub_Object(i);
			if (part != nullptr && (part->Is_Hidden() != 0) == (seen != FALSE))
				part->Set_Hidden(!seen);
			REF_PTR_RELEASE(part);
		}
	};
	set(links.manned, alive);
	set(links.deserted, !alive || links.manned.empty()); // it is down for good
}

void stand(RenderObjClass *robj, const FamFigure::Orders &orders)
{
	SoldierPose *pose = poseOf(robj);
	if (pose == nullptr)
		return;
	pose->hung = (orders.act == FamFigure::HANG);
	if (!pose->figure || !SoldierPose::animated())
		return;
	FamFigure::Orders now = orders;
	const auto anySeen = [robj](const std::vector<Int> &parts) {
		return std::any_of(parts.begin(), parts.end(), [robj](Int i) {
			RenderObjClass *part = robj->Get_Sub_Object(i);
			const Bool seen = part != nullptr && part->Is_Hidden() == 0;
			REF_PTR_RELEASE(part);
			return seen;
		});
	};
	now.armed = pose->weapon.empty() || anySeen(pose->weapon);
	now.throws = anySeen(pose->thrown);
	now.sweeps = anySeen(pose->finder);
	pose->figure->step(now);
}

Unposed::Unposed(RenderObjClass *robj) : m_robj(robj)
{
	if (HTreeClass *tree = robj ? treeOf(robj) : nullptr)
		tree->Fam_Hold_Pose(true);
}
Unposed::~Unposed()
{
	if (HTreeClass *tree = m_robj ? treeOf(m_robj) : nullptr)
		tree->Fam_Hold_Pose(false);
}

Bool isPerson(RenderObjClass *robj)
{
	const SoldierPose *pose = poseOf(robj);
	return pose != nullptr && pose->on && pose->figure && SoldierPose::animated();
}

std::unique_ptr<FamFigure::Figure> motionOf(RenderObjClass *robj)
{
	const SoldierPose *pose = poseOf(robj);
	return pose != nullptr && pose->on && pose->figure && pose->figure->driven() ? std::unique_ptr<FamFigure::Figure>(new FamFigure::Figure(*pose->figure)) : nullptr;
}

void goOn(RenderObjClass *robj, const FamFigure::Figure &before)
{
	const SoldierPose *pose = poseOf(robj);
	if (pose != nullptr && pose->figure)
		pose->figure->follow(before);
}

void follow(RenderObjClass *robj, const Links &links)
{
	const Bool lit = links.dark || FamNight::darkness() > 0.35f;
	for (const Int i : links.lights)
	{
		RenderObjClass *light = robj->Get_Sub_Object(i);
		if (light != nullptr && (light->Is_Hidden() != 0) == (lit != FALSE))
			light->Set_Hidden(!lit);
		REF_PTR_RELEASE(light);
	}
	for (const Link &link : links.pairs)
	{
		RenderObjClass *ours = robj->Get_Sub_Object(link.ours), *original = robj->Get_Sub_Object(link.original);
		if (ours != nullptr && original != nullptr && (ours->Is_Hidden() != 0) != (original->Is_Hidden() != 0))
			ours->Set_Hidden(original->Is_Hidden());
		REF_PTR_RELEASE(ours);
		REF_PTR_RELEASE(original);
	}
}

Bool standingOf(RenderObjClass *robj, const char *modelName, Real scale, Int color, Standing &out)
{
	FamModel::Look look;
	const Int design = modelName ? FamModel::find(modelName, look) : -1;
	if (robj == nullptr || design < 0 || FamModel::isSoldier(design) || FamModel::isTree(design) || look.wear == FamModel::Burnt || look.wear == FamModel::Razed)
		return FALSE;
	out = Standing();
	Bool ours = FALSE;
	for (Int i = 0; i < robj->Get_Num_Sub_Objects(); ++i)
	{
		RenderObjClass *sub = robj->Get_Sub_Object(i);
		if (sub != nullptr && _strnicmp(sub->Get_Name(), PREFIX, strlen(PREFIX)) == 0)
		{
			ours = TRUE;
			if (sub->Is_Hidden())
				out.unseen.insert(partName(sub));
		}
		REF_PTR_RELEASE(sub);
	}
	const HTreeClass *tree = robj->Get_HTree();
	if (!ours || tree == nullptr)
		return FALSE;
	out.model = modelName;
	out.scale = scale;
	out.color = color;
	out.place = robj->Get_Transform();
	for (Int i = 0; i < tree->Num_Pivots(); ++i)
		out.joints.push_back(robj->Get_Bone_Transform(i));
	return TRUE;
}

namespace
{
// Written in the background: one file for the loader for each piece.
struct Written
{
	std::vector<char> data;
	std::vector<Shard::Mesh> meshes;
	std::string bones;
	Vector3 middle, half;
};
struct Broken
{
	std::future<std::vector<Written>> coming;
	std::vector<Written> written;
	size_t loaded = 0;
	Bool ready = FALSE;
	std::string model;
	Real scale = 1.0f;
	std::vector<Shard> shards;
};
std::map<std::string, Broken> s_broken;

std::vector<Written> writeShards(Int design, FamModel::Look look, Real scale, Int color, std::string container)
{
	const float team[3] = { ((color >> 16) & 255) / 255.0f, ((color >> 8) & 255) / 255.0f, (color & 255) / 255.0f };
	const float none[3] = { 0.8f, 0.76f, 0.64f };
	std::vector<FamModel::Piece> pieces;
	FamModel::breakUp(design, (color & 0xFFFFFF) ? team : none, look, pieces);
	std::vector<Written> all;
	for (FamModel::Piece &piece : pieces)
	{
		Written one;
		Writer w;
		for (FamModel::Part &part : piece.parts)
		{
			for (FamModel::Vertex &v : part.vertices)
				for (Int k = 0; k < 3; ++k)
					v.position[k] = (v.position[k] - piece.middle[k]) * scale;
			const std::string name = "P" + std::to_string(all.size()) + "_" + std::to_string(one.meshes.size());
			one.meshes.push_back({ container + "." + name, part.name });
			if (one.bones.empty())
				one.bones = part.bones;
			part.name = name.c_str();
			writeMesh(w, container.c_str(), FamModel::pictureOf(design, look), part);
		}
		one.data = std::move(w.data);
		one.middle.Set(piece.middle[0] * scale, piece.middle[1] * scale, piece.middle[2] * scale);
		one.half.Set(piece.half[0] * scale, piece.half[1] * scale, piece.half[2] * scale);
		all.push_back(std::move(one));
	}
	return all;
}
}

const std::vector<Shard> *shardsOf(const std::string &model, Real scale, Int color)
{
	char key[256];
	snprintf(key, sizeof(key), "%s %.3f %06x", model.c_str(), scale, (UnsignedInt)color & 0xFFFFFFu);
	const auto [found, fresh] = s_broken.try_emplace(key);
	Broken &b = found->second;
	if (fresh)
	{
		FamModel::Look look;
		const Int design = FamModel::find(model.c_str(), look);
		if (design < 0)
		{
			b.ready = TRUE;
			return &b.shards;
		}
		static Int s_next = 0;
		b.model = model;
		b.scale = scale;
		b.coming = std::async(std::launch::async, writeShards, design, look, scale, color, "FMB" + std::to_string(s_next++));
	}
	return b.ready ? &b.shards : nullptr;
}

void loadShards(Real milliseconds)
{
	const auto start = std::chrono::steady_clock::now();
	const auto spent = [&] { return std::chrono::duration<Real, std::milli>(std::chrono::steady_clock::now() - start).count(); };
	for (auto &[key, b] : s_broken)
	{
		if (b.ready)
			continue;
		if (b.coming.valid())
		{
			if (b.coming.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
				continue;
			try
			{
				b.written = b.coming.get();
			}
			catch (const std::exception &e)
			{
				logLine("%s does not come apart: %s\n", key.c_str(), e.what());
				b.written.clear();
			}
			// Where the joints are on one at rest.
			RenderObjClass *fresh = W3DDisplay::m_assetManager->Create_Render_Obj(b.model.c_str(), b.scale, 0);
			if (fresh != nullptr)
				fresh->Set_Transform(Matrix3D(true));
			const HTreeClass *tree = fresh ? fresh->Get_HTree() : nullptr;
			FamModel::Look look;
			const std::vector<Matrix3D> homes = tree ? homesOf(fresh, FamModel::find(b.model.c_str(), look), b.model.c_str(), b.scale) : std::vector<Matrix3D>();
			for (const Written &one : b.written)
			{
				Shard shard;
				shard.half = one.half;
				shard.onModel = one.middle;
				shard.joint = tree ? jointOf(tree, one.bones) : 0;
				shard.onJoint = Matrix3D(one.middle);
				if (shard.joint > 0)
				{
					Matrix3D back;
					homes[shard.joint].Get_Orthogonal_Inverse(back);
					Matrix3D::Multiply(back, Matrix3D(one.middle), &shard.onJoint);
				}
				b.shards.push_back(shard);
			}
			REF_PTR_RELEASE(fresh);
		}
		for (; b.loaded < b.written.size(); ++b.loaded)
		{
			if (spent() > milliseconds)
				return;
			Written &one = b.written[b.loaded];
			RAMFileClass file(one.data.data(), int(one.data.size()));
			static_cast<WW3DAssetManager *>(W3DDisplay::m_assetManager)->WW3DAssetManager::Load_3D_Assets(file);
			for (const Shard::Mesh &mesh : one.meshes)
				if (W3DDisplay::m_assetManager->Render_Obj_Exists(mesh.name.c_str()))
					b.shards[b.loaded].meshes.push_back(mesh);
		}
		b.written.clear();
		b.ready = TRUE;
		logLine("%s comes apart in %d pieces\n", key.c_str(), Int(b.shards.size()));
	}
}

void forgetShards()
{
	s_broken.clear();
}

Bool isShown(RenderObjClass *sub)
{
	if (sub == nullptr || sub->Class_ID() != RenderObjClass::CLASSID_MESH)
		return TRUE;
	if (_strnicmp(sub->Get_Name(), PREFIX, strlen(PREFIX)) == 0)
		return !sub->Is_Hidden();
	return !static_cast<MeshClass *>(sub)->Fam_Is_Stood_In_For();
}

}
