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

// FILE: FamModelsTrees.cpp /////////////////////////////////////////////////////////////////
// Fire & Manoeuvre: the trees that stand as things of their own, whole and burnt: palms, a dogwood, a
// birch full of birds. Those in woods are made in FamLeaves.cpp; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: trees.
#include "FamModelBuilder.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
using TreeKind = FamLeaves::Kind;
using Measures = FamLeaves::Measures;

// A few stones and lumps of earth round the foot of the trunk.
void foot(Builder &b, const char *joint, V3 at, float r, Tint earth)
{
	b.metre = 0.3f;
	b.on("FOOT", joint, joint);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.05f * static_cast<float>(i) + 0.3f * static_cast<float>(i % 2), far = r * (1.0f + 0.35f * static_cast<float>(i % 3)), size = r * (0.42f - 0.06f * static_cast<float>(i % 3));
		b.use(i % 2 ? Tint{ 0.44f, 0.42f, 0.38f, 0.9f } : earth);
		b.aim(at + V3{ far * std::cos(a), far * std::sin(a), 0.0f }, 0.0f, 57.0f * a);
		b.plate({ { -size, -size * 0.7f }, { size * 0.6f, -size * 0.9f }, { size * 1.1f, size * 0.2f }, { size * 0.3f, size * 0.9f }, { -size * 0.8f, size * 0.6f } }, -0.2f, size * 0.7f, 0.0f, size * 0.35f);
	}
	b.level();
}
const Tint kSoil = { 0.34f, 0.28f, 0.20f, 0.95f }, kAsh = { 0.12f, 0.11f, 0.10f, 0.95f };

void dogwood(Builder &b)
{
	foot(b, "OBJECT04", { 0.4f, 0.0f, 0.0f }, 1.3f, kSoil);
	b.on("TREE", "OBJECT04", "OBJECT04", Leaves);
	b.tree(TreeKind::Dogwood, Measures{ { 0.6f, 0.0f, 17.8f }, { 12.4f, 12.2f, 12.6f }, { 0.4f, 0.0f, 0.0f }, { 88, 96, 36 }, { 150, 138, 118 } }, 0.8f);
}
void burntDogwood(Builder &b)
{
	foot(b, "OBJECT04", { 0.4f, 0.0f, 0.0f }, 1.3f, kAsh);
	b.on("TREE", "OBJECT04", "OBJECT04", Leaves);
	b.tree(TreeKind::Bare, Measures{ { 0.6f, 0.0f, 18.0f }, { 12.0f, 11.8f, 11.0f }, { 0.4f, 0.0f, 0.0f }, { 40, 35, 31 }, { 38, 34, 31 } }, 0.6f);
}
void palm(Builder &b)
{
	foot(b, "TREE", { 0.1f, 0.0f, 0.0f }, 1.2f, kSoil);
	b.on("PALM", "TREE", "TREE", Leaves);
	b.tree(TreeKind::Palm, Measures{ { -3.9f, 0.3f, 52.8f }, { 13.6f, 13.2f, 9.0f }, { 0.1f, 0.0f, 0.0f }, { 84, 106, 46 }, { 142, 122, 94 } });
}
void burntPalm(Builder &b)
{
	foot(b, "TREE", { 0.1f, 0.0f, 0.0f }, 1.2f, kAsh);
	b.on("PALM", "TREE", "TREE", Leaves);
	b.tree(TreeKind::Palm, Measures{ { -3.9f, 0.3f, 50.0f }, { 11.0f, 11.0f, 7.0f }, { 0.1f, 0.0f, 0.0f }, { 44, 38, 32 }, { 46, 41, 36 }, false, true });
}
void fanPalm(Builder &b)
{
	foot(b, "TREE", { -0.4f, 0.0f, 0.0f }, 1.2f, kSoil);
	b.on("PALM", "TREE", "TREE", Leaves);
	b.tree(TreeKind::Palm, Measures{ { -3.5f, 0.2f, 41.0f }, { 10.8f, 10.5f, 7.6f }, { -0.4f, 0.0f, 0.0f }, { 100, 110, 46 }, { 138, 118, 90 }, true });
}
void burntFanPalm(Builder &b)
{
	foot(b, "TREE", { -0.4f, 0.0f, 0.0f }, 1.2f, kAsh);
	b.on("PALM", "TREE", "TREE", Leaves);
	b.tree(TreeKind::Palm, Measures{ { -3.4f, 0.2f, 38.0f }, { 9.0f, 9.0f, 6.0f }, { -0.4f, 0.0f, 0.0f }, { 44, 38, 32 }, { 46, 41, 36 }, false, true });
}

// A starling about to fly from an autumn birch: upright, its wings folded along its sides. The
// animation spreads them, so each wing is three pieces on their own joints.
struct Bird { const char *parts[8]; const char *joints[8]; V3 at; };
void birds(Builder &b)
{
	foot(b, "OBJECT17", { -1.6f, -0.4f, 0.0f }, 1.7f, kSoil);
	b.on("TREE", "OBJECT17", "OBJECT17", Leaves);
	b.tree(TreeKind::Birch, Measures{ { -1.7f, -0.4f, 23.6f }, { 15.4f, 16.0f, 16.4f }, { -1.6f, -0.4f, 0.0f }, { 138, 86, 36 }, { 196, 186, 170 } }, 1.0f);
	// Body, head, and of either wing the near, middle and outer piece; and the middle of the body.
	static const Bird all[] = {
		{ { "BIRD1", "HEAD1", "ARMR1", "MIDR1", "TIPR1", "ARML1", "MIDL1", "TIPL1" }, { "RBODY", "RHEAD", "WARMPT2", "WMID2", "WTIP2", "WARMPIT1", "WMIS1", "WTIP1" }, { 1.72f, 7.6f, 26.0f } },
		{ { "BIRD2", "HEAD2", "ARMR2", "MIDR2", "TIPR2", "ARML2", "MIDL2", "TIPL2" }, { "RBODY01", "RHEAD01", "WARMPT03", "WMID03", "WTIP03", "WARMPIT02", "WMIS02", "WTIP04" }, { 8.22f, -1.1f, 20.9f } },
		{ { "BIRD3", "HEAD3", "ARMR3", "MIDR3", "TIPR3", "ARML3", "MIDL3", "TIPL3" }, { "RBODY02", "RHEAD02", "WARMPT04", "WMID04", "WTIP05", "WARMPIT03", "WMIS03", "WTIP06" }, { 6.88f, 7.5f, 32.8f } },
		{ { "BIRD4", "HEAD4", "ARMR4", "MIDR4", "TIPR4", "ARML4", "MIDL4", "TIPL4" }, { "RBODY05", "RHEAD05", "WARMPT07", "WMID07", "WTIP11", "WARMPIT06", "WMIS06", "WTIP12" }, { -8.38f, 5.5f, 29.4f } },
		{ { "BIRD5", "HEAD5", "ARMR5", "MIDR5", "TIPR5", "ARML5", "MIDL5", "TIPL5" }, { "RBODY06", "RHEAD06", "WARMPT08", "WMID08", "WTIP14", "WARMPIT07", "WMIS07", "WMIS07" }, { -5.55f, 7.4f, 19.0f } },
	};
	const Tint feather = { 0.10f, 0.10f, 0.12f, 0.45f }, wing = { 0.16f, 0.14f, 0.13f, 0.6f }, beak = { 0.72f, 0.56f, 0.18f, 0.5f };
	for (const Bird &bird : all)
	{
		const V3 m = bird.at;
		b.on(bird.parts[0], bird.joints[0], bird.joints[0]);
		b.use(feather);
		b.turned(m + V3{ 0.0f, -0.75f, -1.15f }, m + V3{ 0.0f, 0.75f, 1.05f }, { { 0.0f, 0.12f }, { 0.3f, 0.36f }, { 0.65f, 0.44f }, { 1.0f, 0.22f } }, 8);
		b.turned(m + V3{ 0.0f, -0.65f, -1.0f }, m + V3{ 0.0f, -1.05f, -1.7f }, { { 0.0f, 0.16f }, { 1.0f, 0.22f } }, 4);
		b.on(bird.parts[1], bird.joints[1], bird.joints[1]);
		b.use(feather);
		b.turned(m + V3{ 0.0f, 0.6f, 0.95f }, m + V3{ 0.0f, 1.15f, 1.35f }, { { 0.0f, 0.18f }, { 0.4f, 0.29f }, { 0.8f, 0.24f }, { 1.0f, 0.08f } }, 7);
		b.use(beak);
		b.turned(m + V3{ 0.0f, 1.12f, 1.33f }, m + V3{ 0.0f, 1.5f, 1.45f }, { { 0.0f, 0.08f }, { 1.0f, 0.01f } }, 4);
		for (int side = 0; side < 2; ++side)
			for (int k = 0; k < 3; ++k)
			{
				const int i = 2 + side * 3 + k;
				if (k == 2 && std::string_view(bird.joints[i]) == bird.joints[i - 1])
					continue;
				b.on(bird.parts[i], bird.joints[i], bird.joints[i]);
				b.use(wing);
				const float x = m.x + (side ? -0.40f : 0.40f), y = m.y, z = m.z;
				static const Ring pieces[3] = {
					{ { 0.0f, -0.10f, -0.55f }, { 0.0f, 0.62f, -0.10f }, { 0.0f, 0.70f, 0.75f }, { 0.0f, 0.30f, 0.62f } },
					{ { 0.0f, -0.42f, -0.62f }, { 0.0f, 0.30f, -0.45f }, { 0.0f, 0.66f, 0.05f }, { 0.0f, 0.12f, 0.45f } },
					{ { 0.0f, -0.78f, -1.40f }, { 0.0f, -0.30f, -1.05f }, { 0.0f, 0.22f, -0.35f }, { 0.0f, -0.30f, -0.12f } } };
				std::vector<Ring> rings(2);
				for (V3 p : pieces[k])
				{
					rings[0].push_back({ x - 0.035f, y + p.y, z + p.z });
					rings[1].push_back({ x + 0.035f, y + p.y, z + p.z });
				}
				b.block(rings);
			}
	}
}
}

const std::vector<Design> &designsTrees()
{
	static const std::vector<Design> s_designs = {
		grown({ "ptdogwod01", {}, {}, {}, dogwood, false, false, 256u }),
		grown({ "ptdogwod01_b", {}, {}, {}, burntDogwood, false, false, 256u }),
		grown({ "ptpalm01", { "ptpalm02" }, {}, {}, palm, false, false, 256u }),
		grown({ "ptpalm01_b", {}, {}, {}, burntPalm, false, false, 256u }),
		grown({ "ptpalm04", {}, {}, {}, fanPalm, false, false, 256u }),
		grown({ "ptpalm03_b", {}, {}, {}, burntFanPalm, false, false, 256u }),
		grown({ "cine_treebirds", {}, {}, {}, birds, false, false, 512u }),
	};
	return s_designs;
}

}
}
}
