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

// FILE: FamModelsChinaDefences.cpp /////////////////////////////////////////////////
// Fire & Manoeuvre: China's defences, propaganda, internet and missile silo; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: China's defences, propaganda, internet and missile silo.
#include "FamModelKitChina.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
const Tint kRail = { 0.50f, 0.38f, 0.34f, 0.7f, 0.0f, Smooth }, kSealBlack = { 0.09f, 0.08f, 0.065f, 0.7f, 0.0f, Smooth }, kGrass = { 0.215f, 0.235f, 0.125f, 0.95f, 0.0f, Deck }, kFrameGreen = { 0.16f, 0.225f, 0.08f, 0.6f, 0.0f, Smooth },
	kSteelWork = { 0.42f, 0.425f, 0.45f, 0.45f, 0.5f }, kDishGrey = { 0.47f, 0.47f, 0.49f, 0.5f, 0.2f, Sheet }, kDeckIron = { 0.33f, 0.335f, 0.36f, 0.5f, 0.35f, Scrap, 0.22f, 0.22f, 0.24f }, kOlive = { 0.36f, 0.40f, 0.27f, 0.55f, 0.1f, Painted },
	kOliveDark = { 0.29f, 0.30f, 0.14f, 0.55f, 0.1f, Smooth }, kCementTan = { 0.60f, 0.52f, 0.36f, 0.88f, 0.0f, Concrete }, kCementGrey = { 0.44f, 0.445f, 0.46f, 0.85f, 0.0f, Concrete }, kArmourPlate = { 0.23f, 0.225f, 0.255f, 0.5f, 0.5f, Sheet },
	kDomeSteel = { 0.33f, 0.36f, 0.385f, 0.42f, 0.5f, Sheet };

Ring five(float r, float z) { return flat(around(0.0f, 0.0f, r, 5), z); }

// A railing round a deck: posts, rails, a cross between each two; from the side `signs` on, every other
// one has a small seal (-1: none).
void gallery(Builder &b, const Line &plan, float z, float h, int signs)
{
	const size_t n = plan.size();
	for (size_t i = 0; i < n; ++i)
	{
		const V3 p = { plan[i].x, plan[i].y, z }, q = { plan[(i + 1) % n].x, plan[(i + 1) % n].y, z }, m = (p + q) * 0.5f;
		b.tint = kRail;
		bar(b, p, p + kUp * (h + 0.3f), 0.42f);
		bar(b, p + kUp * h, q + kUp * h, 0.3f);
		bar(b, p + kUp * (h * 0.12f), q + kUp * (h * 0.12f), 0.24f);
		bar(b, p + kUp * (h * 0.12f), m + kUp * h, 0.18f);
		bar(b, m + kUp * h, q + kUp * (h * 0.12f), 0.18f);
		if (signs >= 0 && static_cast<int>(i & 1) == signs)
			seal(b, m + kUp * (h * 0.52f) + unit(cross(q - p, kUp)) * 0.3f, q - p, kUp, h * 0.42f, kSealBlack, kGold);
	}
}
// A grey box on a roof with a long aerial.
void aerialBox(Builder &b, V3 at, float h, float s = 1.5f)
{
	b.tint = kChinaIron;
	b.box(at.x - s, at.x + s, at.y - s, at.y + s, at.z - 1.0f, at.z + 1.7f, 0.18f);
	b.tint = kGrille;
	b.louvre({ at.x + s, at.y, at.z + 0.6f }, kOnFront, kUp, s * 1.4f, 1.3f, 2, 0.12f);
	b.tint = kSteel;
	b.turned(at + V3{ s * 0.3f, -s * 0.3f, 1.6f }, at + V3{ s * 0.3f, -s * 0.3f, h }, { { 0.0f, 0.42f }, { 0.12f, 0.42f }, { 0.13f, 0.22f }, { 1.0f, 0.09f } }, 5);
}
// The leaves of a roof that slides, hollow below, along x: as gable() draws them, but lower and thinner.
void lid(Builder &b, float x0, float x1, float half, float z, float rise, float over, bool horned)
{
	const float slope = rise / half, t = 0.65f, eave = half + over, ez = z - over * slope;
	for (float side : { -1.0f, 1.0f })
	{
		auto rib = [&](float x) { return Ring{ { x, 0.0f, z + rise }, { x, side * eave, ez }, { x, side * eave, ez + t }, { x, 0.0f, z + rise + t } }; };
		b.tint = kRoofBoards;
		b.block({ rib(x0), rib(x1) });
		b.tint = kRoofEdge;
		const V3 e = { 0.0f, side * eave, ez };
		auto edge = [&](float x) { const V3 o = e + V3{ x, 0.0f, 0.0f }; return Ring{ o - kUp * 0.35f, o + V3{ 0.0f, side * 0.35f, -0.35f }, o + V3{ 0.0f, side * 0.35f, t + 0.3f }, o + kUp * (t + 0.3f) }; };
		b.block({ edge(x0), edge(x1) });
		for (float x : { x0, x1 }) // battens where one piece meets the next
		{
			b.tint = { 0.20f, 0.15f, 0.12f, 0.7f, 0.0f, Smooth };
			const float w = x < x1 ? 0.9f : -0.9f;
			b.block({ { { x, 0.0f, z + rise + t }, { x + w, 0.0f, z + rise + t }, { x + w, 0.0f, z + rise + t + 0.28f }, { x, 0.0f, z + rise + t + 0.28f } },
				{ { x, side * eave, ez + t }, { x + w, side * eave, ez + t }, { x + w, side * eave, ez + t + 0.28f }, { x, side * eave, ez + t + 0.28f } } });
		}
		if (horned)
			horn(b, { x1 - 0.4f, side * eave, ez + 0.4f }, { 0.0f, side, 0.0f }, 0.42f);
	}
	b.tint = kTeam;
	const float r = z + rise + t;
	b.beam({ { -1.5f, r - 0.35f }, { 1.5f, r - 0.35f }, { 1.1f, r + 0.5f }, { -1.1f, r + 0.5f } }, x0 + 0.05f, x1 - 0.05f, 0.1f);
}
// A green frame of iron over a house, along y: its slopes, posts to the ground, gold horns at the eaves.
void greenFrame(Builder &b, float x, float half, float ground, float z, float rise, float w = 1.5f)
{
	const float slope = rise / half, eave = half + 0.9f;
	for (float side : { -1.0f, 1.0f })
	{
		b.tint = kFrameGreen;
		auto cut = [&](float d) { const float h = z + rise - d * slope; return Ring{ { x - w * 0.5f, side * d, h }, { x + w * 0.5f, side * d, h }, { x + w * 0.5f, side * d, h + 1.5f }, { x - w * 0.5f, side * d, h + 1.5f } }; };
		b.block({ cut(0.0f), cut(half * 0.55f), cut(eave + 0.5f) });
		const float y0 = side * (half + 0.1f), y1 = side * (half + 1.7f);
		b.box(x - w * 0.5f, x + w * 0.5f, std::min(y0, y1), std::max(y0, y1), ground, z - 0.2f, 0.2f);
		horn(b, { x, side * (eave + 0.4f), z - 0.9f * slope + 0.6f }, { 0.0f, side, 0.0f }, 0.85f);
	}
}
// A dish on a lathe: how wide, how deep, its rod; the origin at its foot, turned by aim(). Ribs behind it.
void searchDish(Builder &b, float r, float deep, float feed, int sides = 20)
{
	const V3 foot = { 0.0f, 0.0f, 0.0f };
	b.tint = kDishGrey;
	Line shell = { { 0.0f, r * 0.10f } };
	for (int i = 1; i <= 5; ++i)
	{
		const float q = 0.2f * static_cast<float>(i);
		shell.push_back({ 0.10f + 0.90f * q * q, r * q });
	}
	b.turned(foot, { deep, 0.0f, 0.0f }, shell, sides, false);
	b.tint = { 0.40f, 0.40f, 0.42f, 0.5f, 0.2f, Sheet };
	Line inner = { { 1.0f, r }, { 1.05f, r * 0.985f } };
	for (int i = 4; i >= 0; --i)
	{
		const float q = 0.2f * static_cast<float>(i);
		inner.push_back({ 0.16f + 0.89f * q * q, r * q * 0.985f });
	}
	b.turned(foot, { deep, 0.0f, 0.0f }, inner, sides, false);
	b.tint = kSteelWork;
	for (int i = 0; i < 6; ++i) // ribs, and three stays to the rod
	{
		const float a = 1.0471976f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		auto back = [&](float q) { return V3{ deep * (0.10f + 0.90f * q * q) - 0.18f, r * q * c, r * q * s }; };
		for (float q : { 0.10f, 0.40f, 0.70f })
			bar(b, back(q), back(q + 0.3f), r * 0.018f + 0.05f);
		if (i & 1)
			bar(b, { deep * 0.98f, r * 0.94f * c, r * 0.94f * s }, { deep + (feed - deep) * 0.45f, 0.0f, 0.0f }, r * 0.012f + 0.05f);
	}
	b.tint = kWhiteTin;
	b.turned(foot, { feed, 0.0f, 0.0f }, { { 0.0f, r * 0.10f }, { 0.15f, r * 0.055f }, { 0.44f, r * 0.045f }, { 0.45f, r * 0.10f }, { 0.52f, r * 0.10f }, { 0.53f, r * 0.03f }, { 1.0f, r * 0.012f } }, 8);
}
// A cage of angle iron: posts at the corners of a square, crosses between rings.
void cage(Builder &b, V3 at, float r0, float r1, float h, int storeys, float w, float turn = 45.0f)
{
	auto corner = [&](int i, float q) { const float a = (turn + 90.0f * static_cast<float>(i)) * 0.0174533f, r = (r0 + (r1 - r0) * q) * 1.41421f; return at + V3{ r * std::cos(a), r * std::sin(a), h * q }; };
	b.tint = { 0.58f, 0.585f, 0.61f, 0.45f, 0.3f };
	for (int i = 0; i < 4; ++i)
	{
		bar(b, corner(i, 0.0f), corner(i, 1.0f), w);
		for (int k = 0; k <= storeys; ++k)
		{
			const float q = static_cast<float>(k) / static_cast<float>(storeys), e = static_cast<float>(k + 1) / static_cast<float>(storeys);
			bar(b, corner(i, q), corner(i + 1, q), w * 0.85f);
			if (k == storeys)
				continue;
			bar(b, corner(i, q), corner(i + 1, e), w * 0.6f);
			bar(b, corner(i + 1, q), corner(i, e), w * 0.6f);
		}
	}
}
// A loudspeaker: a square horn, open to the front of where aim() points; dark inside.
void loudhailer(Builder &b, float from, float length, float mouth, Tint tin = kWhiteTin)
{
	const float at[5] = { 0.0f, 0.35f, 0.65f, 0.88f, 1.0f }, half[5] = { 0.20f, 0.30f, 0.50f, 0.80f, 1.0f };
	auto ring = [&](int i, float k, float in) { const float x = from + length * at[i] + in, h = mouth * half[i] * k; return Ring{ { x, -h, -h * 0.9f }, { x, h, -h * 0.9f }, { x, h, h * 0.9f }, { x, -h, h * 0.9f } }; };
	b.tint = tin;
	++b.shape;
	for (int i = 0; i < 4; ++i)
	{
		const Ring p = ring(i, 1.0f, 0.0f), q = ring(i + 1, 1.0f, 0.0f);
		for (size_t k = 0; k < 4; ++k)
			b.face({ p[k], p[(k + 1) % 4], q[(k + 1) % 4], q[k] });
	}
	const Ring rim = ring(4, 1.0f, 0.0f), lip = ring(4, 0.84f, 0.0f), throat = ring(1, 0.7f, 0.0f);
	for (size_t k = 0; k < 4; ++k)
		b.face({ rim[k], rim[(k + 1) % 4], lip[(k + 1) % 4], lip[k] });
	b.tint = { 0.20f, 0.20f, 0.21f, 0.7f, 0.1f, Smooth };
	++b.shape;
	for (size_t k = 0; k < 4; ++k)
		b.face({ lip[k], lip[(k + 1) % 4], throat[(k + 1) % 4], throat[k] });
	b.tint = kBore;
	b.face(throat);
}
// The head of a speaker mast: six sides, three horns, the team's box and an aerial with a red lamp.
void speakers(Builder &b, V3 at, float r, float reach, float mouth, float top)
{
	const float h = r * 0.95f;
	b.tint = kOlive; b.tint.r *= 0.72f; b.tint.g *= 0.68f; b.tint.b *= 0.72f;
	b.plate(around(at.x, at.y, r, 6, 30.0f), at.z - h * 0.5f, at.z + h * 0.5f, 0.18f);
	b.tint = kChinaIron;
	b.plate(around(at.x, at.y, r * 1.08f, 6, 30.0f), at.z + h * 0.36f, at.z + h * 0.5f + 0.2f, 0.1f);
	b.plate(around(at.x, at.y, r * 0.7f, 6, 30.0f), at.z - h * 0.75f, at.z - h * 0.45f);
	for (float a : { 0.0f, 120.0f, 240.0f })
	{
		b.aim(at, 0.0f, a);
		loudhailer(b, r * 0.85f, reach - r * 0.85f, mouth);
		b.tint = kChinaIron;
		b.box(r * 0.8f, r * 1.12f, -mouth * 0.34f, mouth * 0.34f, -mouth * 0.32f, mouth * 0.32f, 0.08f);
		b.level();
	}
	b.tint = kTeam;
	const float s = r * 0.54f, z = at.z + h * 0.5f + 0.1f;
	b.plate(rect(at.x - s, at.x + s, at.y - s, at.y + s), z, z + r * 0.95f, 0.12f, 0.2f);
	b.tint = kSteel;
	b.turned({ at.x, at.y, z + r * 0.9f }, { at.x, at.y, top }, { { 0.0f, 0.42f }, { 0.3f, 0.3f }, { 0.31f, 0.2f }, { 1.0f, 0.07f } }, 6);
}
// A lamp on an aerial: the game's own red glow is seen round it.
void redLamp(Builder &b, V3 at, float r)
{
	b.tint = { 0.70f, 0.08f, 0.06f, 0.25f, 0.0f, Smooth };
	b.turned(at - kUp * r, at + kUp * r, { { 0.0f, r * 0.7f }, { 0.35f, r }, { 0.7f, r * 0.85f }, { 1.0f, r * 0.3f } }, 8);
}
// Studs of yellow along the eaves of a roof with n sides, as many on each side of it.
void studs(Builder &b, float x, float y, float r0, float z0, float r1, float z1, int each)
{
	b.tint = { 0.62f, 0.52f, 0.14f, 0.6f, 0.0f, Smooth };
	const V3 up = unit(V3{ r1 - r0, 0.0f, z1 - z0 });
	const float d = (r0 - r1) * 0.24f, side = 2.0f * (r0 - d) * 0.41421f;
	for (int i = 0; i < 8; ++i)
	{
		b.aim({ x, y, 0.0f }, 0.0f, 45.0f * static_cast<float>(i));
		b.stamps.clear();
		for (int k = 0; k < each; ++k)
			b.stamps.push_back({ b.part, b.turnedTo({ 0.0f, side * ((static_cast<float>(k) + 0.5f) / static_cast<float>(each) - 0.5f), 0.0f }) });
		b.plaque({ r0 - d, 0.0f, z0 + (z1 - z0) * 0.24f }, kOnFront, up, side / static_cast<float>(each) * 0.55f, 0.85f, 0.16f, 0.05f);
		b.use(b.tint);
	}
	b.level();
}
// A board with a star and two bars on it, in a frame of timber on two legs.
void poster(Builder &b, V3 at, V3 right, float w, float h, float legs, Tint field = kSealRed)
{
	const V3 out = unit(cross(right, kUp)), x = unit(right);
	b.tint = kRoofEdge;
	b.plaque(at - out * 0.35f, right, kUp, w + 1.0f, h + 1.0f, 0.35f, 0.1f);
	for (float s : { -0.46f, 0.46f })
		bar(b, at + x * (w * s) - out * 0.5f - kUp * legs, at + x * (w * s) - out * 0.5f + kUp * (h * 0.5f + 0.7f), 0.36f);
	b.tint = field;
	b.plaque(at, right, kUp, w, h, 0.12f);
	b.tint = kGold;
	b.starOn(at + out * 0.12f + kUp * (h * 0.12f), right, kUp, h * 0.34f, 0.1f);
	for (int i = 0; i < 2; ++i) // two bars under it, slanting at their ends
	{
		const float l = w * (0.42f - 0.10f * static_cast<float>(i)), y = -h * (0.27f + 0.12f * static_cast<float>(i)), t = h * 0.035f;
		b.plaque(at + out * 0.12f + kUp * y, right, kUp, { { -l, -t }, { l - t * 2.0f, -t }, { l, t }, { -l + t * 2.0f, t } }, 0.1f);
	}
}
// Flagstones laid round a point.
void stoneRound(Builder &b, float x, float y, float r, float from, float to, int n, float w, float d, float z)
{
	for (int i = 0; i < n; ++i)
	{
		b.aim({ x, y, 0.0f }, 0.0f, from + (to - from) * static_cast<float>(i) / static_cast<float>(n - 1));
		flagstones(b, { r + ((i & 1) ? 0.3f : -0.2f), 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 1, w * (0.94f + 0.03f * static_cast<float>(i % 3)), d * (1.0f - 0.03f * static_cast<float>(i % 4)), z);
	}
	b.level();
}

// ---- the internet centre

// The blades of its fan, on the game's joint.
void coolerFan(Builder &b)
{
	beginChina(b);
	b.on("FAN", "FAN01");
	const V3 at = { -37.6f, 34.1f, 8.75f };
	b.tint = kSteelWork;
	b.turned(at - kUp * 0.4f, at + kUp * 0.35f, { { 0.0f, 0.6f }, { 0.8f, 0.6f }, { 1.0f, 0.3f } }, 8);
	++b.shape;
	for (int i = 0; i < 5; ++i)
	{
		const float a = 1.2566371f * static_cast<float>(i);
		auto p = [&](float t, float q, float z) { return V3{ at.x + q * std::cos(a + t), at.y + q * std::sin(a + t), at.z + z }; };
		b.face({ p(-0.35f, 0.5f, -0.2f), p(-0.33f, 2.35f, -0.25f), p(0.33f, 2.35f, 0.15f), p(0.35f, 0.5f, 0.1f) });
	}
}
// One of its two wings, along x from the tower's middle. slid: how far its outer roof is drawn in (in
// the burnt one it has then dropped, as the game's own joint has).
void wing(Builder &b, float g, const char *joint, float turn, float slid)
{
	const V3 middle = { -16.9f, 17.65f, 0.0f };
	auto here = [&] { b.aim(middle, 0.0f, turn); };
	const float half = 10.3f, x0 = 20.5f, x1 = 60.1f, top = 13.6f;
	here();
	walls(b, { { x0, -half }, { x1, -half }, { x1, half }, { x0, half }, { x0, half - 1.8f }, { x1 - 1.8f, half - 1.8f }, { x1 - 1.8f, 1.8f - half }, { x0, 1.8f - half } }, g, 7.8f, top);
	b.tint = kGreyStone;
	b.box(x0 + 1.0f, 40.6f, -half + 1.0f, half - 1.0f, g, top + 0.4f);
	b.tint = kDeckIron; // the pit the dish comes up from
	b.box(40.4f, x1 - 1.4f, 1.4f - half, half - 1.4f, g - 0.4f, 2.4f);
	b.tint = kChinaIron;
	circle(b, 48.0f, 0.0f, 6.6f, 0.6f, 2.45f, 16);
	gable(b, x0, 40.0f, 0.0f, half, top + 0.4f, 4.0f, 1.4f, 0.5f, kPlaster, false);
	b.tint = kPlaster; // the end of it
	b.beam({ { -half, top - 0.1f }, { half, top - 0.1f }, { 0.0f, top + 3.5f } }, x1 - 1.8f, x1);
	greenFrame(b, x1 - 0.2f, half, g, top - 0.4f, 4.4f);
	greenFrame(b, 40.6f, half, g, top - 0.1f, 5.2f, 1.3f);
	horn(b, { x1, 0.0f, top + 5.0f }, kFore, 0.8f);
	for (float side : { -1.0f, 1.0f })
	{
		const V3 right = side > 0.0f ? kOnLeft : kFore;
		for (float x : { 27.0f, 35.2f, 45.2f, 54.4f })
			barredRow(b, { x - 1.75f, side * half, 11.0f }, right, { 3.5f, 0.0f, 0.0f }, 2, 2.0f, 2.7f);
	}
	barred(b, { x1, 4.6f, 11.6f }, kOnFront, 2.2f, 3.6f);
	barred(b, { x1, -4.6f, 11.6f }, kOnFront, 2.2f, 3.6f);
	b.tint = kWhiteTin; // a drain
	pipe(b, { { x1 + 0.9f, 1.8f, 15.0f }, { x1 + 1.0f, 7.2f, 12.4f }, { x1 + 1.0f, 7.2f, 6.2f }, { x1 + 2.1f, 7.2f, 5.6f }, { x1 + 2.1f, 7.2f, g } }, 0.32f, 6);
	aerialBox(b, { 34.0f, turn < 0.0f ? 4.0f : -3.6f, 17.8f }, 13.2f);
	aerialBox(b, { 37.6f, turn < 0.0f ? -4.6f : 4.8f, 17.4f }, 9.0f);
	b.tint = kChinaIron; // the switchboard at its side
	const float s = turn < 0.0f ? -1.0f : 1.0f;
	b.box(25.4f, 34.4f, s > 0.0f ? half + 0.6f : -half - 4.0f, s > 0.0f ? half + 4.0f : -half - 0.6f, g, 6.6f, 0.25f);
	b.tint = kDarkTin;
	b.louvre({ 32.0f, s * (half + 4.0f), 3.4f }, s > 0.0f ? kOnLeft : kFore, kUp, 3.4f, 2.2f, 3, 0.18f);
	b.plaque({ 28.0f, s * (half + 4.0f), 3.9f }, s > 0.0f ? kOnLeft : kFore, kUp, 3.6f, 4.2f, 0.16f, 0.06f);

	b.on(joint, joint);
	const V3 way = { turn < 0.0f ? 0.0f : 1.0f, turn < 0.0f ? -1.0f : 0.0f, 0.0f };
	b.aim(middle - way * slid - kUp * (slid <= 0.0f ? 0.0f : b.wear == Ruined ? 3.0f : 0.2f), 0.0f, turn);
	lid(b, 40.2f, 58.5f, half, 12.9f, 3.5f, 1.0f, false);
	b.on("BODY");
}
void internet(Builder &b, bool drawn)
{
	beginChina(b);
	b.gives(-32.0f, 30.0f, 15.0f);
	b.gives(20.0f, 14.0f, 11.0f);
	b.gives(-14.0f, -24.0f, 11.0f);
	const float g = 0.9f, x = -16.9f, y = 17.65f;
	b.tint = kYard;
	b.plates = 2.6f;
	b.plate({ { -43.8f, 2.0f }, { -34.0f, -7.4f }, { -34.0f, -45.4f }, { 16.4f, -45.4f }, { 46.5f, -15.2f }, { 46.5f, 34.7f }, { 8.4f, 34.7f }, { -1.2f, 44.4f }, { -43.8f, 44.4f } }, 0.0f, g, 0.25f);
	b.plates = 1.25f;
	b.tint = kGrass;
	b.plate({ { 22.0f, -10.4f }, { 34.8f, -9.0f }, { 34.8f, 5.6f }, { 7.0f, 5.6f } }, g - 0.1f, g + 0.12f);
	b.plate({ { -5.0f, -32.8f }, { 9.6f, -32.8f }, { 10.6f, -21.0f }, { -5.0f, -5.4f } }, g - 0.1f, g + 0.12f);
	b.aim({ 4.4f, -3.6f, 0.0f }, 0.0f, -45.0f); // the way in, and round the yard
	flagstones(b, { 2.2f, 0.0f, 0.0f }, { 8.8f, 0.0f, 0.0f }, 2, 8.3f, 9.8f, g);
	b.level();
	flagstones(b, { 39.8f, 4.0f, 0.0f }, { 0.0f, -8.0f, 0.0f }, 3, 7.6f, 7.4f, g);
	flagstones(b, { 4.0f, -38.6f, 0.0f }, { -8.2f, 0.0f, 0.0f }, 3, 7.8f, 7.0f, g);
	seal(b, { 25.4f, -23.6f, g }, { -0.7071f, -0.7071f, 0.0f }, { 0.7071f, -0.7071f, 0.0f }, 8.6f, { 0.46f, 0.07f, 0.055f, 0.85f, 0.0f, Smooth }, { 0.66f, 0.52f, 0.16f, 0.8f, 0.0f, Smooth });
	for (int i = 0; i < 2; ++i) // two banners on posts
	{
		const V3 at = i ? V3{ 8.6f, -28.6f, 6.4f } : V3{ 30.2f, -6.4f, 6.4f }, right = i ? kFore : kOnFront;
		slogan(b, at + unit(cross(right, kUp)) * 0.02f, right, kUp, 17.0f, 4.6f, i ? "gkop" : "pmsw");
		slogan(b, at - unit(cross(right, kUp)) * 0.02f, right * -1.0f, kUp, 17.0f, 4.6f, i ? "gkop" : "pmsw");
		b.tint = kWhiteTin;
		for (float s : { -8.8f, 8.8f })
			b.turned(V3{ at.x, at.y, g } + right * s, V3{ at.x, at.y, 9.6f } + right * s, { { 0.0f, 0.75f }, { 0.08f, 0.75f }, { 0.1f, 0.42f }, { 0.96f, 0.42f }, { 1.0f, 0.2f } }, 8);
	}

	// The tower: eight sides, a deck round its upper storey, a hatch in the roof.
	const Line foot = around(x, y, 23.0f), upper = around(x, y, 14.3f);
	walls(b, foot, g, 8.0f, 15.0f);
	hipped(b, foot, 15.0f, 3.9f, 2.6f, around(x, y, 18.4f), false);
	b.tint = kDeckIron;
	b.plate(around(x, y, 18.5f), 17.6f, 18.5f);
	gallery(b, around(x, y, 18.0f), 18.6f, 3.8f, 0);
	b.tint = kPlaster;
	b.loft({ flat(upper, 18.4f), flat(upper, 25.0f) }, false, false);
	hipped(b, upper, 24.7f, 3.3f, 4.0f, around(x, y, 8.9f));
	b.tint = kRoofEdge;
	b.loft({ flat(around(x, y, 9.0f), 27.8f), flat(around(x, y, 9.0f), 28.4f), flat(around(x, y, 7.8f), 28.4f), flat(around(x, y, 7.8f), 19.0f) }, false, false);
	b.tint = kGrille;
	++b.shape;
	b.face(flat(around(x, y, 7.9f), 19.1f));
	gallery(b, around(x, y, 8.4f), 28.4f, 3.7f, -1);
	for (int i = 0; i < 8; ++i)
	{
		b.aim({ x, y, 0.0f }, 0.0f, 45.0f * static_cast<float>(i));
		barredRow(b, { 14.3f, -2.6f, 22.0f }, kOnFront, { 0.0f, 5.2f, 0.0f }, 2, 1.9f, 2.7f);
		if (i == 0 || i == 6)
			continue; // the wings
		if (i == 7) // the way in
		{
			ironDoor(b, { 23.9f, 0.0f, g }, kOnFront, 7.0f, 9.6f);
			b.tint = kSealRed;
			b.starOn({ 23.0f, 0.0f, 13.6f }, kOnFront, kUp, 1.0f, 0.2f);
			for (float s : { -6.8f, 6.8f })
				barred(b, { 23.0f, s, 12.0f }, kOnFront, 2.0f, 2.8f);
			continue;
		}
		barredRow(b, { 23.0f, -7.9f, 12.0f }, kOnFront, { 0.0f, 3.6f, 0.0f }, 2, 2.0f, 2.8f);
		barredRow(b, { 23.0f, 4.3f, 12.0f }, kOnFront, { 0.0f, 3.6f, 0.0f }, 2, 2.0f, 2.8f);
		b.tint = kSealRed;
		b.starOn({ 23.0f, 0.0f, 12.1f }, kOnFront, kUp, 1.9f, 0.2f);
	}
	b.aim({ -37.6f, 34.1f, 0.0f }, 0.0f, 141.5f); // machines that keep it cool
	b.tint = kChinaIron;
	b.box(-4.0f, 3.2f, -3.2f, 3.2f, g, 7.6f, 0.25f);
	b.turned({ 0.0f, 0.0f, 7.4f }, { 0.0f, 0.0f, 9.0f }, { { 0.0f, 2.9f }, { 1.0f, 2.9f }, { 1.0f, 2.5f }, { 0.2f, 2.5f } }, 12, false);
	b.tint = kGrille;
	b.plate(around(0.0f, 0.0f, 2.5f, 12), 7.4f, 7.75f);
	b.tint = kDarkTin;
	b.box(-3.6f, 2.8f, 3.6f, 9.6f, g, 6.4f, 0.25f);
	b.box(-3.6f, 3.4f, -9.2f, -3.6f, g, 5.2f, 0.25f);
	b.tint = kChinaIron;
	for (float s : { 6.6f, -6.4f })
	{
		const float f = s > 0.0f ? 2.8f : 3.4f, m = s > 0.0f ? 3.6f : 3.0f;
		b.louvre({ f, s, m }, kOnFront, kUp, 4.4f, 3.4f, 4, 0.2f);
	}
	b.tint = kWhiteTin; // the cross on its side
	for (float s : { -1.0f, 1.0f })
		bar(b, { 3.25f, -2.6f * s, g + 0.5f }, { 3.25f, 2.6f * s, 7.0f }, 0.3f);
	b.tint = kSteelWork;
	pipe(b, { { -2.0f, 6.6f, 6.0f }, { -2.0f, 6.6f, 8.0f }, { -6.0f, 5.0f, 8.0f } }, 0.7f, 8);
	b.level();

	wing(b, g, "ROOF_RGT", 0.0f, drawn ? 17.95f : 0.0f);
	wing(b, g, "ROOF_LFT", -90.0f, drawn ? 17.95f : 0.0f);

	b.on("HATCH", "ROOF_MID"); // what the mast comes up through
	b.tint = kDeckIron;
	b.plate(around(x, y, 7.6f), 27.2f, 28.0f, 0.1f);
	aerialBox(b, { x, 22.4f, 28.4f }, 14.2f);
	aerialBox(b, { x - 2.0f, 16.0f, 28.4f }, 11.4f);
	b.tint = kHazard;
	circle(b, x, y, 7.3f, 0.7f, 28.06f, 8, 0.3927f, 6.6759f);
}
void internetCentre(Builder &b) { internet(b, false); }
void internetOpen(Builder &b) { internet(b, true); }

// The two small dishes out of its wings; low: before they rise.
void nestDishes(Builder &b, float low)
{
	beginChina(b);
	static const struct { const char *nest, *stick, *dish; float x, y, way; } all[2] = { { "CROWS NEST03", "NESTSTICK01", "RADARDISH", 31.0f, 17.5f, 0.0f }, { "CROWS NEST2", "NESTSTICK", "RADARDISH13", -16.6f, -30.1f, -90.0f } };
	static const char *const part[2][3] = { { "NESTA", "STICKA", "DISHA" }, { "NESTB", "STICKB", "DISHB" } };
	for (int i = 0; i < 2; ++i)
	{
		const auto &n = all[i];
		b.on(part[i][0], n.nest);
		for (float u : { -2.6f, 2.6f }) // four crates of angle iron, one on top
			for (float v : { -2.6f, 2.6f })
			{
				cage(b, { n.x + u, n.y + v, 7.3f - low }, 2.4f, 2.4f, 4.6f, 1, 0.42f);
				b.tint = kDarkTin;
				b.box(n.x + u - 1.7f, n.x + u + 1.7f, n.y + v - 1.7f, n.y + v + 1.7f, 7.6f - low, 11.4f - low, 0.2f);
			}
		cage(b, { n.x, n.y, 11.9f - low }, 3.3f, 3.1f, 3.1f, 1, 0.42f);
		b.tint = kDeckIron;
		b.box(n.x - 3.4f, n.x + 3.4f, n.y - 3.4f, n.y + 3.4f, 14.7f - low, 15.2f - low, 0.1f);
		b.on(part[i][1], n.stick);
		b.tint = kChinaIron;
		b.turned({ n.x, n.y, 7.6f - low }, { n.x, n.y, 18.2f - low }, { { 0.0f, 1.35f }, { 0.72f, 1.35f }, { 0.74f, 1.0f }, { 0.9f, 1.0f }, { 0.92f, 1.3f }, { 1.0f, 1.2f } }, 10);
		b.on(part[i][2], n.dish);
		b.aim({ n.x, n.y, 18.0f - low }, 60.0f, n.way);
		searchDish(b, 7.2f, 4.4f, 13.6f, 18);
	}
}
void dishesUp(Builder &b) { nestDishes(b, 0.0f); }
void dishesRising(Builder &b) { nestDishes(b, 13.74f); }

// The great dish out of its roof, on a mast in lengths that slide in each other. For each: how much
// lower it stands than when it is up.
void greatMast(Builder &b, const float low[4])
{
	beginChina(b);
	const float x = -16.75f, y = 17.62f;
	b.on("FOOT", "BTMTWRTWR2");
	cage(b, { x, y, -16.2f - low[0] }, 4.95f, 4.95f, 20.8f, 2, 0.62f);
	b.on("LENGTH", "TPTWRNRML2");
	cage(b, { x, y, 4.8f }, 4.75f, 4.75f, 18.7f, 2, 0.60f);
	b.on("NECK", "TPTWRSMLR2");
	cage(b, { x, y, 4.8f - low[1] }, 4.35f, 4.35f, 14.6f, 2, 0.42f);
	cage(b, { x, y, 19.4f - low[1] }, 4.35f, 3.2f, 4.2f, 1, 0.5f);
	b.on("NEST", "CROWSNEST2");
	b.tint = kDarkTin;
	b.box(x - 2.7f, x + 2.7f, y - 2.7f, y + 2.7f, 23.7f - low[2], 35.0f - low[2], 0.2f);
	cage(b, { x, y, 23.6f - low[2] }, 3.1f, 3.1f, 11.8f, 2, 0.5f);
	b.tint = kTeam;
	b.box(x - 3.35f, x + 3.35f, y - 3.35f, y + 3.35f, 28.9f - low[2], 30.1f - low[2], 0.1f);
	b.on("COLUMN", "MIDCLM2");
	b.tint = kChinaIron;
	b.turned({ x, y, -17.0f - low[3] }, { x, y, 41.2f - low[3] }, { { 0.0f, 1.9f }, { 0.9f, 1.9f }, { 0.905f, 2.3f }, { 0.925f, 2.3f }, { 0.93f, 1.9f }, { 0.955f, 1.9f }, { 0.96f, 2.3f }, { 0.98f, 2.3f }, { 0.985f, 1.7f }, { 1.0f, 1.7f } }, 10);
}
void greatDish(Builder &b, const char *joint, V3 at)
{
	b.on("DISH", joint);
	b.aim(at, 62.0f, -38.0f);
	searchDish(b, 11.4f, 7.4f, 31.0f, 24);
}
void mastUp(Builder &b)
{
	static const float up[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	greatMast(b, up);
	greatDish(b, "RADARDISH", { -17.5f, 18.2f, 41.0f });
}
// While it rises its dish unfolds like a fan, leaf by leaf; then the whole one takes its place.
void mastRising(Builder &b)
{
	const float low[4] = { b.wear == Whole ? 20.9f : 23.5f, 42.6f, 65.6f, 59.15f };
	greatMast(b, low);
	greatDish(b, "RADARDISH2", { -17.75f, 17.5f, 41.0f });
	static const char *const leaf[14] = { "BLADE012", "BLADE022", "BLADE032", "BLADE042", "BLADE052", "BLADE062", "BLADE072", "BLADE082", "BLADE092", "BLADE102", "BLADE112", "BLADE122", "BLADE132", "BLADE142" };
	const V3 c = { -17.27f, 17.40f, 41.32f };
	for (int i = 1; i < 14; ++i)
	{
		b.on(leaf[i], leaf[i], leaf[i]);
		const float a = (22.0f + 27.7f * static_cast<float>(i - 1)) * 0.0174533f;
		auto p = [&](float t, float r, float z) { return c + V3{ r * std::cos(a + t), r * std::sin(a + t), z }; };
		b.tint = kDishGrey;
		++b.shape;
		b.face({ p(-0.24f, 5.6f, 2.8f), p(0.24f, 5.6f, 2.8f), p(0.0f, 0.3f, 0.0f) });
		b.face({ p(-0.24f, 11.8f, 8.8f), p(0.24f, 11.8f, 8.8f), p(0.24f, 5.6f, 2.8f), p(-0.24f, 5.6f, 2.8f) });
		++b.shape;
		b.face({ p(0.24f, 5.6f, 2.9f), p(-0.24f, 5.6f, 2.9f), p(0.0f, 0.3f, 0.1f) });
		b.face({ p(-0.24f, 5.6f, 2.9f), p(0.24f, 5.6f, 2.9f), p(0.24f, 11.8f, 8.9f), p(-0.24f, 11.8f, 8.9f) });
	}
	b.on(leaf[0], leaf[0], leaf[0]); // the first of them still hangs folded in the shaft
	b.tint = kDishGrey;
	b.block({ { { -17.3f, 14.6f, -34.5f }, { -16.9f, 14.6f, -34.5f }, { -16.9f, 20.0f, -34.5f }, { -17.3f, 20.0f, -34.5f } }, { { -17.3f, 17.2f, -49.2f }, { -16.9f, 17.2f, -49.2f }, { -16.9f, 17.6f, -49.2f }, { -17.3f, 17.6f, -49.2f } } });
	b.on("ROD", "RADARDISH012", "RADARDISH012");
	b.tint = kWhiteTin;
	b.turned({ -17.1f, 17.3f, -49.4f }, { -17.1f, 17.3f, -16.8f }, { { 0.0f, 0.9f }, { 0.3f, 0.5f }, { 1.0f, 0.12f } }, 8);
}

// ---- the propaganda centre

void propaganda(Builder &b)
{
	beginChina(b);
	b.gives(16.0f, -20.0f, 13.0f);
	b.gives(-14.0f, 54.0f, 13.0f);
	b.gives(-20.0f, 4.0f, 9.0f);
	const float g = 0.9f, y = -7.3f;
	b.tint = kYard;
	b.plates = 2.6f;
	b.plate({ { -37.0f, -57.0f }, { 16.0f, -57.0f }, { 37.0f, -35.4f }, { 37.0f, 7.0f }, { 28.0f, 16.4f }, { 28.0f, 25.6f }, { 37.0f, 32.6f }, { 37.0f, 68.6f }, { -37.0f, 68.6f } }, 0.0f, g, 0.25f);
	b.plates = 1.25f;
	stoneRound(b, 0.0f, y, 28.6f, 62.0f, -62.0f, 11, 6.6f, 5.8f, g);
	for (float x : { 5.0f, -4.4f })
		flagstones(b, { x, -39.0f, 0.0f }, { 0.0f, -7.4f, 0.0f }, 3, 8.6f, 6.8f, g);
	for (float x : { 11.4f, -10.6f }) // hedges along the way in
	{
		b.tint = kGreyStone;
		b.box(x - 1.3f, x + 1.3f, -55.0f, -41.0f, g - 0.1f, g + 1.0f, 0.15f);
		b.tint = kGrass; b.tint.g *= 1.2f;
		b.box(x - 1.0f, x + 1.0f, -54.7f, -41.3f, g + 0.8f, g + 2.4f, 0.45f);
	}

	// The pagoda: a verandah on a footing of stone, three storeys.
	const Line low = around(0.0f, y, 17.4f), mid = around(0.0f, y, 11.4f), high = around(0.0f, y, 7.0f), verandah = around(0.0f, y, 22.4f);
	b.tint = kFieldStone;
	b.loft({ flat(grown(verandah, 0.9f), g - 0.3f), flat(grown(verandah, 0.2f), 5.4f) }, false);
	b.tint = kDeckIron;
	b.plate(grown(verandah, 0.5f), 5.2f, 6.0f, 0.15f);
	b.tint = kPlaster;
	b.loft({ flat(low, 5.8f), flat(low, 17.4f) }, false);
	hipped(b, low, 18.0f, 4.0f, 7.4f, mid);
	studs(b, 0.0f, y, 24.8f, 18.7f, 11.4f, 22.0f, 8);
	b.tint = kPlaster;
	b.loft({ flat(mid, 21.0f), flat(mid, 28.6f) }, false);
	hipped(b, mid, 28.0f, 2.9f, 3.9f, high);
	studs(b, 0.0f, y, 15.3f, 28.7f, 7.0f, 30.9f, 5);
	b.tint = kPlaster;
	b.loft({ flat(high, 30.0f), flat(high, 37.4f) }, false);
	hipped(b, high, 37.2f, 2.2f, 2.2f, {}, false);
	studs(b, 0.0f, y, 9.2f, 37.9f, 0.0f, 39.4f, 3);
	gallery(b, around(0.0f, y, 21.6f), 6.0f, 4.0f, 0);
	for (int i = 0; i < 8; ++i)
	{
		b.aim({ 0.0f, y, 0.0f }, 0.0f, 45.0f * static_cast<float>(i));
		const float c = 21.6f * 0.41421f;
		b.tint = kWhiteTin; // posts, their feet yellow
		b.turned({ 21.6f, c, 6.0f }, { 21.6f, c, 18.2f }, { { 0.0f, 0.95f }, { 1.0f, 0.95f } }, 8);
		b.tint = kGold;
		b.turned({ 21.6f, c, 5.9f }, { 21.6f, c, 10.2f }, { { 0.0f, 1.25f }, { 0.94f, 1.15f }, { 1.0f, 0.95f } }, 8);
		barred(b, { 11.4f, 0.0f, 25.0f }, kOnFront, 2.2f, 3.8f);
		barred(b, { 7.0f, 0.0f, 33.8f }, kOnFront, 2.0f, 3.6f);
		if (i == 6) // the way in, towards the mast
		{
			ironDoor(b, { 17.4f, 0.0f, 6.0f }, kOnFront, 6.6f, 9.4f);
			b.tint = kGreyStone;
			for (int k = 0; k < 4; ++k)
				b.box(22.0f, 24.6f + 1.4f * static_cast<float>(3 - k), -4.6f, 4.6f, g + 1.2f * static_cast<float>(k), g + 1.2f * static_cast<float>(k + 1) + 0.1f, 0.12f);
			continue;
		}
		barredRow(b, { 17.4f, -3.4f, 12.4f }, kOnFront, { 0.0f, 6.8f, 0.0f }, 2, 3.0f, 4.6f);
	}
	b.level();
	b.tint = kChinaIron; // its flagpole
	b.turned({ -0.2f, -7.9f, 39.0f }, { -0.2f, -7.9f, 57.2f }, { { 0.0f, 1.7f }, { 0.04f, 1.7f }, { 0.06f, 0.6f }, { 0.95f, 0.5f }, { 0.96f, 0.75f }, { 1.0f, 0.3f } }, 8);
	bar(b, { -8.2f, -8.1f, 54.0f }, { 7.8f, -8.1f, 54.0f }, 0.42f);
	{
		static const char *const one[3] = { "BANNERE01", "BANNERE02", "BANNERE03" }, *const two[3] = { "BANNERE04", "BANNERE05", "BANNERE06" };
		hanging(b, { 0.6f, -8.2f, 53.6f }, { 6.4f, 0.0f, 0.0f }, { 0.0f, -3.2f, -13.0f }, one);
		hanging(b, { -7.5f, -8.2f, 53.6f }, { 6.4f, 0.0f, 0.0f }, { 0.0f, -0.3f, -13.4f }, two);
	}

	// Boards with pictures on its roof, towards the street.
	poster(b, { 6.4f, -33.0f, 24.0f }, kFore, 10.6f, 6.6f, 4.4f);
	slogan(b, { -5.6f, -33.2f, 23.6f }, kFore, kUp, 10.4f, 6.0f, "ws", { 0.80f, 0.78f, 0.70f, 0.7f, 0.0f, Smooth });
	b.tint = kRoofEdge;
	b.plaque({ -5.6f, -32.7f, 23.6f }, kFore, kUp, 11.4f, 7.0f, 0.4f, 0.1f);
	for (float x : { -10.0f, -1.2f })
		bar(b, { x, -32.5f, 18.6f }, { x, -32.5f, 26.8f }, 0.36f);
	b.aim({ 0.0f, y, 0.0f }, 0.0f, -45.0f);
	slogan(b, { 26.2f, 0.0f, 23.8f }, kOnFront, kUp, 15.0f, 5.4f, "pgo");
	b.tint = kRoofEdge;
	b.plaque({ 25.7f, 0.0f, 23.8f }, kOnFront, kUp, 16.0f, 6.4f, 0.4f, 0.1f);
	for (float s : { -6.6f, 6.6f })
		bar(b, { 25.5f, s, 18.6f }, { 25.5f, s, 27.0f }, 0.36f);
	b.level();
	for (float side : { -1.0f, 1.0f }) // and one by the way in, seen from both sides
		poster(b, { -14.2f + side * 0.4f, -46.0f, 8.6f }, side > 0.0f ? kOnFront : kOnBack, 17.0f, 7.8f, 7.6f);

	// The house the vans drive out of: open to the front, its door a model of its own.
	const Line house = { { 13.6f, 32.4f }, { 13.6f, 35.0f }, { -9.0f, 35.0f }, { -9.0f, 51.8f }, { 13.6f, 51.8f }, { 13.6f, 57.0f }, { 8.2f, 61.4f }, { -9.8f, 61.4f }, { -15.2f, 57.0f }, { -15.2f, 32.6f }, { -9.8f, 28.4f }, { 8.2f, 28.4f } };
	const Line round = { { 8.2f, 28.4f }, { 13.6f, 32.6f }, { 13.6f, 57.2f }, { 8.2f, 61.4f }, { -9.8f, 61.4f }, { -15.2f, 57.2f }, { -15.2f, 32.6f }, { -9.8f, 28.4f } };
	walls(b, house, g, 4.4f, 15.0f);
	b.tint = kPlaster;
	b.box(12.0f, 13.6f, 34.8f, 52.0f, 13.8f, 15.4f);
	b.tint = kGrille;
	b.box(-9.4f, 12.6f, 34.6f, 52.2f, 14.6f, 15.2f);
	b.tint = kRoofEdge; // its frame
	for (float s : { 35.3f, 51.5f })
		b.box(12.4f, 15.4f, s - 1.0f, s + 1.0f, g, 14.0f, 0.2f);
	b.box(12.4f, 15.4f, 34.3f, 52.5f, 13.6f, 15.0f, 0.2f);
	const Line flatTop = { { 7.8f, 33.6f }, { 10.4f, 36.0f }, { 10.4f, 54.4f }, { 7.8f, 57.0f }, { -9.0f, 57.0f }, { -11.6f, 54.4f }, { -11.6f, 36.0f }, { -9.0f, 33.6f } };
	hipped(b, round, 16.0f, 3.4f, 3.6f, flatTop);
	b.tint = kFelt;
	++b.shape;
	b.face(flat(flatTop, 19.45f));
	gallery(b, flatTop, 19.3f, 3.6f, 1);
	b.tint = kChinaIron; // the air for the studio below
	b.box(-6.8f, 5.4f, 36.6f, 54.2f, 19.3f, 23.8f, 0.4f);
	b.tint = kChinaTin; b.tint.kind = Smooth;
	b.louvre({ -0.4f, 50.0f, 23.8f }, kFore, kLeft, 8.6f, 6.4f, 5, 0.25f);
	b.plaque({ -0.8f, 41.0f, 23.8f }, kFore, kLeft, 9.6f, 6.0f, 0.3f, 0.1f);
	b.tint = kGrille;
	b.turned({ -0.8f, 41.0f, 24.0f }, { -0.8f, 41.0f, 24.5f }, { { 0.0f, 2.2f }, { 1.0f, 2.2f }, { 1.0f, 1.7f }, { 0.4f, 1.7f } }, 12, false);
	b.tint = kSealRed;
	b.starOn({ -0.8f, 61.4f, 10.0f }, kOnLeft, kUp, 2.6f, 0.2f);
	barredRow(b, { -15.2f, 48.0f, 9.6f }, kOnBack, { 0.0f, -6.4f, 0.0f }, 2, 2.6f, 3.6f);
	b.tint = kChinaTin; // the passage between the two
	b.box(-8.6f, 7.6f, 17.0f, 29.4f, 14.6f, 15.3f, 0.1f);
	b.tint = kTeam;
	for (float x : { -9.2f, 7.4f })
		b.box(x, x + 1.0f, 18.2f, 25.2f, 14.2f, 15.9f, 0.12f);
	b.tint = kPlaster;
	b.box(-6.8f, 5.8f, 14.0f, 29.4f, g, 14.7f);
	barred(b, { 5.8f, 21.8f, 9.6f }, kOnFront, 2.6f, 3.6f);
	// The ramp.
	b.tint = kFlagstone;
	b.slab({ { 13.0f, 0.0f }, { 45.0f, -0.4f }, { 45.0f, 0.15f }, { 34.0f, 1.5f }, { 13.0f, 1.5f } }, 34.6f, 52.6f, 0.0f);
	b.tint = { 0.40f, 0.14f, 0.10f, 0.85f, 0.0f, Marking, 0.42f, 0.40f, 0.36f };
	for (int i = 0; i < 9; ++i)
	{
		const float s = 35.4f + 1.9f * static_cast<float>(i);
		b.face({ { 16.4f, s, 1.55f }, { 20.4f, s + 1.0f, 1.55f }, { 20.4f, s + 2.0f, 1.55f }, { 16.4f, s + 1.0f, 1.55f } });
	}
	for (float s : { 34.9f, 51.7f })
		stripe(b, 21.0f, 34.0f, s, s + 0.6f, 1.56f);
	seal(b, { 28.6f, 43.6f, 1.44f }, kRight, kFore, 4.6f, { 0.46f, 0.07f, 0.055f, 0.85f, 0.0f, Smooth }, { 0.66f, 0.52f, 0.16f, 0.8f, 0.0f, Smooth });

	// The mast with the loudspeakers.
	const float mx = -18.6f, my = -48.7f;
	b.tint = kGreyStone;
	b.box(mx - 6.4f, mx + 6.4f, my - 6.4f, my + 6.4f, g - 0.1f, g + 1.2f, 0.25f);
	b.tint = kPlasterClean;
	b.plate(rect(mx - 5.0f, mx + 5.0f, my - 5.0f, my + 5.0f), g + 1.0f, 13.6f, 0.0f, 2.5f);
	b.tint = kChinaIron;
	b.box(mx - 2.8f, mx + 2.8f, my - 2.8f, my + 2.8f, 13.4f, 14.2f, 0.15f);
	b.tint = kWhiteTin;
	b.turned({ mx, my, 14.0f }, { mx, my, 45.0f }, { { 0.0f, 1.7f }, { 0.03f, 1.7f }, { 0.04f, 1.05f }, { 0.3f, 1.05f }, { 0.305f, 1.35f }, { 0.33f, 1.35f }, { 0.335f, 0.95f }, { 0.7f, 0.95f }, { 0.705f, 1.3f }, { 0.73f, 1.3f }, { 0.735f, 0.85f }, { 1.0f, 0.85f } }, 10);
	b.tint = kChinaIron;
	bar(b, { mx - 10.4f, my, 36.3f }, { mx + 10.0f, my, 36.3f }, 0.32f);
	speakers(b, { mx, my, 45.6f }, 3.6f, 9.6f, 2.3f, 64.6f);
	redLamp(b, { mx, my, 64.6f }, 0.5f);
	{
		static const char *const one[3] = { "BANNERA01", "BANNERA02", "BANNERA03" }, *const two[3] = { "BANNERB01", "BANNERB02", "BANNERB03" };
		hanging(b, { -14.9f, my - 0.05f, 36.1f }, { 5.8f, 0.0f, 0.0f }, { 0.0f, 0.0f, -10.6f }, one, kSealGreen);
		hanging(b, { -28.5f, my - 0.05f, 36.1f }, { 5.8f, 0.0f, 0.0f }, { 0.0f, 0.0f, -10.6f }, two, kSealGreen);
	}

	palings(b, { -36.6f, -56.6f, g }, { -36.6f, 68.6f, g });
	palings(b, { -36.6f, 68.6f, g }, { 13.6f, 68.6f, g });
	slogan(b, { -4.0f, 69.2f, 6.2f }, kOnLeft, kUp, 18.0f, 6.4f, "pgsk");
	slogan(b, { -37.2f, 52.0f, 6.4f }, kOnBack, kUp, 17.0f, 4.8f, "gsop", kSealBlack);
	slogan(b, { -37.2f, -16.0f, 6.0f }, kOnBack, kUp, 11.0f, 6.2f, "aw");
}
// The door of its garage, hung from its upper edge.
void studioDoor(Builder &b)
{
	beginChina(b);
	b.on("DOOR", "GARAGE DOOR03");
	const float y0 = 35.4f, y1 = 51.4f, z0 = 1.6f, z1 = 13.7f;
	b.tint = kDoorGreen;
	b.box(12.7f, 13.1f, y0, y1, z0, z1);
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		const float x = s > 0.0f ? 13.1f : 12.7f;
		b.tint = kFrameGreen;
		b.stamps.clear();
		for (int i = 0; i < 4; ++i)
			b.stamps.push_back({ b.part, { 0.0f, 0.0f, 3.0f * static_cast<float>(i) } });
		b.plaque({ x, 43.4f, z0 + 1.55f }, right, kUp, 15.6f, 2.5f, 0.22f, 0.1f);
		b.stamps.clear();
		for (int i = 0; i < 8; ++i)
			for (int k = 0; k < 4; ++k)
				b.stamps.push_back({ b.part, { 0.0f, 1.9f * static_cast<float>(i), 3.0f * static_cast<float>(k) } });
		b.tint = kChinaIron;
		b.plaque({ x + s * 0.2f, y0 + 1.35f, z0 + 1.55f }, right, kUp, 0.8f, 0.8f, 0.3f, 0.2f);
		b.use(kSealRed);
		b.starOn({ x + s * 0.5f, 43.4f, 8.0f }, right, kUp, 2.4f, 0.15f);
	}
}

// ---- the missile silo

// How the gear in the hall stands: the game's model of the launch by day begins with all of it raised,
// those by night, in the snow and after damage begin with it lying down under closed roofs.
struct Stance { bool up; const char *follows; const char *name[8]; };
const Stance kRaised = { true, nullptr, { "TOWER", "RAMS", "RODS", "ROCKET", "FINS", "ROOFA", "ROOFB", "ROOFC" } }, kLying = { false, nullptr, { "TOWER2", "RAMS2", "RODS2", "ROCKET2", "FINS2", "ROOFA2", "ROOFB2", "ROOFC2" } };

// The missile, its tower and what raises it: given as they stand upright, all turned round their joints
// when they lie.
void launchGear(Builder &b, const Stance &way, bool rocket)
{
	const float x = -20.4f, y = -6.3f;
	auto turned = [&](V3 joint, V3 lying, float roll) {
		if (way.up)
			return;
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, roll);
		b.origin = lying - b.turnedTo(joint);
	};
	auto withTower = [&] { turned({ -20.22f, -0.87f, 3.55f }, { -20.22f, -12.87f, 3.55f }, -90.0f); };
	b.on(way.name[0], "BOX19", way.follows);
	withTower();
	b.tint = kOlive;
	for (float s : { -2.7f, 2.7f })
		for (float d : { -1.9f, 0.1f })
			b.box(x + s - 0.45f, x + s + 0.45f, d - 0.45f, d + 0.45f, 3.6f, 64.2f, 0.1f);
	b.tint = kSteelWork;
	for (int i = 0; i < 10; ++i)
	{
		const float z = 4.4f + 5.9f * static_cast<float>(i);
		for (float d : { -1.9f, 0.1f })
		{
			bar(b, { x - 2.7f, d, z }, { x + 2.7f, d, z }, 0.26f);
			bar(b, { x - 2.7f, d, z }, { x + 2.7f, d, z + 5.9f }, 0.2f);
			bar(b, { x + 2.7f, d, z }, { x - 2.7f, d, z + 5.9f }, 0.2f);
		}
	}
	b.tint = kHazard;
	b.box(x - 3.3f, x + 3.3f, -2.4f, 0.6f, 62.0f, 64.4f, 0.15f);
	b.on(way.name[1], "NGON27", way.follows);
	turned({ -13.33f, 0.58f, 38.53f }, { -13.33f, 22.10f, 2.11f }, 41.5f);
	for (float s : { -26.7f, -12.8f })
	{
		const V3 head = { s, 3.2f, 35.0f }, down = { 0.0f, 0.6f, -0.8f };
		b.tint = kArmourPlate; b.tint.kind = Smooth;
		b.turned(head + down * 47.0f, head, { { 0.0f, 1.3f }, { 0.05f, 1.55f }, { 0.94f, 1.55f }, { 0.95f, 1.75f }, { 1.0f, 1.75f }, { 1.0f, 0.9f } }, 12);
	}
	b.on(way.name[2], "NGON01", way.follows);
	withTower();
	b.tint = kSteel;
	for (float s : { -26.7f, -12.8f })
		b.turned({ s, 5.6f, 32.9f }, { s, 0.2f, 40.1f }, { { 0.0f, 0.95f }, { 0.85f, 0.95f }, { 0.86f, 1.3f }, { 1.0f, 1.3f } }, 10);
	b.rod({ -28.2f, 0.2f, 40.7f }, { -11.2f, 0.2f, 40.7f }, 0.8f, 10);
	if (!rocket)
		return;

	b.on(way.name[3], "ROCKET", way.follows);
	withTower();
	auto turn = [&](float z0, float z1, const Line &p, bool closed = false) { b.turned({ x, y, z0 }, { x, y, z1 }, p, 18, closed); };
	const Tint white = { 0.60f, 0.585f, 0.525f, 0.4f, 0.05f, Smooth }, green = { 0.205f, 0.27f, 0.12f, 0.45f, 0.05f, Painted }, black = { 0.10f, 0.105f, 0.09f, 0.5f, 0.1f, Smooth }; // as the one that flies away (FamModelsWorks.cpp)
	b.tint = green;
	turn(6.4f, 37.5f, { { 0.0f, 3.9f }, { 0.02f, 4.15f }, { 0.97f, 4.15f }, { 1.0f, 3.9f } });
	turn(37.5f, 50.5f, { { 0.0f, 3.9f }, { 0.24f, 3.2f }, { 1.0f, 3.0f } });
	b.tint = black;
	for (float z : { 16.1f, 28.9f, 40.5f })
		turn(z, z + 0.5f, { { 0.0f, z > 37.0f ? 3.3f : 4.22f }, { 1.0f, z > 37.0f ? 3.25f : 4.22f } });
	turn(50.5f, 59.1f, { { 0.0f, 3.0f }, { 0.04f, 3.12f }, { 0.96f, 2.95f }, { 1.0f, 2.8f } });
	b.tint = white;
	turn(59.1f, 70.0f, { { 0.0f, 2.8f }, { 0.12f, 2.75f }, { 0.13f, 2.6f }, { 0.55f, 1.35f }, { 0.9f, 0.4f }, { 1.0f, 0.06f } });
	b.tint = kSealRed;
	turn(59.5f, 60.2f, { { 0.0f, 2.86f }, { 1.0f, 2.84f } });
	b.tint = kGunmetal;
	turn(3.5f, 6.6f, { { 0.0f, 3.3f }, { 0.45f, 2.3f }, { 0.8f, 2.0f }, { 1.0f, 3.6f } }, true);
	b.tint = kSealRed;
	for (float s : { -1.0f, 1.0f })
		roundStar(b, { x, y, 22.5f }, kLeft, V3{ s, 0.0f, 0.0f }, 4.42f, 3.6f);
	b.on(way.name[4], "HOUSECOLOR05", way.follows);
	withTower();
	b.tint = kTeam;
	for (const P2 &at : { P2{ 35.4f, 4.35f }, P2{ 42.4f, 3.5f } })
		b.turned({ x, y, at.x }, { x, y, at.x + 2.4f }, { { 0.0f, at.y - 0.4f }, { 0.08f, at.y }, { 0.92f, at.y }, { 1.0f, at.y - 0.4f } }, 18, false);
	for (int i = 0; i < 4; ++i)
	{
		const float sx = i == 0 || i == 3 ? 0.70711f : -0.70711f, sy = i < 2 ? 0.70711f : -0.70711f;
		auto side = [&](float t) { auto p = [&](float r, float z) { return V3{ x + sx * r - sy * t, y + sy * r + sx * t, z }; }; return Ring{ p(3.9f, 5.0f), p(8.4f, 3.6f), p(8.4f, 9.4f), p(3.9f, 18.6f) }; };
		b.block({ side(-0.28f), side(0.28f) });
	}
}
// The three roofs of the hall, the one near the high end first; open, they lie one over the other below
// it (burnt, the game's own joints have then dropped into the hall, aslant).
void hallRoofs(Builder &b, const Stance &way, float half)
{
	static const char *const joint[3] = { "LINE38", "LINE37", "LINE13" };
	static const V3 slid[3] = { { 0.0f, -24.6f, 0.3f }, { 0.0f, -47.9f, 0.7f }, { 0.0f, -71.2f, 1.0f } };
	static const P2 at[3] = { { -41.73f, 24.72f }, { -41.47f, 25.13f }, { -41.30f, 25.78f } }, dropped[3] = { { -41.73f, 12.52f }, { -41.67f, 13.01f }, { -41.79f, 13.67f } };
	for (int i = 0; i < 3; ++i)
	{
		b.on(way.name[5 + i], joint[i], way.follows);
		const V3 from = V3{ -20.5f, 0.0f, 0.0f } + (way.up ? slid[i] : V3{ 0.0f, 0.0f, 0.0f });
		b.aim(from, 0.0f, 90.0f);
		if (way.up && b.wear == Ruined)
		{
			b.aim(from, 25.0f, 90.0f);
			const float y = from.y - at[i].x, z = from.z - at[i].y;
			b.origin = { from.x, dropped[i].x + 0.90631f * y - 0.42262f * z, dropped[i].y + 0.42262f * y + 0.90631f * z };
		}
		const float x0 = -17.5f + 23.55f * static_cast<float>(i);
		lid(b, x0, x0 + 23.45f, half, 22.3f, 4.9f, 0.9f, false);
	}
}
// What stands in the hall for good.
void launchFloor(Builder &b)
{
	const float x = -20.4f, y = -6.3f;
	b.tint = kCementGrey; // the block the rams stand on, and the ring under the missile
	b.box(-34.4f, -6.6f, 20.8f, 29.8f, 0.8f, 5.6f, 0.4f);
	b.tint = kHazard;
	b.box(-34.4f, -6.6f, 20.4f, 20.9f, 4.0f, 5.4f);
	b.tint = kChinaIron;
	b.turned({ x, y, 0.8f }, { x, y, 3.4f }, { { 0.0f, 6.4f }, { 0.8f, 6.0f }, { 1.0f, 5.4f }, { 1.0f, 3.8f }, { 0.1f, 3.4f } }, 16, false);
	for (float d : { -15.1f, 17.4f, 51.0f }) // lamps that warn of it: the game's own glow is round them
		for (float s : { -33.5f, -7.3f })
		{
			b.tint = kChinaIron;
			b.box(s < x ? s - 2.8f : s + 0.2f, s < x ? s - 0.2f : s + 2.8f, d - 0.5f, d + 0.5f, 20.6f, 21.6f, 0.1f);
			redLamp(b, { s, d, 21.6f }, 0.8f);
		}
}
// All of it that never moves; half: how wide the hall is.
void missileSilo(Builder &b, float half)
{
	beginChina(b);
	b.gives(-34.0f, 34.0f, 15.0f);
	b.gives(-8.0f, -40.0f, 14.0f);
	b.gives(30.0f, -38.0f, 9.0f);
	const float g = 0.9f, mid = -20.5f;
	auto along = [&] { b.aim({ mid, 0.0f, 0.0f }, 0.0f, 90.0f); }; // x runs along the hall, y to its back
	b.tint = kYard;
	b.plates = 2.6f;
	b.plate({ { -47.6f, -57.4f }, { 46.4f, -57.4f }, { 46.4f, -15.4f }, { 25.6f, -7.8f }, { 7.8f, -14.4f }, { 7.8f, 56.6f }, { -47.6f, 56.6f } }, 0.0f, g, 0.25f);
	b.plates = 1.25f;
	b.tint = { 0.40f, 0.15f, 0.11f, 0.85f, 0.0f, Marking, 0.40f, 0.395f, 0.345f }; // where nothing may stand
	outline(b, -0.6f, 5.6f, 4.4f, 41.4f, g + 0.05f, 0.75f);

	// The long hall: its walls open inside, three roofs that slide away under the high one.
	along();
	walls(b, { { -20.0f, -half }, { 54.4f, -half }, { 54.4f, half }, { -20.0f, half }, { -20.0f, half - 1.9f }, { 52.5f, half - 1.9f }, { 52.5f, 1.9f - half }, { -20.0f, 1.9f - half } }, g, 13.6f, 22.0f);
	b.tint = kPlaster;
	b.beam({ { -half, 21.8f }, { half, 21.8f }, { 0.0f, 26.6f } }, 52.5f, 54.4f);
	greenFrame(b, 54.3f, half, g, 21.6f, 5.8f, 1.8f);
	horn(b, { 54.6f, 0.0f, 28.0f }, kFore, 0.8f);
	b.tint = kFrameGreen; // posts between the bays
	for (float x : { 29.8f, 5.8f })
		for (float side : { -1.0f, 1.0f })
		{
			b.tint = kFrameGreen;
			b.box(x - 0.8f, x + 0.8f, side > 0.0f ? half : -half - 1.9f, side > 0.0f ? half + 1.9f : -half, g, 20.8f, 0.2f);
			horn(b, { x, side * (half + 0.6f), 20.9f }, { 0.0f, side, 0.0f }, 0.8f);
		}
	b.tint = kSealRed;
	b.starOn({ 54.4f, 0.0f, 19.2f }, kOnFront, kUp, 4.0f, 0.25f);
	b.tint = kWhiteTin;
	pipe(b, { { 55.6f, -2.2f, 25.0f }, { 55.6f, -8.2f, 22.4f }, { 55.6f, -8.2f, 14.6f }, { 56.6f, -8.2f, 14.0f }, { 56.6f, -8.2f, g } }, 0.42f, 8);
	barredRow(b, { 47.0f, -half, 18.0f }, kFore, { -10.4f, 0.0f, 0.0f }, 2, 2.6f, 2.6f);
	barredRow(b, { 47.0f, half, 18.0f }, kOnLeft, { -8.0f, 0.0f, 0.0f }, 5, 2.6f, 2.6f);
	b.tint = kDeckIron;
	b.box(-19.0f, 52.8f, 1.7f - half, half - 1.7f, g - 0.5f, 1.5f);

	// The high end of it.
	walls(b, rect(-50.4f, -17.6f, -19.9f, 19.9f), g, 13.6f, 25.0f);
	gable(b, -50.4f, -17.6f, 0.0f, 19.9f, 24.8f, 5.8f, 2.2f, 1.2f);
	b.tint = kSealRed;
	b.starOn({ -50.4f, 0.0f, 23.0f }, kOnBack, kUp, 4.0f, 0.25f);
	barredRow(b, { -46.0f, 19.9f, 19.4f }, kOnLeft, { 8.0f, 0.0f, 0.0f }, 4);
	barredRow(b, { -50.4f, -9.6f, 19.4f }, kOnBack, { 0.0f, 19.2f, 0.0f }, 2);
	b.level();
	b.tint = kTin; // three flues in the roof
	b.box(-14.6f, -10.6f, -35.2f, -25.8f, 26.0f, 32.4f, 0.25f);
	for (float y : { -33.4f, -30.5f, -27.6f })
	{
		b.tint = kChinaIron;
		b.turned({ -12.6f, y, 32.3f }, { -12.6f, y, 33.1f }, { { 0.0f, 1.15f }, { 1.0f, 1.15f }, { 1.0f, 0.85f }, { 0.0f, 0.85f } }, 10, false);
		b.tint = kBore;
		b.plate(around(-12.6f, y, 0.85f, 10), 32.2f, 32.5f);
	}

	// The guards' house: eight sides, a green door, two aerials.
	const float hx = 25.6f, hy = -33.1f;
	const Line house = around(hx, hy, 12.3f);
	walls(b, house, g, 7.6f, 19.2f);
	hipped(b, house, 19.0f, 4.2f, 3.0f, {}, false);
	b.tint = kChinaIron;
	b.turned({ hx, hy, 22.4f }, { hx, hy, 24.0f }, { { 0.0f, 1.6f }, { 0.5f, 1.5f }, { 1.0f, 0.6f } }, 8);
	for (const P2 &at : { P2{ 28.4f, -31.4f }, P2{ 22.4f, -33.8f } })
	{
		b.tint = kWhiteTin;
		b.turned({ at.x, at.y, 20.6f }, { at.x, at.y, at.x > hx ? 42.2f : 36.6f }, { { 0.0f, 0.8f }, { 0.12f, 0.8f }, { 0.13f, 0.5f }, { 0.4f, 0.42f }, { 0.41f, 0.26f }, { 1.0f, 0.1f } }, 6);
	}
	for (int i : { 0, 1, 3, 5, 7 })
	{
		b.aim({ hx, hy, 0.0f }, 0.0f, 45.0f * static_cast<float>(i));
		if (i == 0 || i == 5)
			barredRow(b, { 12.3f, -2.2f, 13.2f }, kOnFront, { 0.0f, 4.4f, 0.0f }, 2, 2.4f, 3.2f);
		else if (i != 3)
			barred(b, { 12.3f, 0.0f, 13.2f }, kOnFront, 2.6f, 3.2f);
	}
	b.level();
	b.tint = kGreyStone;
	b.box(hx - 6.0f, hx + 6.0f, hy + 12.0f, hy + 15.4f, g - 0.1f, g + 0.6f, 0.15f);
	b.tint = kTrim;
	for (float s : { -5.0f, 5.0f })
		b.box(hx + s - 0.8f, hx + s + 0.8f, hy + 12.2f, hy + 14.6f, g, 16.2f, 0.2f);
	b.box(hx - 6.0f, hx + 6.0f, hy + 12.0f, hy + 14.8f, 15.4f, 17.2f, 0.25f);
	ironDoor(b, { hx, hy + 13.4f, g + 0.4f }, kOnLeft, 7.6f, 13.4f);
	b.tint = kSealRed; // the mat before it
	b.plate(rect(21.2f, 29.8f, -17.6f, -9.8f), g - 0.1f, g + 0.3f);
	b.tint = kSealBlack;
	b.plate(rect(21.8f, 29.2f, -17.0f, -10.4f), g, g + 0.36f);
	b.tint = kGold;
	b.starOn({ 25.5f, -13.7f, g + 0.34f }, kOnLeft, kRight, 2.6f, 0.06f);

	// The passage to it.
	b.tint = kFieldStone;
	b.box(-2.0f, 14.6f, -41.2f, -25.2f, g - 0.3f, 7.6f);
	b.tint = kPlaster;
	b.box(-2.0f, 14.6f, -40.4f, -26.0f, 7.4f, 16.6f);
	b.tint = kChinaTin;
	b.slab({ { -1.0f, 16.4f }, { 14.4f, 16.0f }, { 14.4f, 16.8f }, { -1.0f, 17.8f } }, -42.0f, -24.4f);
	barred(b, { 5.6f, -26.0f, 12.0f }, kOnLeft, 2.8f, 3.2f);
	barred(b, { 5.6f, -40.4f, 12.0f }, kFore, 2.8f, 3.2f);

	// A cabinet of switches against the wall.
	b.tint = kChinaIron;
	b.box(-3.0f, 2.2f, -12.4f, 0.4f, g, 16.4f, 0.3f);
	for (float y : { -9.2f, -2.8f })
	{
		b.tint = kGrille;
		b.plaque({ 2.2f, y, 12.0f }, kOnFront, kUp, 4.6f, 5.6f, 0.1f);
		b.tint = kWhiteTin;
		for (float s : { -1.0f, 1.0f })
			bar(b, { 2.35f, y - 2.0f * s, 9.6f }, { 2.35f, y + 2.0f * s, 14.4f }, 0.24f);
		b.tint = kDarkTin;
		b.plaque({ 2.2f, y, 5.2f }, kOnFront, kUp, 4.8f, 6.0f, 0.2f, 0.08f);
	}

	// Warheads waiting outside, and two flasks of fuel in a cradle.
	b.tint = kPlank; b.tint.r *= 0.7f; b.tint.g *= 0.7f; b.tint.b *= 0.7f;
	b.box(12.4f, 23.2f, 25.8f, 36.6f, 0.0f, 0.7f, 0.1f);
	std::vector<Stamp> four;
	for (float x : { 0.0f, 4.7f })
		for (float y : { 0.0f, 4.4f })
			four.push_back({ b.part, { x, y, 0.0f } });
	b.stamps = four;
	auto shell = [&](float z0, float z1, const Line &p) { b.turned({ 15.5f, 29.0f, z0 }, { 15.5f, 29.0f, z1 }, p, 12); };
	b.tint = kOlive;
	shell(0.7f, 3.4f, { { 0.0f, 1.9f }, { 0.1f, 2.1f }, { 1.0f, 2.1f } });
	b.tint = { 0.21f, 0.215f, 0.22f, 0.5f, 0.2f, Painted };
	shell(3.4f, 8.4f, { { 0.0f, 1.95f }, { 1.0f, 1.95f } });
	b.tint = kWhiteTin;
	shell(8.4f, 18.8f, { { 0.0f, 2.1f }, { 0.1f, 2.1f }, { 0.11f, 1.85f }, { 0.35f, 1.6f }, { 0.7f, 0.85f }, { 0.95f, 0.2f }, { 1.0f, 0.05f } });
	b.tint = kSealRed;
	shell(9.6f, 10.2f, { { 0.0f, 1.95f }, { 0.1f, 2.0f }, { 0.9f, 1.95f }, { 1.0f, 1.8f } });
	b.use(kOlive);
	b.tint = { 0.19f, 0.235f, 0.115f, 0.45f, 0.1f, Painted };
	for (float x : { 14.7f, 21.6f })
	{
		b.turned({ x, 3.6f, 6.2f }, { x, 16.4f, 6.2f }, { { 0.0f, 2.4f }, { 0.06f, 3.1f }, { 0.94f, 3.1f }, { 1.0f, 2.4f } }, 14);
		b.tint = kChinaIron;
		b.turned({ x, 16.2f, 6.2f }, { x, 17.2f, 6.2f }, { { 0.0f, 1.9f }, { 0.6f, 1.9f }, { 0.61f, 0.9f }, { 1.0f, 0.9f } }, 10);
		b.tint = { 0.19f, 0.235f, 0.115f, 0.45f, 0.1f, Painted };
	}
	b.tint = kTin; b.tint.kind = Smooth;
	for (float y : { 6.0f, 13.8f })
		b.plate(rect(11.2f, 25.0f, y - 0.6f, y + 0.6f), 0.0f, 9.6f, 0.15f);

	palings(b, { -46.6f, 48.0f, g }, { -46.6f, -56.6f, g });
	palings(b, { -46.6f, -56.6f, g }, { 45.6f, -56.6f, g });
	palings(b, { 45.6f, -56.6f, g }, { 45.6f, -33.0f, g });
	palings(b, { -38.8f, 48.0f, g }, { -46.6f, 48.0f, g });
	slogan(b, { -47.2f, 22.0f, 6.4f }, kOnBack, kUp, 18.0f, 4.8f, "gsop", kSealBlack);
	slogan(b, { 24.0f, -57.2f, 6.4f }, kFore, kUp, 18.0f, 5.6f, "pwmk");
}
const float kHall = 17.4f;

void siloShut(Builder &b)
{
	missileSilo(b, kHall);
	hallRoofs(b, kLying, kHall);
}
// The missile has gone.
void siloOpen(Builder &b)
{
	missileSilo(b, kHall);
	launchFloor(b);
	launchGear(b, kRaised, false);
	hallRoofs(b, kRaised, kHall);
}
// The launch, where it begins with everything lying down.
void siloLaunch(Builder &b)
{
	missileSilo(b, kHall);
	launchFloor(b);
	launchGear(b, kLying, true);
	hallRoofs(b, kLying, kHall);
}
// The launch by day, which begins with everything raised, and the same in the snow, which does not: the
// game's parts tell which of them it is. Damaged ones never do.
void siloLaunchDay(Builder &b)
{
	missileSilo(b, kHall);
	launchFloor(b);
	Stance raised = kRaised, lying = kLying;
	raised.follows = "BOX1032";
	if (b.wear == Whole)
		lying.follows = "FENCE|MESH01";
	b.hidden = b.wear != Whole;
	launchGear(b, raised, true);
	hallRoofs(b, raised, kHall);
	b.hidden = false;
	launchGear(b, lying, true);
	hallRoofs(b, lying, kHall);
}

// ---- the defences

// The bunker: five sides, a footing of field stone, a slit all round under a lid of steel. armoured:
// the infantry general's, slabs of armour before its walls and a second skin on the lid.
void bunker(Builder &b, bool armoured)
{
	beginChina(b);
	b.metre = 0.2f;
	b.plates = 1.6f;
	b.gives(-9.0f, 9.0f, 9.0f);
	b.gives(6.0f, -11.0f, 8.0f);
	b.tint = kFieldStone;
	b.loft({ five(17.7f, -0.2f), five(16.0f, 3.2f) }, false);
	b.tint = kCementTan;
	b.loft({ five(16.4f, 3.0f), five(16.3f, 3.7f), five(15.9f, 4.0f) }, false);
	b.tint = kCementGrey;
	b.loft({ five(13.3f, 3.8f), five(12.1f, 8.2f) }, false);
	const Tint rim = { 0.17f, 0.075f, 0.055f, 0.8f, 0.1f, Smooth };
	b.tint = rim;
	b.loft({ five(12.4f, 8.0f), five(12.4f, 8.5f) }, true);
	b.tint = kBore;
	b.loft({ five(11.0f, 8.4f), five(11.0f, 10.0f) }, false, false);
	b.tint = kCementTan;
	b.loft({ five(12.2f, 9.9f), five(11.1f, 11.6f) }, true);
	b.tint = kTeam;
	b.loft({ five(11.0f, 11.3f), five(11.6f, 11.5f), five(11.5f, 12.4f), five(10.2f, 12.6f), five(10.1f, 11.6f) }, false, false);
	b.tint = kDomeSteel;
	b.loft({ five(10.3f, 11.6f), five(10.2f, 12.3f), five(5.6f, 14.2f), five(1.8f, 15.3f) }, false);
	b.tint = kChinaIron;
	b.turned({ 0.0f, 0.0f, 15.0f }, { 0.0f, 0.0f, 16.1f }, { { 0.0f, 1.9f }, { 0.6f, 1.9f }, { 1.0f, 1.3f } }, 10);
	for (int i = 0; i < 5; ++i)
	{
		const float a = 36.0f + 72.0f * static_cast<float>(i), k = 1.236068f;
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, a); // the corners: piers in the slit, seams on the lid
		b.tint = kCementTan;
		b.box(10.6f * k, 11.9f * k, -1.3f, 1.3f, 8.3f, 10.2f, 0.15f);
		b.tint = kChinaIron;
		bar(b, { 10.0f * k, 0.0f, 12.35f }, { 5.6f * k, 0.0f, 14.25f }, 0.28f);
		bar(b, { 5.6f * k, 0.0f, 14.25f }, { 1.8f * k, 0.0f, 15.35f }, 0.28f);
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 72.0f * static_cast<float>(i));
		b.tint = kSteel;
		b.stamps.clear();
		for (int n = 0; n < 5; ++n)
			b.stamps.push_back({ b.part, b.turnedTo({ 0.0f, 2.7f * static_cast<float>(n - 2), 0.0f }) });
		b.turned({ 9.2f, 0.0f, 12.6f }, { 9.35f, 0.0f, 13.1f }, { { 0.0f, 0.42f }, { 0.6f, 0.36f }, { 1.0f, 0.16f } }, 6);
		b.use(kCementTan);
		if (i == 0)
			continue;
		b.box(10.9f, 11.9f, -1.0f, 1.0f, 8.3f, 10.2f, 0.12f);
		b.tint = rim; // a loophole
		b.plaque({ 12.6f, 0.0f, 6.1f }, kOnFront, { -0.263f, 0.0f, 0.965f }, 5.4f, 2.0f, 0.3f, 0.1f);
		b.tint = kGrille;
		b.louvre({ 12.9f, 0.0f, 6.18f }, kOnFront, { -0.263f, 0.0f, 0.965f }, 4.6f, 1.2f, 2, 0.12f);
		b.tint = kChinaIron; // hooks to lift the lid by
		b.box(7.0f, 8.4f, -0.45f, 0.45f, 12.9f, 14.0f, 0.12f);
	}
	b.level();
	// The way in.
	b.use(kCementTan, true);
	b.slab({ { 10.0f, 0.0f }, { 19.4f, 0.0f }, { 15.4f, 11.2f }, { 9.6f, 11.8f } }, 3.3f, 5.3f, 0.2f);
	b.use(kCementTan);
	b.slab({ { 9.6f, 8.8f }, { 16.0f, 8.8f }, { 15.1f, 11.3f }, { 9.6f, 11.9f } }, -3.4f, 3.4f, 0.0f);
	b.tint = kGrille;
	b.slab({ { 11.0f, 0.0f }, { 17.6f, 0.0f }, { 14.6f, 9.0f }, { 11.0f, 9.0f } }, -3.4f, 3.4f);
	{
		const V3 up = unit(V3{ -3.0f, 0.0f, 9.0f }), out = unit(cross(kOnFront, up)), at = { 16.2f, 0.0f, 4.3f };
		b.tint = { 0.52f, 0.535f, 0.55f, 0.5f, 0.35f, Painted };
		for (float s : { -1.62f, 1.62f })
			b.plaque(at + V3{ 0.0f, s, 0.0f }, kOnFront, up, 3.05f, 8.7f, 0.3f, 0.1f);
		b.tint = kChinaIron;
		for (float z : { -3.0f, 0.2f, 3.2f })
			b.plaque(at + out * 0.28f + up * z, kOnFront, up, 6.2f, 0.45f, 0.16f, 0.05f);
		b.plaque(at + out * 0.3f + up * 0.2f, kOnFront, up, 1.5f, 1.1f, 0.35f, 0.1f);
		b.tint = kSealRed;
		b.starOn(at + out * 0.3f + up * 1.75f + V3{ 0.0f, -1.65f, 0.0f }, kOnFront, up, 0.95f, 0.08f);
	}
	b.tint = kFlagstone;
	b.box(17.0f, 20.4f, -4.0f, 4.0f, -0.2f, 0.45f, 0.12f);
	// Two pipes of the engine under it.
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 72.0f);
	b.tint = kTin; b.tint.kind = Smooth;
	for (float s : { 1.8f, -1.9f })
	{
		pipe(b, { { 11.8f, s, 6.4f }, { 16.0f, s, 6.6f }, { 18.2f, s, 5.0f }, { 18.8f, s, 2.4f }, { 18.9f, s, -0.2f } }, 1.15f, 10);
		b.turned({ 12.3f, s, 6.4f }, { 13.3f, s, 6.4f }, { { 0.0f, 1.7f }, { 1.0f, 1.6f } }, 10);
	}
	b.level();

	if (armoured)
	{
		b.tint = kArmourPlate;
		b.loft({ five(9.2f, 13.2f), five(9.2f, 14.0f), five(4.6f, 17.3f), five(0.9f, 20.0f) }, true);
		b.tint = kGunmetal;
		b.turned({ 0.0f, 0.0f, 19.6f }, { 0.0f, 0.0f, 20.7f }, { { 0.0f, 1.2f }, { 0.6f, 1.2f }, { 1.0f, 0.7f } }, 8);
		for (int i = 0; i < 5; ++i)
		{
			b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 36.0f + 72.0f * static_cast<float>(i));
			bar(b, { 9.2f * 1.236f, 0.0f, 14.0f }, { 4.6f * 1.236f, 0.0f, 17.35f }, 0.34f);
			bar(b, { 4.6f * 1.236f, 0.0f, 17.35f }, { 1.1f, 0.0f, 20.0f }, 0.3f);
			b.tint = kCementGrey; // the blocks the slabs lean on
			b.block({ rectAt(17.0f, 22.8f, -2.9f, 2.9f, -0.2f), rectAt(17.8f, 21.4f, -1.9f, 1.9f, 5.8f) });
			b.tint = kChinaIron;
			b.box(18.6f, 20.6f, -1.0f, 1.0f, 5.7f, 6.2f, 0.1f);
			b.tint = kGunmetal;
			if (i == 0)
				continue;
			b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 72.0f * static_cast<float>(i));
			b.tint = kArmourPlate;
			b.slab({ { 16.9f, 2.6f }, { 17.8f, 2.6f }, { 16.3f, 11.0f }, { 15.4f, 11.0f } }, -7.0f, 7.0f, 0.14f);
			const V3 up = unit(V3{ -1.5f, 0.0f, 8.4f }), out = unit(cross(kOnFront, up)), at = { 17.05f, 0.0f, 6.8f };
			b.tint = kGunmetal;
			b.stamps.clear();
			for (float y : { -5.9f, 0.0f, 5.9f })
				for (float z : { -3.5f, 3.4f })
					b.stamps.push_back({ b.part, b.turnedTo(V3{ 0.0f, y, 0.0f } + up * z) });
			b.turned(at, at + out * 0.4f, { { 0.0f, 0.55f }, { 0.5f, 0.55f }, { 1.0f, 0.3f } }, 6);
			b.use(kSealRed);
			if (i > 1) // (pipes come out in front of the first)
				b.starOn(at + out * 0.02f, kOnFront, up, 2.3f, 0.12f);
			b.tint = kIron; // struts to the wall
			for (float s : { -5.6f, 5.6f })
				bar(b, { 12.4f, s, 7.2f }, { 16.2f, s, 8.8f }, 0.32f);
			b.tint = kGunmetal;
		}
		b.level();
	}

	b.hidden = !b.manned;
	const float r = 19.2f, w = r * 0.7265f;
	for (int i = 0; i < 5; ++i)
	{
		const float a = 72.0f * static_cast<float>(i) * 0.0174533f, c = std::cos(a), s = std::sin(a), end = armoured ? w - 3.6f : w - 0.9f;
		auto at = [&](float d, float y) { return V3{ d * c - y * s, d * s + y * c, 0.0f }; };
		if (i == 0)
			for (float side : { -1.0f, 1.0f })
				bags(b, at(r, side * 6.6f), at(r, side * end), 4, 1.15f);
		else
		{
			bags(b, at(r, -end), at(r, end), 4, 1.15f);
			if (!armoured)
				bags(b, at(14.4f, -8.4f), at(14.4f, 8.4f), 2, 1.0f);
		}
		if (i == 2 || i == 3)
			b.mesh(at(r, -end) + kUp * 4.0f, at(r, end) + kUp * 4.0f, 2.4f, true);
	}
	b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 180.0f); // their flag
	b.tint = kWhiteTin;
	const float f = armoured ? 9.6f : 8.2f;
	b.turned({ f, 0.0f, 12.4f }, { f, 0.0f, 27.5f }, { { 0.0f, 0.7f }, { 0.05f, 0.7f }, { 0.06f, 0.32f }, { 0.97f, 0.24f }, { 0.975f, 0.45f }, { 1.0f, 0.2f } }, 6);
	b.tint = kTeam;
	b.block({ { { f + 0.2f, -0.08f, 21.2f }, { f + 0.2f, 0.08f, 21.2f }, { f + 0.2f, 0.08f, 26.8f }, { f + 0.2f, -0.08f, 26.8f } }, { { f + 4.2f, 0.45f, 20.9f }, { f + 4.2f, 0.61f, 20.9f }, { f + 4.2f, 0.61f, 26.4f }, { f + 4.2f, 0.45f, 26.4f } }, { { f + 8.2f, -0.2f, 21.0f }, { f + 8.2f, -0.04f, 21.0f }, { f + 8.2f, -0.04f, 26.5f }, { f + 8.2f, -0.2f, 26.5f } } });
	b.level();
	b.hidden = false;
}
void bunkerPlain(Builder &b) { bunker(b, false); }
void bunkerArmoured(Builder &b) { bunker(b, true); }

// Two Gatling guns on an arm that leans back, on a footing with five sides.
void gattling(Builder &b)
{
	beginChina(b);
	b.metre = 0.3f;
	b.plates = 1.0f;
	b.gives(-5.0f, 5.0f, 5.0f);
	b.tint = kFieldStone; b.tint.r *= 1.05f;
	b.loft({ five(7.9f, -0.1f), five(6.9f, 3.3f) }, false);
	b.tint = kCementTan;
	b.loft({ five(7.1f, 3.2f), five(7.1f, 3.8f) }, false);
	b.tint = kTeam;
	b.loft({ five(6.9f, 3.6f), five(7.35f, 3.7f), five(7.35f, 4.35f), five(6.3f, 4.55f), five(6.2f, 4.2f) }, false, false);
	b.tint = kOlive;
	b.plate(around(0.0f, 0.0f, 6.35f, 5), 4.1f, 5.3f, 0.2f);
	b.tint = kChinaIron;
	for (int i = 0; i < 5; ++i)
	{
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 36.0f + 72.0f * static_cast<float>(i));
		b.turned({ 6.5f, 0.0f, 5.2f }, { 6.5f, 0.0f, 5.7f }, { { 0.0f, 0.62f }, { 0.55f, 0.62f }, { 1.0f, 0.36f } }, 6);
	}
	b.level();
	b.turned({ 0.0f, 0.0f, 5.2f }, { 0.0f, 0.0f, 5.75f }, { { 0.0f, 3.3f }, { 0.6f, 3.3f }, { 1.0f, 3.0f } }, 18);
	b.tint = kDarkTin;
	for (float s : { -1.0f, 1.0f })
		b.box(2.6f, 4.8f, s * 3.6f - 0.9f, s * 3.6f + 0.9f, 5.2f, 5.75f, 0.12f);

	b.on("TURRET", "TURRET");
	b.tint = kChinaIron;
	b.turned({ 0.0f, 0.0f, 5.6f }, { 0.0f, 0.0f, 6.3f }, { { 0.0f, 2.8f }, { 0.7f, 2.8f }, { 1.0f, 2.5f } }, 16);
	b.tint = kOlive;
	b.slab({ { -2.3f, 6.0f }, { 2.2f, 6.0f }, { -1.0f, 11.6f }, { -2.4f, 14.2f }, { -4.2f, 14.6f }, { -6.9f, 12.8f } }, -1.4f, 1.4f, 0.18f);
	b.tint = kDarkTin; // slots down its front
	{
		const V3 up = unit(V3{ -3.2f, 0.0f, 5.6f });
		b.louvre(V3{ 0.75f, 0.0f, 8.6f } + unit(cross(kOnFront, up)) * 0.02f, kOnFront, up, 1.9f, 4.2f, 5, 0.18f);
	}
	b.tint = kOliveDark;
	for (float s : { -1.0f, 1.0f })
		b.plaque({ -2.0f, s * 1.4f, 9.8f }, s > 0.0f ? kOnLeft : kFore, kUp, { { -1.3f, -1.8f }, { 1.3f, -1.8f }, { 1.3f, 1.8f }, { -1.3f, 1.8f } }, 0.14f, 0.05f);
	b.on("BACK", "HOUSECOLOR03");
	b.tint = kTeam;
	{
		const V3 up = unit(V3{ 2.7f, 0.0f, 1.8f });
		b.plaque({ -5.62f, 0.0f, 13.72f }, kOnBack, up, 2.9f, 3.3f, 0.35f, 0.12f);
	}

	b.on("GUNS", "TURRETEL");
	b.tint = kChinaIron;
	b.box(-3.6f, -1.0f, -3.0f, 3.0f, 12.7f, 14.7f, 0.2f);
	b.tint = kDarkTin;
	b.plaque({ -2.3f, 0.0f, 14.7f }, kFore, kLeft, 1.8f, 4.0f, 0.12f, 0.05f);
	b.use(kWhiteTin, true);
	{
		auto pod = [&](float x, float k) { Ring r; for (int i = 0; i < 10; ++i) { const float a = 0.6283185f * (static_cast<float>(i) + 0.5f); r.push_back({ x, 4.8f + 2.35f * k * std::cos(a), 13.6f + 2.35f * k * std::sin(a) }); } return r; };
		b.block({ pod(-4.7f, 0.72f), pod(-4.3f, 0.96f), pod(-3.9f, 1.0f), pod(0.1f, 1.0f) });
		b.use(kGunmetal, true);
		b.block({ pod(0.0f, 1.05f), pod(0.75f, 1.05f), pod(1.0f, 0.86f) });
		b.block({ pod(-3.4f, 1.04f), pod(-3.0f, 1.04f) });
	}
	b.turned({ -4.6f, 4.8f, 13.6f }, { -5.3f, 4.8f, 13.6f }, { { 0.0f, 1.2f }, { 0.6f, 1.2f }, { 1.0f, 0.8f } }, 10);
	b.plaque({ -1.5f, 5.1f, 15.8f }, kFore, kLeft, 2.2f, 1.0f, 0.22f, 0.06f);
	b.use({ 0.40f, 0.385f, 0.17f, 0.55f, 0.1f, Smooth }, true); // boxes of ammunition, a cross pressed into each
	b.box(-4.6f, 0.2f, 4.2f, 8.1f, 7.9f, 12.0f, 0.22f);
	b.use(kOliveDark, true);
	b.plaque({ -2.2f, 8.1f, 9.95f }, kOnLeft, kUp, 3.8f, 3.2f, 0.06f);
	b.plaque({ 0.2f, 6.15f, 9.95f }, kOnFront, kUp, 2.9f, 3.2f, 0.06f);
	b.use({ 0.45f, 0.43f, 0.20f, 0.55f, 0.1f, Smooth }, true);
	for (float s : { -1.0f, 1.0f })
	{
		bar(b, { -3.8f, 8.15f, 9.95f - 1.3f * s }, { -0.6f, 8.15f, 9.95f + 1.3f * s }, 0.3f);
		bar(b, { 0.25f, 4.95f, 9.95f - 1.3f * s }, { 0.25f, 7.35f, 9.95f + 1.3f * s }, 0.28f);
	}
	b.use(kBronze, true); // the belts up to the guns
	b.block({ { { -3.0f, 2.8f, 10.4f }, { -1.2f, 2.8f, 10.4f }, { -1.2f, 4.4f, 10.2f }, { -3.0f, 4.4f, 10.2f } }, { { -3.0f, 2.6f, 12.4f }, { -1.2f, 2.6f, 12.4f }, { -1.2f, 3.6f, 12.4f }, { -3.0f, 3.6f, 12.4f } } });

	static const char *const barrels[2] = { "BARRELS01", "BARRELS02" }, *const ring[2] = { "HOUSECOLOR01", "HOUSECOLOR02" }, *const name[2] = { "BANDA", "BANDB" };
	for (int i = 0; i < 2; ++i)
	{
		const float y = i ? -4.55f : 4.45f, z = 13.57f;
		b.on(barrels[i], barrels[i]);
		b.stamps.clear();
		for (int k = 0; k < 6; ++k)
		{
			const float a = 1.0471976f * static_cast<float>(k);
			b.stamps.push_back({ b.part, { 0.0f, 1.12f * std::cos(a), 1.12f * std::sin(a) } });
		}
		b.tint = kSteel;
		b.turned({ 0.6f, y, z }, { 10.7f, y, z }, { { 0.0f, 0.46f }, { 0.94f, 0.44f }, { 0.945f, 0.54f }, { 1.0f, 0.54f }, { 1.0f, 0.3f }, { 0.97f, 0.0f } }, 8, false);
		b.use(kGunmetal);
		b.rod({ 0.6f, y, z }, { 9.8f, y, z }, 0.6f, 8);
		for (float x : { 3.6f, 6.2f })
			b.turned({ x, y, z }, { x + 0.45f, y, z }, { { 0.0f, 1.5f }, { 1.0f, 1.5f } }, 12);
		b.on(name[i], ring[i]);
		b.tint = kTeam;
		b.turned({ 8.3f, y, z }, { 9.6f, y, z }, { { 0.0f, 1.55f }, { 0.08f, 1.95f }, { 0.92f, 1.95f }, { 1.0f, 1.55f } }, 6);
	}
}

// The speaker tower: a mast of lattice, four green cloths, three horns on top.
void speakerTower(Builder &b)
{
	beginChina(b);
	b.metre = 0.2f;
	b.gives(7.4f, -7.0f, 4.2f); // (its foot only: the mast stays up)
	b.tint = kFieldStone;
	b.loft({ rectAt(-6.7f, 6.7f, -6.7f, 6.7f, -0.2f), rectAt(-6.3f, 6.3f, -6.3f, 6.3f, 1.5f) }, false);
	b.tint = kFlagstone;
	b.box(-6.5f, 6.5f, -6.5f, 6.5f, 1.4f, 2.1f, 0.18f);
	const Tint zinc = { 0.46f, 0.46f, 0.52f, 0.45f, 0.35f };
	const float foot = 3.9f, head = 1.75f, z0 = 2.0f, z1 = 49.4f;
	auto half = [&](float z) { return foot + (head - foot) * (z - z0) / (z1 - z0); };
	auto corner = [&](int i, float z) { const float h = half(z), sx = (i % 4 == 0 || i % 4 == 3) ? 1.0f : -1.0f, sy = (i % 4 < 2) ? 1.0f : -1.0f; return V3{ sx * h, sy * h, z }; };
	b.tint = zinc;
	for (int i = 0; i < 4; ++i)
	{
		b.turned(corner(i, z0), corner(i, z1), { { 0.0f, 0.5f }, { 1.0f, 0.38f } }, 6);
		b.tint = kChinaIron;
		b.box(corner(i, z0).x - 0.95f, corner(i, z0).x + 0.95f, corner(i, z0).y - 0.95f, corner(i, z0).y + 0.95f, z0 - 0.1f, z0 + 0.6f, 0.12f);
		b.tint = zinc;
		static const float rung[8] = { 5.2f, 11.8f, 18.2f, 24.4f, 30.4f, 36.4f, 42.2f, 47.8f };
		for (int k = 0; k < 8; ++k)
		{
			bar(b, corner(i, rung[k]), corner(i + 1, rung[k]), 0.32f);
			if (k < 7)
				bar(b, corner(i + (k & 1), rung[k]), corner(i + 1 - (k & 1), rung[k + 1]), 0.27f);
		}
	}
	b.tint = kTeam; // two boxes of amplifiers
	b.box(4.0f, 6.3f, -1.7f, 1.7f, 2.1f, 9.8f, 0.2f);
	b.box(-6.3f, -4.0f, -1.7f, 1.7f, 2.1f, 7.8f, 0.2f);
	b.tint = kGrille;
	b.louvre({ 6.3f, 0.0f, 7.2f }, kOnFront, kUp, 2.2f, 2.4f, 3, 0.14f);
	b.louvre({ -6.3f, 0.0f, 5.6f }, kOnBack, kUp, 2.2f, 2.2f, 3, 0.14f);
	ladder(b, { -1.0f, half(2.0f) + 0.5f, 2.0f }, { -0.4f, half(47.0f) + 0.5f, 47.0f }, kOnLeft, 1.5f);
	b.tint = kChinaIron;
	bar(b, { -9.9f, 0.0f, 29.1f }, { 9.9f, 0.0f, 29.1f }, 0.3f);
	bar(b, { 0.0f, -9.9f, 29.1f }, { 0.0f, 9.9f, 29.1f }, 0.3f);
	static const char *const cloth[4][3] = { { "BANNERA01", "BANNERA02", "BANNERA03" }, { "BANNERB01", "BANNERB02", "BANNERB03" }, { "BANNERC01", "BANNERC02", "BANNERC03" }, { "BANNERD01", "BANNERD02", "BANNERD03" } };
	const Tint green = { 0.20f, 0.29f, 0.08f, 0.8f, 0.0f, Smooth };
	hanging(b, { 3.8f, 0.0f, 28.9f }, { 5.9f, 0.0f, 0.0f }, { 0.0f, 0.0f, -10.6f }, cloth[0], green);
	hanging(b, { -9.7f, 0.0f, 28.9f }, { 5.9f, 0.0f, 0.0f }, { 0.0f, 0.0f, -10.6f }, cloth[1], green);
	hanging(b, { 0.0f, -9.6f, 28.9f }, { 0.0f, 5.9f, 0.0f }, { 0.0f, 0.0f, -10.6f }, cloth[2], green);
	hanging(b, { 0.0f, 3.8f, 28.9f }, { 0.0f, 5.9f, 0.0f }, { 0.0f, 0.0f, -10.6f }, cloth[3], green);
	speakers(b, { 0.0f, 0.0f, 50.3f }, 3.2f, 8.2f, 2.35f, 69.2f);
	redLamp(b, { 0.0f, 0.0f, 63.2f }, 0.55f);
}

// ---- walls and small things

// The pillar of a wall: field stones, a cap of planks over the team's slab.
void wallPillar(Builder &b)
{
	beginChina(b);
	b.metre = 0.2f;
	b.tint = kFieldStone;
	b.loft({ rectAt(-6.3f, 6.3f, -6.3f, 6.3f, -0.2f), rectAt(-5.8f, 5.8f, -5.8f, 5.8f, 13.8f) }, false);
	b.tint = kCementTan;
	b.loft({ rectAt(-6.6f, 6.6f, -6.6f, 6.6f, -0.2f), rectAt(-6.5f, 6.5f, -6.5f, 6.5f, 1.3f), rectAt(-6.1f, 6.1f, -6.1f, 6.1f, 1.7f) }, false, false);
	b.box(-6.2f, 6.2f, -6.2f, 6.2f, 13.6f, 14.5f, 0.15f);
	b.tint = kTeam;
	b.box(-7.1f, 7.1f, -7.1f, 7.1f, 14.4f, 15.7f, 0.2f);
	b.tint = kRoofBoards;
	const Line eave = rect(-5.9f, 5.9f, -5.9f, 5.9f);
	for (size_t i = 0; i < 4; ++i)
	{
		const P2 p = eave[i], q = eave[(i + 1) % 4];
		++b.shape;
		b.face({ { p.x, p.y, 16.2f }, { q.x, q.y, 16.2f }, { 0.0f, 0.0f, 20.6f } });
	}
	b.tint = kRoofEdge;
	b.loft({ flat(eave, 15.5f), flat(grown(eave, 0.15f), 15.5f), flat(grown(eave, 0.15f), 16.5f), flat(grown(eave, -0.3f), 16.6f) }, false, false);
	for (const P2 &p : eave)
		bar(b, { p.x, p.y, 16.2f }, { 0.0f, 0.0f, 20.7f }, 0.34f);
	b.tint = kHorn;
	b.turned({ 0.0f, 0.0f, 20.2f }, { 0.0f, 0.0f, 21.8f }, { { 0.0f, 0.8f }, { 0.4f, 0.85f }, { 1.0f, 0.15f } }, 8);
	b.tint = kSealRed;
	for (float a : { 0.0f, 90.0f, 180.0f, 270.0f })
	{
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, a);
		b.starOn({ 5.95f, 0.0f, 9.0f }, kOnFront, kUp, 2.2f, 0.2f);
	}
}
// What stretches between two of them: a wall with a walk on top, painted in the team's colour.
void wallLength(Builder &b)
{
	beginChina(b);
	b.metre = 0.2f;
	auto cut = [](float y0, float z0, float y1, float z1) { return Line{ { -y0, z0 }, { y0, z0 }, { y1, z1 }, { -y1, z1 } }; };
	b.tint = kFieldStone;
	b.beam(cut(5.5f, -0.2f, 4.8f, 8.9f), -5.0f, 5.0f);
	b.tint = kCementTan;
	b.beam(cut(5.0f, 8.8f, 5.0f, 9.4f), -5.0f, 5.0f);
	b.tint = kPlaster;
	b.beam(cut(4.6f, 9.3f, 4.5f, 11.3f), -5.0f, 5.0f);
	b.tint = kTeam;
	b.box(-5.0f, 5.0f, -2.6f, 2.6f, 11.2f, 11.6f);
	b.tint = kFlagstone;
	for (float s : { -3.6f, 3.6f })
		b.box(-5.0f, 5.0f, s - 1.35f, s + 1.35f, 11.1f, 12.4f, 0.12f);
}
// A trap: two trestles of burnt timber, a pole across them, a weight of iron hung between.
void trap(Builder &b)
{
	beginChina(b);
	b.metre = 0.2f;
	const Tint timber = { 0.25f, 0.24f, 0.225f, 0.85f, 0.0f, Wood };
	auto beam = [&](V3 from, V3 to, float w) {
		const V3 way = unit(to - from), up = unit(cross(way, kLeft)), side = kLeft * (w * 0.5f), tall = up * (w * 0.62f);
		b.tint = timber;
		b.block({ { from - side - tall, from + side - tall, from + side + tall, from - side + tall }, { to - side - tall, to + side - tall, to + side + tall, to - side + tall } });
		b.tint = kChinaIron; // a band of iron at each end
		for (float k : { 0.08f, 0.9f })
		{
			const V3 c = from + (to - from) * k, d = way * 0.35f;
			b.block({ { c - side * 1.12f - tall * 1.1f, c + side * 1.12f - tall * 1.1f, c + side * 1.12f + tall * 1.1f, c - side * 1.12f + tall * 1.1f }, { c + d - side * 1.12f - tall * 1.1f, c + d + side * 1.12f - tall * 1.1f, c + d + side * 1.12f + tall * 1.1f, c + d - side * 1.12f + tall * 1.1f } });
		}
	};
	for (float y : { -6.6f, 5.0f })
	{
		beam({ 4.7f, y + 0.8f, 0.3f }, { -0.4f, y + 0.8f, 8.0f }, 1.5f);
		beam({ -4.7f, y - 0.8f, 0.3f }, { 0.4f, y - 0.8f, 8.0f }, 1.5f);
		beam({ -1.2f, y + 0.8f, 7.0f }, { 8.2f, y + 0.8f, 10.4f }, 1.5f);
		beam({ 1.2f, y - 0.8f, 7.0f }, { -8.2f, y - 0.8f, 10.4f }, 1.5f);
	}
	b.tint = { 0.40f, 0.29f, 0.18f, 0.85f, 0.0f, Wood };
	b.turned({ 0.0f, -8.4f, 7.2f }, { 0.0f, 7.4f, 7.2f }, { { 0.0f, 0.7f }, { 0.02f, 0.85f }, { 0.98f, 0.85f }, { 1.0f, 0.7f } }, 10);
	b.tint = { 0.52f, 0.45f, 0.30f, 0.9f, 0.0f, Smooth }; // rope round it
	for (float y : { -3.6f, -0.7f, 2.0f })
		b.turned({ 0.0f, y - 0.5f, 7.2f }, { 0.0f, y + 0.5f, 7.2f }, { { 0.0f, 1.0f }, { 0.5f, 1.1f }, { 1.0f, 1.0f } }, 10);
	b.tint = kGunmetal;
	bar(b, { 0.0f, -0.7f, 6.4f }, { 0.0f, -0.7f, 2.8f }, 0.2f);
	b.tint = { 0.22f, 0.235f, 0.23f, 0.6f, 0.5f, Bare, 0.36f, 0.16f, 0.09f, 0.0f, 0.4f };
	b.beam({ { -3.6f, 0.5f }, { 2.2f, 0.5f }, { 2.2f, 1.3f }, { -0.1f, 3.0f }, { -1.3f, 3.0f }, { -3.6f, 1.3f } }, -1.3f, 1.3f, 0.15f);
	for (float y : { -2.8f, -1.4f, 0.0f, 1.4f }) // spikes under it
		b.turned({ 0.0f, y, 0.7f }, { 0.0f, y, -0.3f }, { { 0.0f, 0.35f }, { 1.0f, 0.05f } }, 5);
}
// The cloth on a building that China took: a star in a wreath on the team's colour.
void takenFlag(Builder &b)
{
	beginChina(b);
	b.metre = 0.4f;
	const struct { const char *joint; P2 from, to; } piece[3] = { { "HOUSECOLOR07", { 12.6f, 58.9f }, { 17.4f, 57.5f } }, { "HOUSECOLOR09", { 17.4f, 57.5f }, { 21.5f, 55.7f } }, { "HOUSECOLOR08", { 21.5f, 55.7f }, { 25.6f, 55.1f } } };
	for (int i = 0; i < 3; ++i)
	{
		b.on(piece[i].joint, piece[i].joint, piece[i].joint);
		const P2 p = piece[i].from, q = piece[i].to;
		b.tint = kTeam;
		b.plate({ { p.x, p.y - 0.08f }, { q.x, q.y - 0.08f }, { q.x, q.y + 0.08f }, { p.x, p.y + 0.08f } }, 22.0f, 30.4f);
		if (i != 1)
			continue;
		const V3 way = unit(V3{ q.x - p.x, q.y - p.y, 0.0f }), m = { (p.x + q.x) * 0.5f, (p.y + q.y) * 0.5f, 26.2f };
		for (float side : { -1.0f, 1.0f })
			seal(b, m + unit(cross(way * side, kUp)) * 0.02f, way * side, kUp, 2.6f);
	}
}
// A small guard house, where the game has nothing but a block to stand for one.
void guardHouse(Builder &b)
{
	beginChina(b);
	b.gives(9.0f, 9.0f, 6.0f);
	b.tint = kYard;
	b.box(-16.3f, 15.9f, -16.9f, 17.3f, -0.2f, 1.5f, 0.2f);
	const Line plan = around(-0.2f, 0.2f, 12.0f);
	walls(b, plan, 1.5f, 8.4f, 17.0f);
	hipped(b, plan, 17.0f, 7.6f, 3.0f, {});
	b.tint = kHorn;
	b.turned({ -0.2f, 0.2f, 24.0f }, { -0.2f, 0.2f, 28.0f }, { { 0.0f, 1.3f }, { 0.4f, 1.2f }, { 0.5f, 0.5f }, { 1.0f, 0.1f } }, 8);
	for (int i = 0; i < 8; ++i)
	{
		b.aim({ -0.2f, 0.2f, 0.0f }, 0.0f, 45.0f * static_cast<float>(i));
		if (i == 0)
			ironDoor(b, { 13.0f, 0.0f, 1.5f }, kOnFront, 6.0f, 10.0f);
		else if (i & 1)
			barred(b, { 12.0f, 0.0f, 12.8f }, kOnFront);
		else
		{
			b.tint = kSealRed;
			b.starOn({ 12.0f, 0.0f, 12.8f }, kOnFront, kUp, 2.0f, 0.2f);
		}
	}
	b.level();
}
}

const std::vector<Design> &designsChinaDefences()
{
	static const std::vector<Design> s_designs = {
		bright(1.67f, { "nbintcnt", { "nbintcnt_a2" }, {}, {}, internetCentre, false, true, 4096u }),
		bright(1.66f, { "nbintcnt_a2f", {}, {}, {}, internetOpen, false, true, 4096u }),
		bright(1.72f, { "nbintcnt_ab", {}, {}, {}, dishesRising, false, true, 1024u }),
		bright(1.72f, { "nbintcnt_ac", {}, {}, {}, dishesUp, false, true, 1024u }),
		bright(1.76f, { "nbintcnt_af", {}, {}, {}, mastRising, false, true, 2048u }),
		bright(1.76f, { "nbintcnt_ag", {}, {}, {}, mastUp, false, true, 2048u }),
		bright(0.63f, { "nbintcnt_f", {}, {}, {}, coolerFan, false, true, 512u }),
		bright(1.72f, { "nbpcenter", {}, {}, {}, propaganda, false, true, 4096u }),
		bright(0.78f, { "nbpcenter_a1", {}, {}, {}, studioDoor, false, true, 1024u }),
		bright(1.63f, { "nbnmissle", {}, {}, {}, siloShut, false, true, 4096u }),
		bright(1.65f, { "nbnmissle_a2", {}, {}, {}, siloLaunchDay, false, true, 4096u }),
		bright(1.65f, { "nbnmissle_a2n", {}, {}, {}, siloLaunch, false, true, 4096u }),
		bright(1.65f, { "nbnmissle_a3", {}, {}, {}, siloOpen, false, true, 4096u }),
		bright(1.60f, { "nbbunker", {}, {}, {}, bunkerPlain, false, true, 2048u }),
		bright(1.70f, { "nbbunkeri", {}, {}, {}, bunkerArmoured, false, true, 2048u }),
		bright(1.59f, { "nbgattling", {}, {}, {}, gattling, false, true, 2048u }),
		bright(1.47f, { "nbptower", {}, {}, {}, speakerTower, false, true, 2048u }),
		bright(1.43f, { "nbwall02x", {}, {}, {}, wallPillar, false, true, 1024u }),
		bright(1.51f, { "nbwall02y", {}, {}, {}, wallLength, false, true, 1024u }),
		bright(1.33f, { "nbwall", {}, {}, {}, trap, false, true, 1024u }),
		bright(1.05f, { "ocflagcha", {}, {}, {}, takenFlag, false, true, 512u }),
		bright(1.70f, { "tempbldgsm", {}, {}, {}, guardHouse, false, true, 1024u }),
	};
	return s_designs;
}

}
}
}
