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

// FILE: FamModelsStreetProps.cpp ///////////////////////////////////////////////////
// Fire & Manoeuvre: what stands in the streets; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 24/12/2026 New models: what stands in the streets.
#include "FamModelKitTowns.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// ---- what many of them are put together from ----------------------------------------------------

const Tint kLampIron = { 0.055f, 0.060f, 0.075f, 0.45f, 0.3f }, kGalvanised = { 0.50f, 0.51f, 0.50f, 0.5f, 0.35f }, kOldPole = { 0.33f, 0.17f, 0.12f, 0.88f, 0.0f, Wood }, kSignWhite = { 0.80f, 0.79f, 0.75f, 0.55f }, kSignRed = { 0.56f, 0.07f, 0.06f, 0.5f }, kSignBlue = { 0.06f, 0.12f, 0.42f, 0.5f },
	kInk = { 0.045f, 0.045f, 0.05f, 0.7f }, kMilkGlass = { 0.78f, 0.77f, 0.70f, 0.12f }, kFooting = { 0.44f, 0.43f, 0.40f, 0.9f, 0.0f, Concrete }, kSignal = { 0.72f, 0.47f, 0.07f, 0.5f }, kFadedSign = { 0.62f, 0.55f, 0.47f, 0.8f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.40f }, kFadedRed = { 0.40f, 0.14f, 0.09f, 0.8f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f };
const V3 kLamplight = { 1.0f, 0.90f, 0.62f }, kColdLight = { 0.86f, 0.94f, 1.0f };

bool hit(const Builder &b) { return b.wear != Whole; }
Tint shade(Tint t, float k) { t.r *= k; t.g *= k; t.b *= k; return t; }
Tint plain(float r, float g, float b, float rough = 0.6f) { return { r, g, b, rough }; }
Tint wood(float r, float g, float b) { return { r, g, b, 0.86f, 0.0f, Wood }; }
float chance(int a, int c) { const float s = std::sin(static_cast<float>(a) * 12.9898f + static_cast<float>(c) * 78.233f) * 43758.547f; return s - std::floor(s); }
void prop(Builder &b, float metre = 0.13f, const char *joint = "")
{
	b.metre = metre;
	b.plates = 1.25f;
	b.on("BODY", joint);
}
// While it lives, what is drawn stands or lies by itself round that point, turned as with aim(): so
// it can have been knocked over, and does not sag with the rest.
struct Loose
{
	Builder &b;
	bool structure, rooted;
	V3 ax, ay, az, origin;
	Loose(Builder &of, V3 at, float up = 0.0f, float left = 0.0f, float roll = 0.0f) : b(of), structure(of.structure), rooted(of.rooted), ax(of.ax), ay(of.ay), az(of.az), origin(of.origin)
	{
		b.structure = b.rooted = false;
		b.aim(at, up, left, roll);
	}
	~Loose() { b.structure = structure; b.rooted = rooted; b.ax = ax; b.ay = ay; b.az = az; b.origin = origin; }
	Loose(const Loose &) = delete;
	Loose &operator=(const Loose &) = delete;
};
template <class F> void glowing(Builder &b, V3 color, F draw)
{
	const bool rooted = b.rooted, loose = b.loose;
	b.loose = true; // (light throws no shade on what shines)
	shining(b, color, [&] { b.rooted = rooted; draw(); });
	b.loose = loose;
}
// What is drawn between two of these is only there if it was hit, or only if not.
template <class F> void when(Builder &b, bool there, F draw)
{
	const bool was = b.hidden, loose = b.loose;
	b.hidden = was || !there;
	b.loose = loose || b.hidden; // (what is not there throws no shade)
	draw();
	b.hidden = was;
	b.loose = loose;
}
void strut(Builder &b, V3 from, V3 to, float w, float d)
{
	const V3 a = unit(to - from), side = std::fabs(a.z) > 0.95f ? kLeft : unit(cross(kUp, a)), over = cross(a, side);
	auto ring = [&](V3 at) { return Ring{ at - side * (w * 0.5f) - over * (d * 0.5f), at + side * (w * 0.5f) - over * (d * 0.5f), at + side * (w * 0.5f) + over * (d * 0.5f), at - side * (w * 0.5f) + over * (d * 0.5f) }; };
	b.block({ ring(from), ring(to) });
}
Line disc(float r, int n = 10, float x = 0.0f, float y = 0.0f) { return around(x, y, r, n, 90.0f); }
Line oblong(float w, float h) { return { { -w * 0.5f, -h * 0.5f }, { w * 0.5f, -h * 0.5f }, { w * 0.5f, h * 0.5f }, { -w * 0.5f, h * 0.5f } }; }
// A thin plate to be seen from both sides, its middle there.
void leaf(Builder &b, V3 at, V3 right, V3 up, const Line &shape, float thick)
{
	const V3 r = unit(right), u = unit(up), out = unit(cross(r, u)) * (thick * 0.5f);
	auto ring = [&](V3 off) { Ring q; for (P2 p : shape) q.push_back(at + r * p.x + u * p.y + off); return q; };
	b.block({ ring(out * -1.0f), ring(out) });
}
// Cloth or tin of no thickness worth telling, through these corners, seen from both sides.
void film(Builder &b, const Ring &corners)
{
	++b.shape;
	b.face(corners);
	b.face(Ring(corners.rbegin(), corners.rend()));
}
// Posts, bars and the like, one after another through these points.
void tube(Builder &b, const Ring &way, float r, int sides = 6)
{
	for (size_t i = 0; i + 1 < way.size(); ++i)
		b.rod(way[i], way[i + 1] + unit(way[i + 1] - way[i]) * (i + 2 < way.size() ? r * 0.4f : 0.0f), r, sides);
}
// Letters of straight strokes: each a few lines through points of a grid three wide and five high.
const char *strokesOf(char c)
{
	switch (c)
	{
	case 'A': return "0003142320 0222"; case 'B': return "0004142312 0212211000"; case 'C': return "24040020"; case 'D': return "00041423211000"; case 'E': return "24040020 0212"; case 'F': return "240400 0212";
	case 'G': return "240400202212"; case 'H': return "0004 2024 0222"; case 'I': return "1014"; case 'J': return "24200001"; case 'K': return "0004 240220"; case 'L': return "040020"; case 'M': return "0004122420";
	case 'N': return "00042024"; case 'O': case '0': return "0004242000"; case 'P': return "0004242202"; case 'R': return "0004242202 1220"; case 'S': case '5': return "240402222000"; case 'T': return "0424 1410"; case 'U': return "04002024";
	case 'V': return "041024"; case 'W': return "0400122024"; case 'X': return "0024 0420"; case 'Y': return "041224 1210"; case 'Z': return "04240020"; case '1': return "101403"; case '2': return "042422020020"; case '3': return "04242000 0222";
	case '4': return "040222 2420"; case '6': return "240400202202"; case '7': return "042410"; case '8': return "0004242000 0222"; case '9': return "220204242000"; case '!': return "1412 1010"; case '-': return "0222"; case '>': return "0222 132211"; default: return "";
	}
}
// at: the middle of the line; bold: how broad a stroke is to the height.
void letters(Builder &b, V3 at, V3 right, V3 up, float h, const char *text, float bold = 0.17f)
{
	const V3 x = unit(right), y = unit(up), out = unit(cross(x, y));
	const float wide = h * 0.56f, step = h * 0.80f, n = static_cast<float>(std::char_traits<char>::length(text));
	++b.shape;
	for (int i = 0; text[i] != '\0'; ++i)
	{
		const V3 o = at + x * (step * (static_cast<float>(i) - (n - 1.0f) * 0.5f) - wide * 0.5f) - y * (h * 0.5f) + out * 0.05f;
		const char *s = strokesOf(text[i]);
		for (size_t k = 0; s[k] != '\0' && s[k + 1] != '\0'; k += 2)
		{
			if (s[k] == ' ')
				++k;
			if (s[k + 2] == '\0' || s[k + 2] == ' ')
				continue;
			auto point = [&](size_t j) { return o + x * (wide * 0.5f * static_cast<float>(s[j] - '0')) + y * (h * 0.25f * static_cast<float>(s[j + 1] - '0')); };
			const V3 p = point(k), q = point(k + 2), way = unit(q - p) * (h * bold * 0.5f), over = unit(cross(out, way)) * (h * bold * 0.5f);
			b.face({ p - way - over, q + way - over, q + way + over, p - way + over });
		}
	}
}
// Lines of print too small to read.
void print(Builder &b, V3 at, V3 right, V3 up, float w, float h, int lines)
{
	const V3 x = unit(right), y = unit(up), out = unit(cross(x, y)) * 0.05f;
	const float step = h / static_cast<float>(lines);
	++b.shape;
	for (int i = 0; i < lines; ++i)
	{
		const float k = 0.62f + 0.36f * chance(lines + 3, i), z = h * 0.5f - step * (static_cast<float>(i) + 0.5f);
		const V3 o = at + out + y * z - x * (w * 0.5f);
		b.face({ o - y * (step * 0.24f), o + x * (w * k) - y * (step * 0.24f), o + x * (w * k) + y * (step * 0.24f), o + y * (step * 0.24f) });
	}
}
// A sign on a plate: its back bare tin, its front a rim and a field.
void tablet(Builder &b, V3 at, V3 right, V3 up, const Line &shape, Tint rim, Tint field, float edge, Tint back = kGalvanised)
{
	const V3 out = unit(cross(right, up));
	b.tint = back;
	leaf(b, at, right, up, shape, 0.24f);
	b.tint = rim;
	b.plaque(at + out * 0.12f, right, up, shape, 0.07f);
	b.tint = field;
	b.plaque(at + out * 0.19f, right, up, grown(shape, -edge), 0.05f);
}
// The glass of a lantern, widening upwards, in an iron frame under a cap. at: the middle of its foot.
void lanternHead(Builder &b, V3 at, float r0, float r1, float h, int sides, Tint iron, Tint glass, float cap)
{
	auto ring = [&](float r, float z) { return flat(around(at.x, at.y, r, sides), at.z + z); };
	b.tint = iron;
	b.plate(around(at.x, at.y, r0 * 1.15f, sides), at.z - 0.25f, at.z + 0.05f);
	b.tint = glass;
	b.loft({ ring(r0, 0.0f), ring(r1, h) }, false, false);
	glowing(b, kLamplight, [&] { b.loft({ ring(r0 + 0.05f, 0.05f), ring(r1 + 0.05f, h - 0.05f) }, false, false); });
	b.tint = iron;
	const Ring low = ring(r0 * 1.04f, 0.0f), high = ring(r1 * 1.04f, h);
	for (size_t i = 0; i < low.size(); ++i)
		bar(b, low[i], high[i], r1 * 0.10f);
	b.loft({ ring(r1 * 1.05f, h - 0.05f), ring(r1 * 1.30f, h), ring(r1 * 1.30f, h + cap * 0.12f), ring(r1 * 0.45f, h + cap * 0.62f), ring(r1 * 0.12f, h + cap * 0.70f), ring(r1 * 0.10f, h + cap) }, true, true);
}

// ---- lamps --------------------------------------------------------------------------------------

void lampVictorian(Builder &b)
{
	prop(b);
	const Loose stands(b, {}, hit(b) ? 5.0f : 0.0f, 0.0f, hit(b) ? 3.0f : 0.0f);
	b.tint = kLampIron;
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 18.6f }, { { 0.0f, 1.35f }, { 0.03f, 1.35f }, { 0.045f, 1.12f }, { 0.22f, 1.05f }, { 0.25f, 1.25f }, { 0.27f, 1.2f }, { 0.30f, 0.62f }, { 0.52f, 0.52f }, { 0.53f, 0.74f }, { 0.55f, 0.74f }, { 0.56f, 0.50f }, { 0.93f, 0.44f }, { 0.96f, 0.8f }, { 1.0f, 0.9f } }, 10);
	bar(b, { 0.0f, -1.7f, 16.4f }, { 0.0f, 1.7f, 16.4f }, 0.17f); // to lean the ladder on
	lanternHead(b, { 0.0f, 0.0f, 18.7f }, 0.70f, 1.15f, 2.4f, 4, kLampIron, kMilkGlass, 1.6f);
}
// A stone post like a column, a flame of yellow glass on it that burns by day and night.
void lampFlame(Builder &b)
{
	prop(b);
	const Tint stone = { 0.215f, 0.205f, 0.25f, 0.75f, 0.0f, Plaster };
	const float x = 0.4f;
	b.tint = stone;
	b.loft({ flat(around(x, 0.0f, 1.3f, 8), 0.0f), flat(around(x, 0.0f, 1.3f, 8), 0.6f), flat(around(x, 0.0f, 0.85f, 8), 1.4f), flat(around(x, 0.0f, 0.62f, 8), 2.0f), flat(around(x, 0.0f, 0.52f, 8), 7.8f), flat(around(x, 0.0f, 0.95f, 8), 8.1f), flat(around(x, 0.0f, 0.95f, 8), 8.5f), flat(around(x, 0.0f, 0.5f, 8), 8.9f), flat(around(x, 0.0f, 0.5f, 8), 12.3f), flat(around(x, 0.0f, 1.3f, 8), 13.4f), flat(around(x, 0.0f, 1.35f, 8), 13.9f) }, true, true);
	const Line flame = { { 0.0f, 0.55f }, { 0.12f, 0.95f }, { 0.32f, 1.25f }, { 0.55f, 1.0f }, { 0.80f, 0.45f }, { 1.0f, 0.0f } };
	b.tint = { 0.98f, 0.88f, 0.20f, 0.12f };
	b.turned({ x, 0.0f, 13.9f }, { x, 0.0f, 18.3f }, flame, 8, false);
	Aside aside(b);
	b.on("FLAME", "PMLAMPB01", nullptr, Light);
	b.tint = { 1.0f, 0.87f, 0.16f, 0.9f, 0.0f, Glow };
	Line shell = flame;
	for (P2 &p : shell)
		p.y += 0.06f;
	b.turned({ x, 0.0f, 13.9f }, { x, 0.0f, 18.42f }, shell, 8, false);
}
// The upper part of a pole and what is on it: broken over at that height if it was hit.
template <class F> void snapped(Builder &b, V3 at, float up, float left, F draw)
{
	const Loose upper(b, at, hit(b) ? up : 0.0f, hit(b) ? left : 0.0f);
	draw();
}
void splinters(Builder &b, V3 at, float r)
{
	when(b, hit(b), [&] {
		const bool was = b.loose;
		b.loose = true;
		b.tint = wood(0.66f, 0.50f, 0.32f);
		for (int i = 0; i < 5; ++i)
		{
			const float a = 1.2566371f * static_cast<float>(i);
			b.turned(at + V3{ r * 0.6f * std::cos(a), r * 0.6f * std::sin(a), -0.6f }, at + V3{ r * 0.8f * std::cos(a), r * 0.8f * std::sin(a), 1.2f + 1.4f * chance(3, i) }, { { 0.0f, r * 0.32f }, { 1.0f, 0.0f } }, 4, false);
		}
		b.loose = was;
	});
}
// A lamp like a flat hood at the end of an arm. out: the way it points.
void cobraHead(Builder &b, V3 at, V3 out, float l, float w, Tint tin)
{
	const V3 x = unit(out), y = unit(cross(kUp, x));
	auto ring = [&](float t, float k, float low, float high) { const V3 c = at + x * (l * t); return Ring{ c - y * (w * k) + kUp * low, c + y * (w * k) + kUp * low, c + y * (w * k * 0.7f) + kUp * high, c - y * (w * k * 0.7f) + kUp * high }; };
	b.tint = tin;
	b.block({ ring(-0.08f, 0.3f, -w * 0.18f, w * 0.22f), ring(0.12f, 0.45f, -w * 0.30f, w * 0.32f), ring(0.40f, 0.5f, -w * 0.38f, w * 0.40f), ring(0.92f, 0.42f, -w * 0.30f, w * 0.20f), ring(1.0f, 0.25f, -w * 0.2f, w * 0.05f) });
	const Ring glass = { at + x * (l * 0.40f) + y * (w * 0.36f), at + x * (l * 0.92f) + y * (w * 0.30f), at + x * (l * 0.92f) - y * (w * 0.30f), at + x * (l * 0.40f) - y * (w * 0.36f) };
	Ring low;
	for (V3 p : glass)
		low.push_back(p - kUp * (w * 0.62f));
	b.tint = kMilkGlass;
	b.block({ glass, low }, false, true);
	glowing(b, kLamplight, [&] {
		Ring g0, g1;
		for (size_t i = 0; i < 4u; ++i)
		{
			const V3 m = at + x * (l * 0.66f);
			g0.push_back(m + (glass[i] - m) * 1.05f - kUp * (w * 0.34f));
			g1.push_back(m + (low[i] - m) * 1.03f - kUp * 0.03f);
		}
		b.block({ g0, g1 }, false, true);
	});
}
void lampAsian(Builder &b)
{
	prop(b);
	b.tint = kOldPole;
	b.turned({}, { 0.0f, 0.0f, 14.2f }, { { 0.0f, 1.2f }, { 1.0f, 1.02f } }, 8);
	splinters(b, { 0.0f, 0.0f, 14.2f }, 0.9f);
	snapped(b, { 0.0f, 0.0f, 14.0f }, -17.0f, 0.0f, [&] {
		b.tint = kOldPole;
		b.turned({}, { 0.0f, 0.0f, 24.8f }, { { 0.0f, 1.02f }, { 0.985f, 0.88f }, { 1.0f, 0.6f } }, 8);
		b.tint = kGalvanised;
		for (float z : { 20.0f, 23.0f })
			b.turned({ 0.0f, 0.0f, z }, { 0.0f, 0.0f, z + 0.5f }, { { 0.0f, 1.08f }, { 1.0f, 1.08f } }, 8, false);
		tube(b, { { 0.0f, -0.7f, 20.2f }, { 0.0f, -4.4f, 22.4f }, { 0.0f, -9.4f, 23.6f } }, 0.36f);
		tube(b, { { 0.0f, -0.7f, 23.2f }, { 0.0f, -4.4f, 23.5f }, { 0.0f, -9.4f, 23.7f } }, 0.22f, 5);
		cobraHead(b, { 0.0f, -9.2f, 23.6f }, kRight, 5.0f, 2.5f, kGalvanised);
	});
}
// A bell of tin with a bulb under it, hanging from a point.
void bellLamp(Builder &b, V3 at, float r, float h, Tint tin)
{
	b.tint = tin;
	b.turned(at, at - kUp * h, { { 0.0f, r * 0.2f }, { 0.25f, r * 0.26f }, { 0.36f, r * 0.55f }, { 1.0f, r }, { 1.0f, r * 0.9f }, { 0.55f, r * 0.45f } }, 10, false);
	b.tint = kMilkGlass;
	const Line bulb = { { 0.0f, r * 0.42f }, { 0.6f, r * 0.5f }, { 1.0f, 0.0f } };
	b.turned(at - kUp * (h * 0.55f), at - kUp * (h * 1.22f), bulb, 8, false);
	glowing(b, kLamplight, [&] {
		b.turned(at - kUp * (h * 0.56f), at - kUp * (h * 1.26f), { { 0.0f, r * 0.46f }, { 0.6f, r * 0.54f }, { 1.0f, 0.0f } }, 8, false);
		b.turned(at - kUp * (h * 0.86f), at - kUp * (h * 1.02f), { { 0.0f, r * 0.98f }, { 0.1f, r * 1.05f }, { 1.0f, r * 1.05f } }, 10, false); // seen from above, its rim
	});
}
void lampOld(Builder &b)
{
	prop(b);
	b.tint = kOldPole;
	b.turned({}, { 0.0f, 0.0f, 13.2f }, { { 0.0f, 0.82f }, { 1.0f, 0.70f } }, 8);
	splinters(b, { 0.0f, 0.0f, 13.2f }, 0.75f);
	snapped(b, { 0.0f, 0.0f, 13.0f }, 8.0f, 0.0f, [&] {
		b.tint = kOldPole;
		b.turned({}, { 0.0f, 0.0f, 17.5f }, { { 0.0f, 0.70f }, { 0.98f, 0.62f }, { 1.0f, 0.35f } }, 8);
		b.tint = kGalvanised;
		b.rod({ 0.0f, 0.4f, 12.9f }, { 0.0f, 11.2f, 13.9f }, 0.34f, 6);
		bar(b, { 0.0f, 0.4f, 17.0f }, { 0.0f, 9.2f, 13.9f }, 0.10f);
		b.turned({ 0.0f, 0.0f, 12.6f }, { 0.0f, 0.0f, 13.3f }, { { 0.0f, 0.95f }, { 1.0f, 0.95f } }, 8, false);
		bellLamp(b, { 0.0f, 11.1f, 14.0f }, 1.35f, 2.7f, { 0.55f, 0.58f, 0.52f, 0.5f, 0.2f });
	});
}
// The telephone's wires on a pole of old wood, a lamp on a long arm below them.
void telephonePole(Builder &b)
{
	prop(b);
	const Tint timber = wood(0.35f, 0.235f, 0.13f);
	b.tint = timber;
	b.turned({}, { 0.0f, 0.0f, 26.2f }, { { 0.0f, 0.95f }, { 1.0f, 0.78f } }, 8);
	b.tint = kGalvanised;
	b.rod({ -0.4f, 0.0f, 20.2f }, { -15.2f, 0.0f, 25.4f }, 0.36f, 6);
	bar(b, { -0.5f, 0.0f, 25.9f }, { -12.6f, 0.0f, 24.6f }, 0.1f);
	b.turned({ 0.0f, 0.0f, 19.8f }, { 0.0f, 0.0f, 20.6f }, { { 0.0f, 0.98f }, { 1.0f, 0.98f } }, 8, false);
	bellLamp(b, { -15.2f, 0.0f, 26.0f }, 1.4f, 1.9f, { 0.55f, 0.58f, 0.52f, 0.5f, 0.2f });
	for (int i = 0; i < 6; ++i) // irons to climb it by
		bar(b, { 0.0f, (i & 1) ? 0.7f : -0.7f, 7.0f + 2.1f * static_cast<float>(i) }, { 0.0f, (i & 1) ? 1.5f : -1.5f, 7.0f + 2.1f * static_cast<float>(i) }, 0.13f);
	splinters(b, { 0.0f, 0.0f, 26.2f }, 0.75f);
	snapped(b, { 0.0f, 0.0f, 26.0f }, 15.0f, 0.0f, [&] {
		b.tint = timber;
		b.turned({}, { 0.0f, 0.0f, 12.9f }, { { 0.0f, 0.78f }, { 0.97f, 0.70f }, { 1.0f, 0.4f } }, 8);
		for (float z : { 8.2f, 11.4f })
		{
			b.tint = timber;
			b.box(-5.2f, 5.2f, 0.45f, 1.25f, z - 0.45f, z + 0.45f);
			b.tint = plain(0.30f, 0.44f, 0.40f, 0.2f); // insulators of glass
			repeat(b, { 2.9f, 0.0f, 0.0f }, 4);
			b.turned({ -4.35f, 0.85f, z + 0.4f }, { -4.35f, 0.85f, z + 1.6f }, { { 0.0f, 0.18f }, { 0.3f, 0.42f }, { 0.8f, 0.36f }, { 1.0f, 0.12f } }, 6);
			b.use(kGalvanised);
			for (float s : { -1.0f, 1.0f })
				bar(b, { s * 3.0f, 1.3f, z - 0.1f }, { 0.0f, 1.0f, z - 2.2f }, 0.12f);
		}
	});
}
void lampTwoArms(Builder &b)
{
	prop(b);
	const Tint tin = { 0.55f, 0.57f, 0.55f, 0.5f, 0.3f };
	b.tint = tin;
	b.turned({}, { 0.0f, 0.0f, 24.6f }, { { 0.0f, 1.75f }, { 0.012f, 1.75f }, { 0.09f, 0.82f }, { 0.11f, 0.72f }, { 0.97f, 0.55f }, { 0.975f, 0.68f }, { 0.995f, 0.68f }, { 1.0f, 0.3f } }, 8);
	tube(b, { { 0.3f, 0.0f, 22.0f }, { 5.0f, 0.0f, 21.3f }, { 9.4f, 0.0f, 19.0f } }, 0.38f);
	tube(b, { { 0.3f, 0.0f, 18.6f }, { 5.0f, 0.0f, 18.4f }, { 9.4f, 0.0f, 18.4f } }, 0.38f);
	b.turned({ 0.0f, 0.0f, 18.1f }, { 0.0f, 0.0f, 19.1f }, { { 0.0f, 0.78f }, { 1.0f, 0.78f } }, 8, false);
	b.turned({ 0.0f, 0.0f, 21.5f }, { 0.0f, 0.0f, 22.5f }, { { 0.0f, 0.76f }, { 1.0f, 0.76f } }, 8, false);
	cobraHead(b, { 9.2f, 0.0f, 18.7f }, unit(V3{ 1.0f, 0.0f, -0.12f }), 5.4f, 2.5f, tin);
	b.tint = kIron;
	b.box(0.55f, 0.75f, -0.42f, 0.42f, 3.0f, 5.0f);
}
void lampMotorway(Builder &b, bool sign)
{
	prop(b, 0.11f);
	const Tint pole = { 0.52f, 0.47f, 0.42f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.28f };
	b.tint = pole;
	b.turned({}, { 0.0f, 0.0f, 37.0f }, { { 0.0f, 1.25f }, { 0.02f, 1.25f }, { 0.03f, 0.75f }, { 0.14f, 0.72f }, { 0.145f, 0.6f }, { 1.0f, 0.46f } }, 8);
	tube(b, { { 0.0f, 0.0f, 37.0f }, { -3.0f, 0.0f, 43.4f }, { -8.8f, 0.0f, 49.6f }, { -15.6f, 0.0f, 51.8f } }, 0.42f);
	cobraHead(b, { -15.4f, 0.0f, 51.9f }, unit(V3{ -1.0f, 0.0f, 0.06f }), 5.6f, 2.6f, { 0.52f, 0.50f, 0.46f, 0.6f, 0.2f });
	if (sign)
	{
		const V3 at = { 0.25f, -0.95f, 22.8f };
		tablet(b, at, kFore, kUp, disc(2.9f, 6), kFadedRed, kFadedSign, 0.55f);
		b.tint = shade(kFadedRed, 0.7f);
		print(b, at - kLeft * 0.25f, kFore, kUp, 3.2f, 2.2f, 2);
	}
}

// ---- signals and signs --------------------------------------------------------------------------

// Three lamps under hoods in a black frame. at: the middle of the face they are on; lit: which burns.
void threeLamps(Builder &b, V3 at, V3 out, float s, int burns, Tint hood)
{
	out = unit(out);
	const V3 right = unit(cross(kUp, out));
	b.tint = kInk;
	b.plaque(at, right, kUp, 2.0f * s, 5.4f * s, 0.1f * s);
	static const Tint lens[3] = { { 0.60f, 0.06f, 0.045f, 0.12f }, { 0.66f, 0.37f, 0.05f, 0.12f }, { 0.07f, 0.50f, 0.20f, 0.12f } };
	const V3 o = at + out * (0.1f * s);
	for (int i = 0; i < 3; ++i)
	{
		b.tint = lens[i];
		b.plaque(o + kUp * (1.75f * s * static_cast<float>(1 - i)), right, kUp, disc(0.68f * s, 8), 0.1f * s);
	}
	const Tint &on = lens[burns];
	const float k = 1.0f / std::max({ on.r, on.g, on.b });
	glowing(b, { on.r * k, on.g * k + 0.1f, on.b * k + 0.08f }, [&] { b.plaque(o + kUp * (1.75f * s * static_cast<float>(1 - burns)), right, kUp, disc(0.70f * s, 8), 0.14f * s); });
	b.tint = hood;
	repeat(b, kUp * (-1.75f * s), 3);
	Line arch;
	for (int i = 0; i <= 4; ++i)
	{
		const float a = -0.25f + 0.9104f * static_cast<float>(i);
		arch.push_back({ 0.86f * s * std::cos(a), 0.86f * s * std::sin(a) });
	}
	for (int i = 4; i >= 0; --i)
	{
		const float a = -0.25f + 0.9104f * static_cast<float>(i);
		arch.push_back({ 0.72f * s * std::cos(a), 0.72f * s * std::sin(a) });
	}
	auto ring = [&](float d, float nod) { Ring r; for (P2 p : arch) r.push_back(o + kUp * (1.75f * s + p.y - nod) + right * p.x + out * (d + p.y * 0.45f * d)); return r; };
	b.block({ ring(0.0f, 0.0f), ring(1.15f * s, 0.14f * s) });
	b.use(hood);
}
// A signal hung over the crossing at the end of an arm, seen from both ways.
void hungSignal(Builder &b, V3 top, float s, Tint housing, bool brace)
{
	const V3 m = top - kUp * (3.4f * s);
	b.tint = kGunmetal;
	b.rod(top, top - kUp * (0.7f * s), 0.22f * s, 6);
	b.tint = housing;
	b.box(m.x - 0.85f * s, m.x + 0.85f * s, m.y - 1.1f * s, m.y + 1.1f * s, m.z - 2.9f * s, m.z + 2.9f * s, 0.2f * s);
	b.turned(m + kUp * (2.85f * s), m + kUp * (3.2f * s), { { 0.0f, 0.75f * s }, { 1.0f, 0.4f * s } }, 8);
	threeLamps(b, m + kFore * (0.85f * s), kFore, s, 2, shade(housing, 0.75f));
	threeLamps(b, m + kAft * (0.85f * s), kAft, s, brace ? 0 : 2, shade(housing, 0.75f));
}
void signalArm(Builder &b, Tint pole, Tint housing, bool block)
{
	prop(b);
	const Loose stands(b, {}, hit(b) ? 3.0f : 0.0f, 0.0f, hit(b) ? -2.0f : 0.0f);
	b.tint = pole;
	if (block)
		b.plate(rect(-1.75f, 1.75f, -1.55f, 1.55f), 0.0f, 4.9f, 0.3f, 0.75f);
	else
		b.turned({}, { 0.0f, 0.0f, 6.4f }, { { 0.0f, 1.25f }, { 0.04f, 1.25f }, { 0.06f, 1.0f }, { 0.94f, 1.0f }, { 1.0f, 0.75f } }, 10);
	b.turned({ 0.0f, 0.0f, 4.5f }, { 0.0f, 0.0f, 30.6f }, { { 0.0f, 0.82f }, { 0.97f, 0.66f }, { 0.975f, 0.85f }, { 1.0f, 0.75f } }, 10);
	b.turned({ 0.0f, 0.3f, 28.9f }, { 0.0f, -20.4f, 30.1f }, { { 0.0f, 0.62f }, { 1.0f, 0.42f } }, 8);
	b.rod({ 0.0f, -0.4f, 22.6f }, { 0.0f, -6.0f, 29.1f }, 0.26f, 6);
	b.turned({ 0.0f, 0.0f, 21.9f }, { 0.0f, 0.0f, 23.0f }, { { 0.0f, 0.92f }, { 1.0f, 0.92f } }, 10, false);
	b.tint = kGunmetal;
	b.box(0.6f, 1.15f, -0.6f, 0.6f, 9.4f, 11.8f, 0.1f); // the button to cross by
	b.tint = kSignal;
	b.plaque({ 1.15f, 0.0f, 10.4f }, kOnFront, kUp, disc(0.32f, 6), 0.12f);
	hungSignal(b, { 0.0f, -18.9f, 29.7f }, 0.80f, housing, block);
}
void signalPost(Builder &b)
{
	prop(b);
	const Tint post = { 0.10f, 0.105f, 0.10f, 0.6f, 0.2f }, yellow = { 0.70f, 0.40f, 0.06f, 0.5f };
	b.tint = kFooting;
	b.box(-1.2f, 1.2f, -1.2f, 1.2f, 0.0f, 0.9f, 0.15f);
	const Loose stands(b, { 0.0f, 0.0f, 0.6f }, hit(b) ? 7.0f : 0.0f, 0.0f, hit(b) ? -4.0f : 0.0f);
	b.tint = post;
	b.box(-0.95f, 0.95f, -0.95f, 0.95f, 0.0f, 5.2f, 0.18f);
	b.tint = kGunmetal;
	b.plaque({ 0.95f, 0.0f, 2.8f }, kOnFront, kUp, 1.2f, 3.0f, 0.1f);
	b.tint = post;
	b.turned({ 0.0f, 0.0f, 5.1f }, { 0.0f, 0.0f, 19.8f }, { { 0.0f, 0.8f }, { 0.03f, 0.52f }, { 1.0f, 0.48f } }, 8);
	b.tint = yellow;
	b.box(-1.25f, 1.25f, -0.8f, 1.15f, 19.2f, 25.9f, 0.22f);
	threeLamps(b, { 0.0f, -0.8f, 22.55f }, kRight, 1.17f, 0, { 0.05f, 0.20f, 0.07f, 0.6f });
}
// The names of two streets on blades that cross.
void blades(Builder &b, V3 at, float l, float h, Tint field, Tint ink, bool centred)
{
	const float off = centred ? 0.0f : l * 0.5f;
	const V3 one = at + kFore * off, two = at - kLeft * off - kUp * (h * 1.12f);
	b.tint = field;
	leaf(b, one, kFore, kUp, oblong(l, h), 0.22f);
	leaf(b, two, kLeft, kUp, oblong(l, h), 0.22f);
	b.tint = ink;
	const float t = h * 0.52f;
	letters(b, one - kLeft * 0.1f, kFore, kUp, t, "OLVA", 0.2f);
	letters(b, one + kLeft * 0.1f, kAft, kUp, t, "OLVA", 0.2f);
	letters(b, two + kFore * 0.1f, kLeft, kUp, t, "KESH", 0.2f);
	letters(b, two - kFore * 0.1f, kRight, kUp, t, "KESH", 0.2f);
}
void signAsian(Builder &b)
{
	prop(b, 0.16f);
	b.tint = kGalvanised;
	b.turned({}, { 0.0f, 0.0f, 12.0f }, { { 0.0f, 0.5f }, { 0.02f, 0.5f }, { 0.03f, 0.2f }, { 1.0f, 0.2f } }, 6);
	blades(b, { 0.0f, 0.0f, 12.4f }, 2.9f, 0.85f, { 0.05f, 0.08f, 0.62f, 0.45f }, kSignWhite, true);
	const V3 at = { 0.0f, -0.36f, 8.7f };
	tablet(b, at, kFore, kUp, oblong(2.9f, 3.5f), kSignWhite, { 0.62f, 0.06f, 0.14f, 0.5f }, 0.16f, { 0.66f, 0.64f, 0.62f, 0.5f, 0.2f });
	b.tint = kSignWhite;
	const V3 o = at - kLeft * 0.24f;
	glyph(b, o + V3{ -0.65f, 0.0f, 0.6f }, kFore, kUp, 1.15f, 'O');
	glyph(b, o + V3{ 0.65f, 0.0f, 0.6f }, kFore, kUp, 1.15f, 'T');
	b.plaque(o + kUp * -0.95f, kFore, kUp, 2.1f, 0.62f, 0.05f);
	b.tint = kInk;
	b.plaque(o + kUp * -0.95f - kLeft * 0.05f, kFore, kUp, { { -0.8f, -0.1f }, { 0.35f, -0.1f }, { 0.35f, -0.26f }, { 0.85f, 0.0f }, { 0.35f, 0.26f }, { 0.35f, 0.1f }, { -0.8f, 0.1f } }, 0.04f);
}
void signSpeed(Builder &b)
{
	prop(b, 0.16f);
	const Loose stands(b, {}, hit(b) ? -15.0f : 0.0f, 0.0f, hit(b) ? 3.0f : 0.0f);
	b.tint = { 0.40f, 0.41f, 0.41f, 0.5f, 0.4f };
	b.box(-0.4f, 0.4f, -0.4f, 0.4f, 0.0f, 13.9f, 0.06f);
	b.tint = kBore; // the holes down its sides
	repeat(b, kUp * 0.95f, 11);
	b.plaque({ 0.4f, 0.0f, 0.9f }, kOnFront, kUp, 0.26f, 0.5f, 0.03f);
	b.plaque({ -0.4f, 0.0f, 0.9f }, kOnBack, kUp, 0.26f, 0.5f, 0.03f);
	b.plaque({ 0.0f, 0.4f, 0.9f }, kOnLeft, kUp, 0.26f, 0.5f, 0.03f);
	b.use(kInk);
	const Line shape = disc(1.95f, 8);
	const V3 at = { 0.0f, -0.55f, 12.45f };
	tablet(b, at, kFore, kUp, shape, kInk, kSignWhite, 0.17f);
	b.tint = kInk;
	letters(b, at - kLeft * 0.24f, kFore, kUp, 1.75f, "80", 0.21f);
}
// Old enamelled signs, faded and rusting: blades: with the streets' names on top.
enum Notice { Yield, Barred, Panel, Long };
void signOld(Builder &b, float h, float r, bool names, std::initializer_list<std::pair<Notice, float>> all)
{
	prop(b, 0.14f);
	b.tint = { 0.47f, 0.42f, 0.37f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.turned({}, { 0.0f, 0.0f, h }, { { 0.0f, r * 2.0f }, { 0.012f, r * 2.0f }, { 0.02f, r }, { 0.99f, r * 0.9f }, { 1.0f, r * 0.5f } }, 8);
	if (names)
		blades(b, { 0.2f, 0.0f, h - 1.5f }, 5.6f, 1.75f, shade(kFadedRed, 0.75f), kFadedSign, false);
	const Tint back = { 0.56f, 0.50f, 0.42f, 0.8f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.38f };
	for (const auto &[what, z] : all)
	{
		const V3 at = { 0.0f, -r - 0.15f, z }, o = at - kLeft * 0.24f;
		if (what == Yield)
		{
			tablet(b, at, kFore, kUp, disc(2.35f, 6), kFadedRed, kFadedSign, 0.5f, back);
			b.tint = shade(kFadedRed, 0.8f);
			b.plaque(o, kFore, kUp, { { 0.0f, -1.25f }, { 1.3f, 0.9f }, { -1.3f, 0.9f } }, 0.05f);
			b.tint = kFadedSign;
			b.plaque(o - kLeft * 0.05f + kUp * 0.12f, kFore, kUp, { { 0.0f, -0.65f }, { 0.65f, 0.42f }, { -0.65f, 0.42f } }, 0.04f);
		}
		else if (what == Barred)
		{
			const float s = r < 0.45f ? 3.4f : 2.3f;
			tablet(b, at, kFore, kUp, disc(s, 8), kFadedSign, kFadedRed, s * 0.13f, back);
			b.tint = kFadedSign;
			b.plaque(o, unit(V3{ 1.0f, 0.0f, 1.0f }), unit(V3{ -1.0f, 0.0f, 1.0f }), s * 1.75f, s * 0.26f, 0.05f);
		}
		else
		{
			const float w = what == Long ? 6.9f : 4.2f, tall = what == Long ? 2.9f : 4.2f;
			tablet(b, at, kFore, kUp, oblong(w, tall), shade(kFadedRed, 0.7f), what == Long ? kFadedSign : shade(kFadedRed, 0.85f), 0.3f, back);
			b.tint = what == Long ? shade(kFadedRed, 0.6f) : kFadedSign;
			if (what == Long)
				letters(b, o + kUp * 0.45f, kFore, kUp, 1.05f, "ZAVOTA", 0.2f);
			print(b, o - kUp * (what == Long ? 0.75f : 0.0f), kFore, kUp, w - 1.1f, what == Long ? 0.6f : tall - 1.0f, what == Long ? 1 : 4);
		}
	}
}
// The bar at a border: a post of cast iron, the pole in red and white, a sign on it.
void stripedPole(Builder &b, V3 from, V3 to, float r0, float r1, int n, Tint one = kSignWhite, Tint two = kSignRed, int sides = 8)
{
	for (int i = 0; i < n; ++i)
	{
		const float t = static_cast<float>(i) / static_cast<float>(n), u = static_cast<float>(i + 1) / static_cast<float>(n);
		b.tint = (i & 1) ? two : one;
		b.turned(from + (to - from) * t, from + (to - from) * u, { { 0.0f, r0 + (r1 - r0) * t }, { 1.0f, r0 + (r1 - r0) * u } }, sides, i == 0 || i == n - 1);
	}
}
void stopPlate(Builder &b, V3 at, V3 out, float r)
{
	const V3 right = unit(cross(kUp, unit(out)));
	const Tint red = { 0.52f, 0.05f, 0.05f, 0.45f };
	b.tint = red;
	leaf(b, at, right, kUp, disc(r, 8), 0.26f);
	for (float s : { 1.0f, -1.0f })
	{
		const V3 o = at + unit(out) * (s * 0.13f), x = right * s;
		b.tint = kSignWhite;
		b.plaque(o, x, kUp, disc(r * 0.94f, 8), 0.04f);
		b.tint = red;
		b.plaque(o + unit(out) * (s * 0.04f), x, kUp, disc(r * 0.86f, 8), 0.04f);
		b.tint = kSignWhite;
		letters(b, o + unit(out) * (s * 0.08f), x, kUp, r * 0.66f, "STOP", 0.2f);
	}
}
void checkpointBar(Builder &b)
{
	prop(b);
	const Tint cast = { 0.21f, 0.26f, 0.17f, 0.65f, 0.1f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.tint = cast;
	const float x = 0.65f;
	b.loft({ rectAt(x - 1.6f, x + 1.55f, -1.9f, 1.9f, 0.0f), rectAt(x - 1.5f, x + 1.45f, -1.8f, 1.8f, 0.8f), rectAt(x - 0.95f, x + 0.95f, -1.15f, 1.15f, 1.7f) }, false, false);
	b.loft({ rectAt(x - 0.95f, x + 0.95f, -1.15f, 1.15f, 1.7f), rectAt(x - 0.75f, x + 0.75f, -0.85f, 0.85f, 7.4f), rectAt(x - 0.45f, x + 0.45f, -0.55f, 0.55f, 8.05f) }, false, true);
	const Loose arm(b, { x + 1.05f, 0.0f, 6.0f }, 0.0f, 0.0f, hit(b) ? -5.0f : 0.0f);
	b.tint = kIron; // the hub it turns on
	b.turned({ -2.0f, 0.0f, 0.0f }, { 0.75f, 0.0f, 0.0f }, { { 0.0f, 0.75f }, { 0.9f, 0.75f }, { 1.0f, 0.5f } }, 10);
	stripedPole(b, { 0.0f, 4.0f, 0.0f }, { 0.0f, -24.2f, 0.0f }, 0.75f, 0.40f, 21);
	const bool off = hit(b);
	const Loose sign(b, off ? V3{ 3.2f, -12.4f, 0.4f } : V3{ x + 2.05f, -12.6f, 6.75f }, off ? 86.0f : 0.0f, off ? 25.0f : 0.0f);
	stopPlate(b, { 0.0f, 0.0f, 0.0f }, kFore, 2.7f);
}
// Two red lamps on black discs, seen from both sides.
void redPair(Builder &b, V3 at, float r)
{
	for (float y : { -1.05f, 1.05f })
		for (float s : { 1.0f, -1.0f })
		{
			const V3 o = at + V3{ s * 0.35f, y * r, 0.0f }, way = kFore * s;
			b.tint = kInk;
			b.turned(o - way * 0.35f, o + way * 0.15f, { { 0.0f, r }, { 1.0f, r } }, 12);
			b.tint = { 0.85f, 0.10f, 0.07f, 0.12f };
			b.turned(o + way * 0.15f, o + way * 0.5f, { { 0.0f, r * 0.72f }, { 0.6f, r * 0.5f }, { 1.0f, 0.0f } }, 10, false);
			glowing(b, { 1.0f, 0.16f, 0.10f }, [&] { b.turned(o + way * 0.15f, o + way * 0.58f, { { 0.0f, r * 0.75f }, { 0.6f, r * 0.53f }, { 1.0f, 0.0f } }, 10, false); });
		}
	b.tint = kIron;
	bar(b, at - kLeft * (r * 1.05f), at + kLeft * (r * 1.05f), 0.25f);
}
void crossbuck(Builder &b, V3 at, float l, float w)
{
	const V3 one = unit(V3{ 0.0f, 1.0f, 1.0f }), two = unit(V3{ 0.0f, 1.0f, -1.0f });
	for (int i = 0; i < 2; ++i)
	{
		const V3 along = i ? two : one, up = i ? one : two * -1.0f, o = at + kFore * (0.16f * static_cast<float>(i));
		b.tint = kSignWhite;
		leaf(b, o, along, up, oblong(l, w), 0.16f);
		b.tint = kInk;
		for (float s : { -0.31f, 0.31f }) // (either side of where they cross)
		{
			letters(b, o + along * (l * s) + kFore * 0.09f, along, up, w * 0.56f, i ? (s < 0.0f ? "RAIL" : "WAY") : (s < 0.0f ? "CRO" : "SING"), 0.2f);
			letters(b, o - along * (l * s) - kFore * 0.09f, along * -1.0f, up, w * 0.56f, i ? (s < 0.0f ? "RAIL" : "WAY") : (s < 0.0f ? "CRO" : "SING"), 0.2f);
		}
	}
}
void railwayGate(Builder &b)
{
	prop(b);
	const bool down = hit(b);
	const Tint post = { 0.62f, 0.60f, 0.54f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, truss_ = { 0.52f, 0.52f, 0.51f, 0.5f, 0.3f };
	const float y0 = -19.0f;
	b.tint = kFooting;
	b.box(-2.0f, 3.2f, y0 - 1.9f, y0 + 1.9f, 0.0f, 0.8f, 0.2f);
	{
		const Loose stands(b, { 0.0f, y0, 0.6f }, down ? 4.0f : 0.0f, 0.0f, down ? 4.0f : 0.0f);
		b.tint = post;
		b.turned({}, { 0.0f, 0.0f, 31.2f }, { { 0.0f, 1.5f }, { 0.02f, 1.5f }, { 0.03f, 1.2f }, { 0.17f, 1.2f }, { 0.175f, 1.38f }, { 0.2f, 1.38f }, { 0.205f, 1.15f }, { 0.30f, 1.15f }, { 0.305f, 1.32f }, { 0.33f, 1.32f }, { 0.335f, 1.05f }, { 0.97f, 0.95f }, { 1.0f, 0.95f } }, 10);
		b.turned({ 2.0f, -0.4f, 0.0f }, { 2.0f, -0.4f, 21.0f }, { { 0.0f, 0.6f }, { 0.97f, 0.55f }, { 1.0f, 0.3f } }, 8);
		b.tint = kIron;
		for (float z : { 9.5f, 19.0f })
			b.box(0.0f, 2.3f, -0.9f, 0.3f, z, z + 0.5f);
		b.tint = truss_; // the gantry over the road: four chords, what joins them
		for (float x : { -1.25f, 1.25f })
			truss(b, { x, 0.6f, 27.9f }, { x, 38.6f, 27.9f }, kUp * 3.3f, 8, 0.24f);
		repeat(b, { 0.0f, 9.5f, 0.0f }, 5);
		for (float z : { 27.9f, 31.2f })
			bar(b, { -1.25f, 0.6f, z }, { 1.25f, 0.6f, z }, 0.2f);
		repeat(b, { 0.0f, 9.5f, 0.0f }, 4);
		bar(b, { -1.25f, 0.6f, 31.2f }, { 1.25f, 10.1f, 31.2f }, 0.16f);
		b.use(truss_);
		redPair(b, { 1.75f, 34.0f, 27.7f }, 1.55f);
		redPair(b, { 2.0f, 0.0f, 15.6f }, 1.45f);
	}
	{
		const Loose cross_(b, down ? V3{ 3.6f, 8.0f, 0.5f } : V3{ 1.75f, 3.4f, 27.4f }, down ? 84.0f : 0.0f, down ? 30.0f : 0.0f);
		crossbuck(b, { 0.0f, 0.0f, 0.0f }, 7.0f, 1.3f);
	}
	b.tint = { 0.55f, 0.57f, 0.62f, 0.5f, 0.2f }; // the drive and the bar
	b.box(-1.5f, -0.2f, y0 - 3.2f, y0 + 1.6f, 6.9f, 9.6f, 0.25f);
	b.tint = kInk;
	b.plaque({ -0.2f, y0 - 2.2f, 8.2f }, kOnFront, kUp, disc(0.55f, 8), 0.12f);
	const V3 hinge = { -0.85f, y0 + 1.2f, 8.2f }, tip = { -0.85f, 13.0f, 7.0f }, broken = hinge + (tip - hinge) * 0.42f;
	stripedPole(b, hinge, broken, 0.55f, 0.46f, 6, kSignWhite, { 0.42f, 0.13f, 0.11f, 0.55f }, 6);
	const Loose rest(b, broken, 0.0f, 0.0f, down ? -21.0f : 0.0f);
	stripedPole(b, {}, tip - broken, 0.46f, 0.32f, 8, kSignWhite, { 0.42f, 0.13f, 0.11f, 0.55f }, 6);
}
void railwaySign(Builder &b)
{
	prop(b);
	const bool down = hit(b);
	const Tint post = { 0.66f, 0.64f, 0.60f, 0.6f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, cabinet = { 0.52f, 0.47f, 0.46f, 0.55f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	b.aim({}, 0.0f, 45.0f);
	b.tint = kFooting;
	b.box(-2.2f, 2.2f, -2.2f, 2.2f, 0.0f, 2.2f, 0.2f);
	b.tint = cabinet;
	b.box(-1.6f, 1.6f, -1.6f, 1.6f, 2.1f, 8.0f, 0.2f);
	b.tint = shade(cabinet, 0.85f);
	b.plaque({ 1.6f, 0.0f, 5.0f }, kOnFront, kUp, 2.5f, 4.8f, 0.14f);
	b.plaque({ 0.0f, 1.6f, 5.0f }, kOnLeft, kUp, 2.5f, 4.8f, 0.14f);
	b.tint = kInk;
	b.plaque({ 1.74f, 0.75f, 5.2f }, kOnFront, kUp, 0.9f, 0.3f, 0.2f);
	b.plaque({ 1.74f, 0.0f, 6.7f }, kOnFront, kUp, 1.5f, 0.35f, 0.05f);
	b.level();
	{
		const Loose stands(b, { 0.0f, 0.0f, 7.8f }, 0.0f, 0.0f, down ? 11.0f : 0.0f);
		b.tint = post;
		b.turned({}, { 0.0f, 0.0f, 22.2f }, { { 0.0f, 0.85f }, { 0.2f, 0.85f }, { 0.205f, 0.68f }, { 0.97f, 0.62f }, { 1.0f, 0.4f } }, 8);
		b.tint = kInk;
		repeat(b, kUp * 5.0f, 4);
		b.turned({ 0.0f, 0.0f, 5.2f }, { 0.0f, 0.0f, 5.9f }, { { 0.0f, 0.78f }, { 1.0f, 0.78f } }, 8, false);
		b.use(kGalvanised);
		for (float y : { -0.7f, 0.7f })
		{
			bar(b, { 0.0f, y, 20.0f }, { 5.4f, y, 21.0f }, 0.16f);
			bar(b, { 0.0f, y, 15.6f }, { 4.6f, y, 20.8f }, 0.16f);
		}
		b.tint = cabinet;
		b.box(4.4f, 6.6f, -1.1f, 1.1f, 20.7f, 22.2f, 0.15f);
	}
	const Loose hangs(b, down ? V3{ 5.4f, 2.6f, 0.3f } : V3{ 5.65f, -0.05f, 25.4f }, 0.0f, 0.0f, down ? 86.0f : 0.0f);
	b.tint = kInk;
	bar(b, { 0.0f, 0.0f, 1.3f }, { 0.0f, 0.0f, 3.2f }, 0.16f);
	leaf(b, {}, kFore, kUp, disc(1.6f, 12), 0.5f);
	for (float s : { 1.0f, -1.0f })
	{
		const V3 right = kFore * -s, o = kLeft * (s * 0.25f);
		b.tint = { 0.66f, 0.70f, 0.78f, 0.45f };
		b.plaque(o, right, kUp, disc(1.36f, 12), 0.04f);
		b.tint = kInk;
		b.plaque(o + kLeft * (s * 0.04f), right, kUp, 2.7f, 0.34f, 0.05f);
		b.plaque(o + kLeft * (s * 0.04f), right, kUp, 0.34f, 2.7f, 0.05f);
		b.tint = { 0.60f, 0.10f, 0.06f, 0.12f };
		b.plaque(o + kLeft * (s * 0.09f), right, kUp, disc(0.42f, 8), 0.18f);
		glowing(b, { 1.0f, 0.24f, 0.14f }, [&] { b.plaque(o + kLeft * (s * 0.09f), right, kUp, disc(0.45f, 8), 0.24f); });
	}
}
void tollbooth(Builder &b)
{
	prop(b, 0.14f);
	const Tint brick = { 0.40f, 0.20f, 0.185f, 0.7f, 0.0f, Plaster }, frame = { 0.56f, 0.56f, 0.58f, 0.5f, 0.2f }, red = { 0.62f, 0.09f, 0.05f, 0.5f, 0.0f, Plaster };
	const float x0 = -7.0f, x1 = 6.1f, y0 = -5.1f, y1 = 4.5f, sill = 7.4f, top = 15.7f;
	b.gives(-1.0f, 1.0f, 6.0f);
	b.tint = kFooting;
	b.box(x0 - 0.3f, x1 + 0.3f, y0 - 0.3f, y1 + 0.3f, 0.0f, 0.6f, 0.15f);
	b.tint = brick;
	b.box(x0, x1, y0, y1, 0.5f, sill);
	b.tint = { 0.24f, 0.25f, 0.25f, 0.10f };
	b.box(x0 + 0.25f, x1 - 0.25f, y0 + 0.25f, y1 - 0.25f, sill, top);
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		const int panes = f == Left || f == Right ? 3 : 1;
		const float step = s.width / static_cast<float>(panes);
		if (panes == 3) // the panels below, one of them red, the door in the middle
		{
			b.tint = shade(brick, 1.35f);
			b.plaque(s.at(step * 0.5f, 4.0f), s.right, kUp, step - 1.0f, 5.8f, 0.2f, 0.08f);
			b.tint = shade(brick, 0.8f);
			b.plaque(s.at(step * 1.5f, 4.0f), s.right, kUp, step - 1.0f, 6.2f, 0.15f);
			b.tint = red;
			b.plaque(s.at(step * 2.5f, 4.0f), s.right, kUp, step - 1.0f, 5.8f, 0.2f, 0.08f);
		}
		b.tint = frame;
		repeat(b, s.right * step, panes);
		b.plaque(s.at(0.35f, top * 0.5f + 0.3f), s.right, kUp, 0.7f, top - 0.6f, 0.3f);
		b.use(frame);
		b.plaque(s.at(s.width * 0.5f, sill + 0.1f), s.right, kUp, s.width, 0.7f, 0.4f);
		b.plaque(s.at(s.width * 0.5f, top - 0.3f), s.right, kUp, s.width, 0.8f, 0.35f);
		if (panes == 3)
		{
			b.tint = kSignWhite; // notices behind the glass
			for (float a : { step * 0.32f, step * 0.66f, step * 2.4f })
				b.plaque(s.at(a, sill + 2.0f + 0.5f * chance(5, static_cast<int>(a * 9.0f)), -0.24f), s.right, kUp, 1.2f, 1.7f, 0.06f);
			b.tint = red;
			b.plaque(s.at(step * 2.65f, sill + 2.5f, -0.24f), s.right, kUp, 1.3f, 0.9f, 0.08f);
		}
		glowing(b, { 0.92f, 0.96f, 0.86f }, [&] { sheet(b, s.at(s.width * 0.5f, (sill + top) * 0.5f, -0.10f), s.right, kUp, s.width - 1.0f, top - sill - 0.8f); });
	}
	b.tint = frame;
	b.box(x0 - 0.35f, x1 + 0.35f, y0 - 0.35f, y1 + 0.35f, top - 0.1f, 16.7f, 0.12f);
	b.tint = { 0.42f, 0.22f, 0.20f, 0.85f, 0.0f, Deck };
	b.plate(rect(x0, x1, y0, y1), 16.6f, 17.05f, 0.12f);
	// The barrier: a housing in two halves, the bar in red and white.
	const float hx = -15.1f, hy = -3.6f;
	const Tint housing = { 0.60f, 0.58f, 0.68f, 0.6f, 0.0f, Plaster };
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = housing;
		b.block({ rectAt(hx + s * 1.0f - 0.75f, hx + s * 1.0f + 0.75f, hy - 1.7f, hy + 1.7f, 0.0f), rectAt(hx + s * 1.0f - 0.65f, hx + s * 1.0f + 0.65f, hy - 1.35f, hy + 1.35f, 5.9f) });
		b.tint = shade(housing, 0.82f);
		b.box(hx + s * 1.0f - 0.7f, hx + s * 1.0f + 0.7f, hy - 1.45f, hy + 1.45f, 5.8f, 7.6f, 0.2f);
	}
	const Loose bar_(b, { hx, hy, 6.5f }, 0.0f, 0.0f, hit(b) ? 10.0f : 0.0f);
	stripedPole(b, { 0.0f, 1.3f, 0.0f }, { 0.0f, -19.2f, 0.0f }, 0.45f, 0.32f, 15, { 0.70f, 0.68f, 0.68f, 0.5f }, { 0.45f, 0.10f, 0.10f, 0.5f }, 6);
}

// ---- signs over the road and billboards ---------------------------------------------------------

void roadPanel(Builder &b, V3 at, float w, float h, const char *one, const char *two, const char *number, bool exit)
{
	const Tint blue = { 0.045f, 0.085f, 0.36f, 0.45f };
	b.tint = kGalvanised;
	b.box(at.x - 0.5f, at.x - 0.1f, at.y - w * 0.5f, at.y + w * 0.5f, at.z - h * 0.5f, at.z + h * 0.5f);
	b.tint = kSignWhite;
	b.plaque(at - kFore * 0.1f, kOnFront, kUp, w, h, 0.1f);
	b.tint = blue;
	b.plaque(at, kOnFront, kUp, w - 0.5f, h - 0.5f, 0.07f);
	const V3 o = at + kFore * 0.07f;
	b.tint = kSignWhite;
	const float z = exit ? 0.18f : 0.24f;
	letters(b, o + V3{ 0.0f, exit ? -w * 0.08f : 0.0f, h * z }, kOnFront, kUp, h * 0.19f, one);
	if (two != nullptr)
		letters(b, o + V3{ 0.0f, -w * 0.08f, -h * 0.17f }, kOnFront, kUp, h * 0.19f, two);
	const Line arrow = { { -0.32f, -1.1f }, { 0.32f, -1.1f }, { 0.32f, 0.1f }, { 0.95f, 0.1f }, { 0.0f, 1.15f }, { -0.95f, 0.1f }, { -0.32f, 0.1f } };
	if (exit)
	{
		b.plaque(o + V3{ 0.0f, w * 0.40f, h * 0.05f }, unit(V3{ 0.0f, 1.0f, -1.0f }), unit(V3{ 0.0f, 1.0f, 1.0f }), arrow, 0.05f);
		b.tint = kSignWhite; // the number of the exit, on top
		b.box(at.x - 0.4f, at.x - 0.05f, at.y + w * 0.12f, at.y + w * 0.46f, at.z + h * 0.5f, at.z + h * 0.5f + 1.7f);
		b.tint = blue;
		b.plaque({ at.x - 0.05f, at.y + w * 0.29f, at.z + h * 0.5f + 0.85f }, kOnFront, kUp, w * 0.31f, 1.35f, 0.05f);
		b.tint = kSignWhite;
		letters(b, { at.x, at.y + w * 0.29f, at.z + h * 0.5f + 0.85f }, kOnFront, kUp, 0.85f, "EXIT 9", 0.2f);
		return;
	}
	for (float y : { -0.36f, 0.36f })
		b.plaque(o + V3{ 0.0f, w * y, -h * 0.22f }, kOnBack, kUp * -1.0f, arrow, 0.05f);
	b.tint = kSignRed;
	b.plaque(o - kUp * (h * 0.18f), kOnFront, kUp, w * 0.30f, h * 0.30f, 0.06f);
	b.tint = kSignWhite;
	letters(b, o - kUp * (h * 0.18f) + kFore * 0.06f, kOnFront, kUp, h * 0.19f, number);
}
void motorwaySign(Builder &b)
{
	prop(b, 0.11f);
	const bool down = hit(b);
	const Tint post = { 0.47f, 0.43f, 0.40f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	const float left = 36.6f, right = -35.6f;
	b.tint = post;
	b.box(-1.35f, 0.15f, right - 0.9f, right + 0.9f, down ? -0.9f : -13.0f, 38.0f, 0.12f);
	b.tint = kGalvanised;
	b.box(-1.7f, 0.5f, right - 1.4f, right + 1.4f, 0.0f, 0.7f, 0.1f);
	b.box(-1.7f, 0.5f, left - 1.4f, left + 1.4f, 0.0f, 0.7f, 0.1f);
	{ // the post the truck ran into
		const Loose leans(b, { -0.6f, left, 0.0f }, down ? -25.0f : 0.0f, 0.0f, 0.0f);
		b.tint = post;
		b.box(-0.75f, 0.75f, -0.9f, 0.9f, down ? -0.9f : -13.0f, 38.0f, 0.12f);
	}
	const Loose gantry(b, { -0.6f, right, 32.0f }, 0.0f, down ? -12.5f : 0.0f, down ? -5.0f : 0.0f);
	b.tint = post;
	truss(b, { 0.0f, 0.5f, 0.0f }, { 0.0f, 71.6f, 0.0f }, kUp * 4.6f, 12, 0.36f);
	roadPanel(b, { 0.95f, 21.5f, 1.8f }, 18.5f, 9.6f, "NORDHAL", "OSTERVIK", nullptr, true);
	{
		const Loose hangs(b, V3{ -0.6f, right, 32.0f } + (down ? V3{ 9.5f, 47.4f, -5.0f } : V3{ 0.95f, 47.0f, 1.0f }), 0.0f, down ? -12.5f : 0.0f, down ? -38.0f : 0.0f);
		roadPanel(b, {}, 19.5f, 9.6f, "BRELDA 18", nullptr, "A7", false);
	}
}
void directionBoard(Builder &b)
{
	prop(b, 0.12f);
	const bool down = hit(b);
	const Tint post = wood(0.34f, 0.30f, 0.26f);
	{
		const Loose stands(b, { 0.0f, 10.2f, 0.0f }, down ? -4.0f : 0.0f);
		b.tint = post;
		b.box(-0.7f, 0.7f, -0.7f, 0.7f, -0.2f, 8.8f, 0.1f);
	}
	{
		const Loose broken(b, { 0.0f, -10.2f, down ? 0.6f : 0.0f }, down ? -28.0f : 0.0f, 0.0f, down ? 38.0f : 0.0f);
		b.tint = post;
		b.box(-0.7f, 0.7f, -0.7f, 0.7f, -0.2f, 8.8f, 0.1f);
	}
	const Loose board_(b, down ? V3{ 1.4f, 0.6f, 7.8f } : V3{ 0.0f, 0.0f, 15.0f }, down ? -58.0f : 0.0f, 0.0f, down ? 12.0f : 0.0f);
	b.tint = { 0.075f, 0.075f, 0.08f, 0.7f, 0.0f, Plaster };
	b.box(-0.35f, 0.45f, -12.2f, 12.2f, -6.1f, 6.1f, 0.1f);
	b.tint = kGalvanised;
	for (float z : { -3.4f, 3.4f })
		b.box(0.4f, 0.8f, -11.6f, 11.6f, z - 0.4f, z + 0.4f);
	b.tint = post;
	b.box(-0.8f, 0.8f, -12.3f, 12.3f, -6.7f, -5.9f, 0.1f);
	b.tint = kSignWhite;
	b.plaque({ -0.35f, 0.0f, 0.1f }, kOnBack, kUp, 23.2f, 11.0f, 0.06f);
	const V3 o = { -0.41f, 0.0f, 0.1f };
	b.tint = kInk;
	auto at = [&](float x, float z) { return o + kOnBack * x + kUp * z; };
	letters(b, at(-6.6f, 4.0f), kOnBack, kUp, 1.5f, "GARMISK");
	letters(b, at(-7.4f, 1.9f), kOnBack, kUp, 1.5f, "TORLAU");
	letters(b, at(5.2f, 2.6f), kOnBack, kUp, 1.5f, "LINDORF");
	letters(b, at(4.6f, 0.5f), kOnBack, kUp, 1.5f, "HELM 4");
	letters(b, at(-8.6f, -4.0f), kOnBack, kUp, 1.3f, "400 M");
	auto road = [&](P2 p, P2 q, float w) { // one stroke of the plan of the junction
		const P2 d = { q.x - p.x, q.y - p.y };
		const float l = std::sqrt(d.x * d.x + d.y * d.y), nx = -d.y / l * w * 0.5f, ny = d.x / l * w * 0.5f;
		b.plaque(o, kOnBack, kUp, { { p.x - nx, p.y - ny }, { q.x - nx, q.y - ny }, { q.x + nx, q.y + ny }, { p.x + nx, p.y + ny } }, 0.05f);
	};
	road({ -1.8f, -4.8f }, { -1.8f, 3.0f }, 0.95f);
	b.plaque(at(-1.8f, 3.6f), kOnBack, kUp, { { -1.2f, -0.7f }, { 1.2f, -0.7f }, { 0.0f, 1.2f } }, 0.05f);
	road({ -1.8f, -3.4f }, { 1.3f, -1.0f }, 0.85f);
	road({ 9.2f, -4.8f }, { 9.2f, -2.4f }, 0.95f);
	b.plaque(at(9.2f, -1.9f), kOnBack, kUp, { { -1.1f, -0.6f }, { 1.1f, -0.6f }, { 0.0f, 1.0f } }, 0.05f);
	b.tint = kSignBlue;
	b.plaque(at(4.4f, -3.2f), kOnBack, kUp, 3.6f, 2.5f, 0.06f);
	b.tint = kSignWhite;
	letters(b, at(4.4f, -3.2f) - kFore * 0.06f, kOnBack, kUp, 1.2f, "B 9");
}
// A picture on a board: things are put on it across and up from its middle.
struct Canvas
{
	Builder &b;
	V3 at, right;
	V3 to(float x, float y, float off = 0.0f) const { return at + right * x + kUp * y + unit(cross(right, kUp)) * off; }
	void shape(Tint t, const Line &l, float off, float x = 0.0f, float y = 0.0f) const { b.tint = t; b.plaque(to(x, y, off), right, kUp, l, 0.05f); }
	void text(Tint t, float x, float y, float h, const char *what, float off, float bold = 0.2f) const { b.tint = t; letters(b, to(x, y, off), right, kUp, h, what, bold); }
};
void frameOf(Builder &b, float half, float low, float high, float thick)
{
	const Tint rim = { 0.55f, 0.54f, 0.52f, 0.5f, 0.3f };
	b.tint = { 0.12f, 0.12f, 0.13f, 0.7f };
	b.box(-thick, thick, -half + 0.3f, half - 0.3f, low + 0.3f, high - 0.3f);
	b.tint = rim;
	for (float z : { low, high - 0.75f })
		b.box(-thick - 0.25f, thick + 0.25f, -half, half, z, z + 0.75f, 0.1f);
	for (float y : { -half, half - 0.75f })
		b.box(-thick - 0.25f, thick + 0.25f, y, y + 0.75f, low + 0.75f, high - 0.75f, 0.1f);
}
// Four cats that say the same; on the other side an aeroplane.
void billboardCats(Builder &b)
{
	prop(b, 0.11f);
	const bool down = hit(b);
	const Tint post = wood(0.26f, 0.235f, 0.21f);
	for (int i = 0; i < 3; ++i)
	{
		const bool gone = down && i == 1;
		const Loose stands(b, { -3.5f, 13.4f * static_cast<float>(1 - i), gone ? -1.0f : 0.0f }, gone ? -16.0f : 0.0f, 0.0f, gone ? 24.0f : 0.0f);
		b.tint = post;
		b.box(-0.95f, 0.95f, -0.95f, 0.95f, down ? -4.0f : -7.8f, 29.0f, 0.12f);
	}
	const Loose board_(b, { -3.5f, 0.0f, 37.4f }, down ? 7.0f : 0.0f, down ? 6.0f : 0.0f, down ? 3.5f : 0.0f);
	b.tint = post;
	b.box(-1.8f, 1.8f, -16.6f, 16.6f, -9.3f, -8.3f, 0.12f);
	frameOf(b, 16.7f, -8.3f, 8.2f, 0.7f);
	const Canvas front = { b, { 0.7f, 0.0f, 0.0f }, kOnFront };
	static const Tint field[4] = { { 0.62f, 0.05f, 0.05f, 0.6f }, { 0.44f, 0.22f, 0.20f, 0.6f }, { 0.36f, 0.35f, 0.17f, 0.6f }, { 0.70f, 0.50f, 0.08f, 0.6f } };
	for (int i = 0; i < 4; ++i)
	{
		const float x = 7.85f * (static_cast<float>(i) - 1.5f);
		front.shape(field[i], oblong(7.85f, 15.0f), 0.0f, x, 0.0f);
		front.shape(kInk, { { -2.7f, -7.4f }, { 2.7f, -7.4f }, { 2.9f, -4.6f }, { 2.5f, -1.1f }, { 1.3f, -2.6f }, { -1.3f, -2.6f }, { -2.5f, -1.1f }, { -2.9f, -4.6f } }, 0.05f, x, 0.0f);
		for (float s : { -1.15f, 1.15f }) // eyes
		{
			front.shape(kSignWhite, disc(0.72f, 7), 0.1f, x + s, -4.4f);
			front.shape(kInk, disc(0.3f, 5), 0.15f, x + s + 0.15f, -4.5f);
		}
		front.shape(kSignWhite, { { -1.6f, -6.8f }, { 1.6f, -6.8f }, { 0.9f, -5.8f }, { -0.9f, -5.8f } }, 0.1f, x, 0.0f);
		front.shape(kSignWhite, { { -2.6f, 1.6f }, { -0.6f, 0.9f }, { 0.4f, -0.7f }, { 0.7f, 0.9f }, { 2.7f, 1.7f }, { 3.2f, 3.6f }, { 2.4f, 5.6f }, { 0.0f, 6.4f }, { -2.4f, 5.6f }, { -3.2f, 3.6f } }, 0.05f, x, 0.0f);
		front.text(kInk, x, 3.6f, 2.2f, "MU!", 0.1f, 0.22f);
	}
	const Canvas back = { b, { -0.7f, 0.0f, 0.0f }, kOnBack };
	back.shape({ 0.34f, 0.47f, 0.45f, 0.6f }, oblong(31.6f, 15.0f), 0.0f);
	back.shape({ 0.52f, 0.60f, 0.54f, 0.6f }, { { -15.8f, -7.5f }, { 15.8f, -7.5f }, { 15.8f, -3.4f }, { 4.0f, -4.6f }, { -6.0f, -3.0f }, { -15.8f, -4.4f } }, 0.05f);
	const Tint plane = { 0.72f, 0.73f, 0.68f, 0.6f };
	back.shape(plane, { { -14.0f, 3.4f }, { -12.6f, 2.4f }, { 6.0f, 0.8f }, { 11.5f, 0.6f }, { 13.4f, 1.6f }, { 12.4f, 3.0f }, { 8.0f, 4.0f }, { -9.6f, 4.4f }, { -12.2f, 6.8f }, { -14.2f, 6.9f } }, 0.1f);
	back.shape(shade(plane, 0.72f), { { -4.6f, 2.0f }, { -8.6f, -3.6f }, { -6.4f, -3.7f }, { 2.6f, 1.6f } }, 0.15f);
	back.shape(shade(plane, 0.85f), { { -2.0f, 4.1f }, { 3.4f, 3.8f }, { -1.6f, 6.6f }, { -3.4f, 6.7f } }, 0.15f);
	for (int i = 0; i < 9; ++i)
		back.shape(kInk, oblong(0.7f, 0.55f), 0.15f, -7.0f + 1.7f * static_cast<float>(i), 2.95f);
	back.shape(kInk, { { 9.6f, 2.6f }, { 11.6f, 2.0f }, { 11.4f, 2.9f }, { 9.8f, 3.3f } }, 0.15f);
	back.text({ 0.07f, 0.13f, 0.26f, 0.6f }, 5.4f, -4.9f, 3.0f, "FLY FAR", 0.1f);
}
// Trousers on a splash of yellow and what they cost; on the other side a fast car.
void billboardJeans(Builder &b)
{
	prop(b, 0.11f);
	const bool down = hit(b);
	const Tint post = wood(0.20f, 0.18f, 0.165f);
	{
		const Loose stands(b, { 0.0f, 11.6f, 0.0f }, down ? 3.0f : 0.0f, 0.0f, down ? 4.0f : 0.0f);
		b.tint = post;
		b.box(-0.95f, 0.95f, -0.95f, 0.95f, 0.0f, 25.4f, 0.12f);
	}
	{
		b.tint = post;
		b.box(-0.95f, 0.95f, -12.55f, -10.65f, 0.0f, down ? 10.0f : 12.7f, 0.12f);
		const Loose broken(b, { 0.0f, -11.6f, down ? 9.4f : 12.7f }, down ? -12.0f : 0.0f, 0.0f, down ? -42.0f : 0.0f);
		b.tint = post;
		b.box(-0.95f, 0.95f, -0.95f, 0.95f, 0.0f, 12.7f, 0.12f);
	}
	const Loose board_(b, { down ? -1.0f : 0.0f, 0.0f, down ? 33.4f : 35.0f }, down ? 6.0f : 0.0f, down ? -4.0f : 0.0f, down ? 13.0f : 0.0f);
	b.tint = post;
	b.box(-1.3f, 1.3f, -15.0f, 15.0f, -10.1f, -9.1f, 0.12f);
	frameOf(b, 15.2f, -9.1f, 9.3f, 0.7f);
	const Canvas front = { b, { 0.7f, 0.0f, 0.1f }, kOnFront };
	front.shape(kInk, oblong(28.8f, 17.0f), 0.0f);
	Line splash;
	for (int i = 0; i < 18; ++i)
	{
		const float a = 0.3490659f * static_cast<float>(i), r = ((i & 1) ? 5.6f : 8.0f) + 0.9f * chance(8, i);
		splash.push_back({ std::clamp(r * 1.02f * std::cos(a), -7.4f, 8.6f), std::clamp(r * std::sin(a), -8.4f, 8.4f) });
	}
	front.shape({ 0.86f, 0.70f, 0.10f, 0.6f }, splash, 0.05f, -6.9f, 0.0f);
	for (int i = 0; i < 7; ++i)
		front.shape(kSignRed, disc(0.7f + 0.7f * chance(9, i), 6), 0.1f, -6.9f + 6.4f * std::cos(0.9f * static_cast<float>(i) + 2.6f), 5.4f * std::sin(0.9f * static_cast<float>(i) + 2.6f));
	const Tint denim = { 0.08f, 0.20f, 0.42f, 0.7f };
	front.shape(denim, { { -3.6f, -7.6f }, { -1.6f, -7.8f }, { 0.1f, 1.9f }, { 2.4f, -7.6f }, { 4.4f, -7.0f }, { 2.4f, 7.8f }, { -2.2f, 7.8f } }, 0.15f, -6.9f);
	front.shape(shade(denim, 0.55f), oblong(4.4f, 0.9f), 0.2f, -6.8f, 7.1f);
	front.shape({ 0.86f, 0.70f, 0.10f, 0.6f }, oblong(0.7f, 0.7f), 0.25f, -6.8f, 7.1f);
	front.shape({ 0.62f, 0.27f, 0.12f, 0.6f }, { { -5.4f, -1.9f }, { 4.6f, -2.4f }, { 5.4f, 1.9f }, { -4.8f, 2.4f } }, 0.05f, 8.0f, 4.7f);
	front.text({ 0.90f, 0.78f, 0.60f, 0.6f }, 8.0f, 4.7f, 2.6f, "DUNO", 0.1f, 0.24f);
	b.tint = { 0.72f, 0.60f, 0.16f, 0.6f };
	print(b, front.to(8.0f, -3.4f, 0.05f), kOnFront, kUp, 11.0f, 9.0f, 5);
	const Canvas back = { b, { -0.7f, 0.0f, 0.1f }, kOnBack };
	back.shape({ 0.11f, 0.13f, 0.135f, 0.6f }, oblong(28.8f, 17.0f), 0.0f);
	back.shape({ 0.22f, 0.27f, 0.28f, 0.6f }, { { 1.4f, -8.5f }, { 14.4f, -8.5f }, { 14.4f, 8.5f }, { 5.2f, 8.5f } }, 0.05f);
	back.shape({ 0.30f, 0.33f, 0.34f, 0.6f }, oblong(5.6f, 9.5f), 0.05f, -10.8f, 2.6f);
	const Tint body = { 0.44f, 0.12f, 0.08f, 0.5f };
	back.shape(body, { { -9.6f, -0.6f }, { 9.4f, -0.8f }, { 10.4f, 0.8f }, { 8.6f, 2.0f }, { 4.4f, 2.7f }, { 1.4f, 5.2f }, { -4.2f, 5.2f }, { -7.2f, 3.0f }, { -10.4f, 2.6f } }, 0.1f);
	back.shape({ 0.42f, 0.50f, 0.52f, 0.5f }, { { -5.0f, 2.8f }, { 2.9f, 2.8f }, { 1.0f, 4.6f }, { -3.8f, 4.6f } }, 0.15f);
	for (float x : { -6.0f, 6.2f })
	{
		back.shape(kInk, disc(1.9f, 9), 0.15f, x, -0.6f);
		back.shape({ 0.55f, 0.55f, 0.55f, 0.5f }, disc(1.0f, 7), 0.2f, x, -0.6f);
	}
	back.text({ 0.62f, 0.55f, 0.24f, 0.6f }, 0.0f, -5.2f, 2.5f, "ROSSO 12", 0.05f);
}
}

namespace
{
// ---- gardens and gates of the East --------------------------------------------------------------

const Tint kJadeTiles = { 0.27f, 0.47f, 0.37f, 0.6f, 0.0f, Tiles }, kStrawTiles = { 0.62f, 0.55f, 0.30f, 0.65f, 0.0f, Tiles }, kOchre = { 0.60f, 0.42f, 0.12f, 0.6f, 0.0f, Smooth }, kLacquer = { 0.46f, 0.12f, 0.09f, 0.6f, 0.0f, Wood }, kVermilion = { 0.62f, 0.07f, 0.06f, 0.45f }, kJade = { 0.16f, 0.36f, 0.30f, 0.6f };

Line corners(float r, int n, float turn)
{
	Line l;
	for (int i = 0; i < n; ++i)
	{
		const float a = (turn + 360.0f * static_cast<float>(i) / static_cast<float>(n)) * 0.0174533f;
		l.push_back({ r * std::cos(a), r * std::sin(a) });
	}
	return l;
}
// A roof of glazed tiles, sagging down its slopes, its corners swept up; from the eaves to as many
// points above (a ridge, or all of them one point). low: the tiles along the eaves.
void sweptRoof(Builder &b, const Line &eave, const Line &top, float z0, float z1, float lift, Tint tiles, Tint low, Tint rib, float r, bool horns)
{
	const size_t n = eave.size();
	const float at[4] = { 0.0f, 0.38f, 0.74f, 1.0f };
	const float along[4] = { 0.0f, 0.2f, 0.5f, 0.8f };
	auto point = [&](size_t i, size_t k, float t) {
		const P2 a = eave[i], c = eave[(i + 1) % n], p = top[i], q = top[(i + 1) % n];
		const float s = along[k], far = std::fabs(2.0f * s - 1.0f), up = lift * far * far * far * (1.0f - t) * (1.0f - t);
		const P2 e = { a.x + (c.x - a.x) * s, a.y + (c.y - a.y) * s }, g = { p.x + (q.x - p.x) * s, p.y + (q.y - p.y) * s };
		return V3{ e.x + (g.x - e.x) * t, e.y + (g.y - e.y) * t, z0 + (z1 - z0) * (0.72f * t + 0.28f * t * t) + up };
	};
	auto next = [&](size_t i, size_t k, float t) { return k == 3u ? point((i + 1) % n, 0u, t) : point(i, k + 1u, t); };
	const float thick = r * 1.3f;
	for (int part = 0; part < 3; ++part)
	{
		b.tint = part == 0 ? low : tiles;
		++b.shape;
		for (size_t i = 0; i < n; ++i)
			for (size_t k = 0; k < 4u; ++k)
				b.face({ point(i, k, at[part]), next(i, k, at[part]), next(i, k, at[part + 1]), point(i, k, at[part + 1]) });
	}
	b.tint = shade(rib, 0.62f);
	++b.shape;
	Ring under;
	for (size_t i = 0; i < n; ++i)
		for (size_t k = 0; k < 4u; ++k)
		{
			const V3 p = point(i, k, 0.0f), q = next(i, k, 0.0f);
			b.face({ p - kUp * thick, q - kUp * thick, q, p });
			under.push_back({ p.x, p.y, z0 - thick });
		}
	std::reverse(under.begin(), under.end());
	b.face(under);
	b.tint = rib;
	for (size_t i = 0; i < n; ++i)
	{
		for (int k = 0; k < 3; ++k)
			b.rod(point(i, 0u, at[k]) + kUp * (r * 0.4f), point(i, 0u, at[k + 1]) + kUp * (r * 0.4f), r, 6);
		if (horns)
		{
			const V3 e = point(i, 0u, 0.0f), way = unit(V3{ e.x - point(i, 0u, 0.38f).x, e.y - point(i, 0u, 0.38f).y, 0.0f });
			b.turned(e - way * r, e + way * (r * 2.2f) + kUp * (r * 2.4f), { { 0.0f, r * 1.15f }, { 0.4f, r }, { 1.0f, r * 0.2f } }, 6);
		}
		const P2 p = top[i], q = top[(i + 1) % n];
		if (i < n / 2 && std::fabs(p.x - q.x) + std::fabs(p.y - q.y) > 1.0f)
			b.box(std::min(p.x, q.x) - r, std::max(p.x, q.x) + r, p.y - r * 0.9f, p.y + r * 0.9f, z1 - r * 0.6f, z1 + r * 1.3f, r * 0.3f);
	}
}
// The same over a rectangle: half as long, half as deep, half the ridge.
void longRoof(Builder &b, float x0, float x1, float half, float r0, float r1, float z0, float z1, float lift, Tint tiles, Tint low, Tint rib, float r, bool horns)
{
	sweptRoof(b, rect(x0, x1, -half, half), { { r0, 0.0f }, { r1, 0.0f }, { r1, 0.0f }, { r0, 0.0f } }, z0, z1, lift, tiles, low, rib, r, horns);
}
void post(Builder &b, float x, float y, float w, float z0, float z1, Tint paint)
{
	b.tint = kFooting;
	b.box(x - w * 0.72f, x + w * 0.72f, y - w * 0.72f, y + w * 0.72f, z0, z0 + w * 0.5f, w * 0.1f);
	b.tint = paint;
	b.box(x - w * 0.5f, x + w * 0.5f, y - w * 0.5f, y + w * 0.5f, z0 + w * 0.4f, z1, w * 0.08f);
}
// A gate of three bays over a road, the middle one higher.
void gateThree(Builder &b)
{
	prop(b, 0.15f);
	b.gives(24.0f, 0.0f, 15.0f);
	const float mid = 0.5f;
	for (float s : { -1.0f, 1.0f })
	{
		post(b, mid + s * 28.0f, 0.0f, 3.7f, 0.0f, 29.6f, kLacquer);
		post(b, mid + s * 43.4f, 0.0f, 3.7f, 0.0f, 23.4f, kLacquer);
		// The frieze between them, painted, over a beam that runs through.
		b.tint = kLacquer;
		b.box(mid + s * 36.0f - 9.8f, mid + s * 36.0f + 9.8f, -0.8f, 0.8f, 16.6f, 18.2f, 0.12f);
		b.tint = kVermilion;
		b.box(mid + s * 36.0f - 8.0f, mid + s * 36.0f + 8.0f, -0.5f, 0.5f, 18.1f, 23.0f);
		for (float side : { -1.0f, 1.0f })
		{
			const V3 right = side > 0.0f ? kOnLeft : kFore;
			b.tint = kOchre;
			b.plaque({ mid + s * 36.0f, side * 0.5f, 20.6f }, right, kUp, 11.0f, 3.2f, 0.16f);
			b.tint = kJade;
			b.plaque({ mid + s * 36.0f, side * 0.66f, 20.6f }, right, kUp, 10.2f, 2.4f, 0.12f);
			b.tint = kOchre;
			for (int i = -1; i <= 1; ++i)
				b.plaque({ mid + s * 36.0f + 3.2f * static_cast<float>(i), side * 0.78f, 20.6f }, right, kUp, { { -0.9f, 0.0f }, { 0.0f, -0.9f }, { 0.9f, 0.0f }, { 0.0f, 0.9f } }, 0.1f);
		}
	}
	b.tint = kLacquer;
	b.box(mid - 28.0f, mid + 28.0f, -0.9f, 0.9f, 21.8f, 23.8f, 0.14f);
	b.tint = kVermilion;
	b.box(mid - 26.4f, mid + 26.4f, -0.55f, 0.55f, 23.7f, 29.4f);
	for (float side : { -1.0f, 1.0f })
	{
		const V3 right = side > 0.0f ? kOnLeft : kFore;
		b.tint = kOchre;
		b.plaque({ mid, side * 0.55f, 26.6f }, right, kUp, 18.0f, 5.0f, 0.2f);
		b.tint = { 0.70f, 0.68f, 0.62f, 0.7f };
		b.plaque({ mid, side * 0.75f, 26.6f }, right, kUp, 17.0f, 4.1f, 0.12f);
		b.tint = kInk;
		writing(b, { mid, side * 0.87f, 26.6f }, right, kUp, 16.0f, 4.1f, "HFOT");
		for (float s : { -1.0f, 1.0f })
		{
			b.tint = kJade;
			b.plaque({ mid + s * 17.6f, side * 0.55f, 26.6f }, right, kUp, 13.6f, 3.4f, 0.16f);
			b.tint = kOchre;
			for (int i = -1; i <= 1; ++i)
				b.plaque({ mid + s * 17.6f + 4.1f * static_cast<float>(i), side * 0.71f, 26.6f }, right, kUp, { { -1.2f, 0.0f }, { 0.0f, -1.2f }, { 1.2f, 0.0f }, { 0.0f, 1.2f } }, 0.12f);
		}
	}
	const Tint low = { 0.34f, 0.52f, 0.41f, 0.6f, 0.0f, Tiles };
	for (float s : { -1.0f, 1.0f })
	{
		// Brackets that carry the eaves.
		b.tint = kJade;
		for (float x : { 28.0f, 14.0f })
			b.box(mid + s * x - 1.4f, mid + s * x + 1.4f, -4.6f, 4.6f, 28.4f, 29.9f, 0.3f);
		b.box(mid + s * 43.4f - 1.4f, mid + s * 43.4f + 1.4f, -4.2f, 4.2f, 22.4f, 23.9f, 0.3f);
		const float inner = mid + s * 30.6f, outer = mid + s * 52.0f;
		longRoof(b, std::min(inner, outer), std::max(inner, outer), 7.4f, std::min(mid + s * 34.0f, mid + s * 46.4f), std::max(mid + s * 34.0f, mid + s * 46.4f), 24.0f, 29.9f, 1.2f, kJadeTiles, low, kOchre, 0.48f, false);
	}
	longRoof(b, mid - 34.4f, mid + 34.4f, 8.0f, mid - 22.4f, mid + 22.4f, 30.0f, 39.0f, 1.9f, kJadeTiles, low, kOchre, 0.6f, true);
}
void gateSmall(Builder &b)
{
	prop(b, 0.15f);
	b.gives(9.0f, 3.0f, 9.0f);
	const Tint paint = { 0.48f, 0.17f, 0.15f, 0.65f, 0.0f, Wood };
	for (float x : { -11.8f, 11.8f })
		for (float y : { -4.7f, 4.7f })
		{
			const bool kicked = hit(b) && x > 0.0f && y > 0.0f;
			const Loose stands(b, { x + (kicked ? 2.4f : 0.0f), y + (kicked ? 2.0f : 0.0f), 0.0f }, kicked ? 8.0f : 0.0f, 0.0f, kicked ? 8.0f : 0.0f);
			post(b, 0.0f, 0.0f, 2.5f, 0.0f, 19.6f, paint);
		}
	b.tint = kOchre;
	for (float y : { -4.7f, 4.7f })
	{
		b.box(-14.4f, 14.4f, y - 0.7f, y + 0.7f, 18.0f, 19.7f, 0.12f);
		const V3 right = y > 0.0f ? kOnLeft : kFore;
		b.tint = kJade;
		repeat(b, { 4.6f, 0.0f, 0.0f }, 5);
		b.plaque({ -9.2f, y + (y > 0.0f ? 0.7f : -0.7f), 18.85f }, right, kUp, 3.2f, 0.9f, 0.14f);
		b.use(kOchre);
	}
	for (float x : { -11.8f, 11.8f })
		b.box(x - 0.7f, x + 0.7f, -4.7f, 4.7f, 18.0f, 19.7f, 0.12f);
	b.tint = kJade;
	for (float x : { -11.8f, 11.8f })
		for (float y : { -4.7f, 4.7f })
			b.box(x - 3.2f, x + 3.2f, y - 1.0f, y + 1.0f, 19.4f, 20.5f, 0.3f);
	longRoof(b, -22.7f, 22.7f, 7.5f, -3.6f, 3.6f, 20.7f, 27.4f, 0.5f, { 0.19f, 0.42f, 0.34f, 0.6f, 0.0f, Tiles }, kStrawTiles, { 0.13f, 0.40f, 0.28f, 0.55f, 0.0f, Smooth }, 0.55f, false);
}
// A bell of bronze in a frame of heavy timber, and a log on chains to strike it.
void giantBell(Builder &b)
{
	prop(b, 0.13f);
	const Tint timber = wood(0.31f, 0.20f, 0.15f), bronze = { 0.32f, 0.36f, 0.33f, 0.5f, 0.25f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, relief = { 0.60f, 0.62f, 0.58f, 0.45f, 0.3f };
	auto trestle = [&](float y, float lean) {
		const Loose stands(b, { 0.2f, y, 0.2f }, 0.0f, 0.0f, lean);
		b.tint = timber;
		for (float s : { -1.0f, 1.0f })
			b.box(s * 11.7f - 1.45f, s * 11.7f + 1.45f, -1.45f, 1.45f, 0.0f, 18.2f, 0.18f);
		b.box(-13.2f, 13.2f, -1.6f, 1.6f, 17.8f, 21.0f, 0.2f);
		b.tint = kIron;
		for (float s : { -1.0f, 1.0f })
			for (float side : { -1.0f, 1.0f })
				b.plaque({ s * 11.7f, side * 1.45f, 16.0f }, side > 0.0f ? kOnLeft : kFore, kUp, 3.0f, 0.8f, 0.2f);
	};
	trestle(-16.4f, 0.0f);
	trestle(3.0f, 0.0f);
	const V3 at = { 0.2f, -16.4f, 3.4f };
	b.tint = bronze;
	b.turned(at, at + kUp * 13.2f, { { 0.0f, 5.9f }, { 0.0f, 6.75f }, { 0.08f, 6.8f }, { 0.16f, 6.4f }, { 0.60f, 5.8f }, { 0.80f, 5.2f }, { 0.93f, 3.7f }, { 1.0f, 1.3f } }, 14, false);
	b.tint = relief;
	for (float z : { 0.14f, 0.56f, 0.72f })
		b.turned(at + kUp * (13.2f * z), at + kUp * (13.2f * z + 0.8f), { { 0.0f, 6.45f - z * 1.0f }, { 0.3f, 6.85f - z * 1.0f }, { 0.7f, 6.82f - z * 1.0f }, { 1.0f, 6.3f - z * 1.0f } }, 14, false);
	for (int i = 0; i < 8; ++i) // bosses in the broad band
	{
		const float a = 0.7853982f * static_cast<float>(i);
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		b.plaque(at + out * 5.9f + kUp * 8.4f, unit(cross(kUp, out)), kUp, disc(0.62f, 6), 0.35f);
	}
	b.tint = kBore;
	b.turned(at + kUp * 0.5f, at + kUp * 0.6f, { { 0.0f, 5.9f }, { 1.0f, 5.9f } }, 14);
	b.tint = kIron; // what it hangs by
	for (float s : { -1.0f, 1.0f })
		b.rod(at + V3{ s * 1.1f, 0.0f, 12.8f }, at + V3{ s * 0.5f, 0.0f, 14.8f }, 0.4f, 6);
	b.box(-1.4f, 1.8f, at.y - 1.9f, at.y + 1.9f, 17.4f, 18.1f, 0.1f);
	const bool down = hit(b);
	const V3 log = down ? V3{ 0.2f, 5.0f, 4.6f } : V3{ 0.2f, 6.4f, 6.4f };
	{
		const Loose ram(b, log, 0.0f, 0.0f, down ? -16.0f : 0.0f);
		b.tint = wood(0.42f, 0.32f, 0.25f);
		b.box(-1.35f, 1.35f, -13.0f, 13.0f, -1.35f, 1.35f, 0.3f);
		b.tint = kIron;
		for (float y : { -11.6f, -3.4f, 10.8f })
			b.box(-1.5f, 1.5f, y - 0.5f, y + 0.5f, -1.5f, 1.5f, 0.05f);
	}
	for (float s : { -1.0f, 1.0f })
	{
		const V3 from = { 0.2f + s * 6.0f, 3.0f, 17.9f }, to = { 0.2f + s * 1.3f, 3.0f, 7.4f }, step = (to - from) * (1.0f / 7.0f), way = unit(step), side = unit(cross(way, kLeft));
		b.tint = shade(kIron, 0.7f);
		for (int k = 0; k < 2; ++k) // links, each a quarter turned to the last
		{
			when(b, !(down && s > 0.0f), [&] {
				b.stamps.clear();
				for (int i = k; i < 7; i += 2)
					b.stamps.push_back({ b.part, step * static_cast<float>(i) });
				const V3 o = k ? kLeft : side;
				const V3 p = from + step * static_cast<float>(k);
				for (float e : { -1.0f, 1.0f })
					bar(b, p - step * 0.12f + o * (e * 0.38f), p + step * 1.12f + o * (e * 0.38f), 0.26f);
				b.use(b.tint);
			});
		}
	}
}
// A well under a roof on five thin posts.
void gardenWell(Builder &b)
{
	prop(b, 0.13f);
	const Line plan = corners(6.5f, 5, -90.0f);
	b.tint = { 0.27f, 0.155f, 0.14f, 0.92f, 0.0f, Brick, 0.15f, 0.11f, 0.10f };
	b.loft({ flat(grown(plan, 0.05f), 0.0f), flat(grown(plan, -0.1f), 5.0f) }, false, false);
	b.tint = { 0.30f, 0.20f, 0.18f, 0.9f, 0.0f, Concrete };
	b.loft({ flat(grown(plan, -0.1f), 4.9f), flat(grown(plan, 0.25f), 5.1f), flat(grown(plan, 0.25f), 6.0f), flat(grown(plan, -1.25f), 6.0f), flat(grown(plan, -1.25f), 3.2f) }, false, false);
	b.tint = { 0.05f, 0.09f, 0.10f, 0.08f }; // water, far down
	++b.shape;
	b.face(flat(grown(plan, -1.25f), 3.3f));
	b.gives(3.0f, 3.0f, 5.0f);
	b.tint = kOldPole;
	b.tint.r *= 0.7f;
	const Line at = corners(5.2f, 5, -90.0f);
	for (P2 p : at)
		b.rod({ p.x, p.y, 5.8f }, { p.x * 0.96f, p.y * 0.96f, 12.6f }, 0.27f, 6);
	b.rod({ at[1].x * 0.9f, at[1].y * 0.9f, 8.7f }, { at[4].x * 0.9f, at[4].y * 0.9f, 8.7f }, 0.42f, 8); // the winch, a bucket on its rope
	b.tint = wood(0.44f, 0.31f, 0.17f);
	b.turned({ 0.0f, at[1].y * 0.9f, 4.6f }, { 0.0f, at[1].y * 0.9f, 6.5f }, { { 0.0f, 0.75f }, { 1.0f, 1.0f }, { 1.0f, 0.85f }, { 0.4f, 0.75f } }, 8, true);
	b.tint = shade(kPaling, 1.0f);
	bar(b, { 0.0f, at[1].y * 0.9f, 6.3f }, { 0.0f, at[1].y * 0.9f, 8.4f }, 0.1f);
	sweptRoof(b, corners(6.75f, 5, -90.0f), Line(5, P2{ 0.0f, 0.0f }), 11.7f, 16.6f, 1.1f, { 0.26f, 0.44f, 0.36f, 0.6f, 0.0f, Tiles }, kStrawTiles, { 0.52f, 0.41f, 0.17f, 0.6f, 0.0f, Smooth }, 0.32f, false);
	b.turned({ 0.0f, 0.0f, 16.3f }, { 0.0f, 0.0f, 17.4f }, { { 0.0f, 0.55f }, { 0.4f, 0.4f }, { 0.6f, 0.45f }, { 1.0f, 0.0f } }, 6, false);
}
// A pavilion with five sides, red posts, rails with fretwork, a green roof swept up at its corners.
void gazeboAncient(Builder &b)
{
	prop(b, 0.14f);
	b.gives(6.0f, 5.0f, 8.0f);
	const Tint pink = { 0.58f, 0.52f, 0.54f, 0.85f, 0.0f, Ground };
	b.tint = pink;
	b.plates = 0.7f;
	b.plate(corners(13.3f, 5, 0.0f), 0.0f, 1.3f, 0.15f);
	b.plate(corners(12.5f, 5, 0.0f), 1.2f, 2.3f, 0.15f);
	b.plates = 1.25f;
	const Line at = corners(10.4f, 5, 0.0f), eave = corners(13.4f, 5, 0.0f);
	for (size_t i = 0; i < 5u; ++i)
	{
		b.tint = kFooting;
		b.turned({ at[i].x, at[i].y, 2.2f }, { at[i].x, at[i].y, 2.9f }, { { 0.0f, 1.15f }, { 1.0f, 0.95f } }, 8);
		b.tint = kVermilion;
		b.rod({ at[i].x, at[i].y, 2.8f }, { at[i].x, at[i].y, 17.4f }, 0.78f, 8);
		const P2 q = at[(i + 1u) % 5u];
		const V3 p0 = { at[i].x, at[i].y, 0.0f }, p1 = { q.x, q.y, 0.0f }, d = unit(p1 - p0), out = unit(cross(d, kUp)), m = (p0 + p1) * 0.5f;
		const float w = std::sqrt(dot(p1 - p0, p1 - p0)) - 1.4f;
		b.tint = kVermilion; // the beam above, a green frieze on it
		strut(b, p0 + kUp * 16.4f, p1 + kUp * 16.4f, 1.0f, 1.7f);
		b.tint = kJade;
		b.plaque(m + out * 0.5f + kUp * 16.4f, d, kUp, w * 0.7f, 0.9f, 0.12f);
		if (i == 0u || i == 4u ? false : true) // two sides stand open
			for (float side : { 1.0f, -1.0f })
			{
				const V3 o = m + out * (0.28f * side) + kUp * 4.7f, x = d * side;
				b.tint = { 0.66f, 0.62f, 0.56f, 0.7f };
				b.plaque(o - out * (0.28f * side), x, kUp, w, 4.2f, 0.28f);
				b.tint = kLacquer;
				for (float z : { -1.9f, 1.9f })
					b.plaque(o + kUp * z, x, kUp, w, 0.5f, 0.2f);
				b.tint = kJade;
				for (float s : { -1.0f, 1.0f })
				{
					b.plaque(o + kUp * (s * 1.05f), x, kUp, w * 0.68f, 0.34f, 0.1f);
					b.plaque(o + d * (s * w * 0.32f), x, kUp, 0.34f, 2.4f, 0.1f);
					b.plaque(o + d * (s * w * 0.14f), x, kUp, 0.34f, 1.5f, 0.1f);
				}
				b.plaque(o + kUp * 0.55f, x, kUp, w * 0.30f, 0.3f, 0.1f);
				b.plaque(o - kUp * 0.55f, x, kUp, w * 0.30f, 0.3f, 0.1f);
			}
	}
	sweptRoof(b, eave, Line(5, P2{ 0.0f, 0.0f }), 17.3f, 25.2f, 2.6f, { 0.30f, 0.50f, 0.41f, 0.6f, 0.0f, Tiles }, { 0.24f, 0.43f, 0.35f, 0.6f, 0.0f, Tiles }, kOchre, 0.42f, true);
	b.tint = kOchre;
	b.turned({ 0.0f, 0.0f, 24.6f }, { 0.0f, 0.0f, 27.2f }, { { 0.0f, 1.0f }, { 0.25f, 0.8f }, { 0.3f, 0.45f }, { 0.55f, 0.75f }, { 0.75f, 0.35f }, { 1.0f, 0.0f } }, 8, false);
}
void bannerRed(Builder &b)
{
	prop(b, 0.13f);
	const bool torn = hit(b);
	b.tint = { 0.52f, 0.52f, 0.53f, 0.45f, 0.3f };
	b.turned({}, { 0.0f, 0.0f, 29.0f }, { { 0.0f, 0.95f }, { 0.02f, 0.95f }, { 0.03f, 0.36f }, { 1.0f, 0.32f } }, 8);
	const Loose hangs(b, { 0.0f, 0.0f, 28.4f }, torn ? 4.0f : 0.0f);
	b.tint = { 0.52f, 0.52f, 0.53f, 0.45f, 0.3f };
	b.rod({ -5.7f, 0.0f, 0.0f }, { 5.8f, 0.0f, 0.0f }, 0.36f, 6);
	b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { { 0.0f, 0.5f }, { 0.5f, 0.5f }, { 1.0f, 0.0f } }, 6, false);
	const Tint red = { 0.68f, 0.025f, 0.03f, 0.9f, 0.0f, Cloth, 0.56f, 0.02f, 0.025f, 0.7f };
	const int n = 6;
	for (int i = 0; i < n; ++i) // in folds; torn, they are of all lengths
	{
		const float x0 = -4.7f + 9.4f * static_cast<float>(i) / n, x1 = x0 + 9.4f / n, y0 = (i & 1) ? 0.25f : -0.25f, foot = -17.6f + (torn ? 4.2f + 3.6f * chance(21, i) : 0.0f), foot1 = -17.6f + (torn ? 4.2f + 3.6f * chance(21, i + 1) : 0.0f);
		b.tint = red;
		auto sheets = [&](float z0, float z1, float w0, float w1) { film(b, { { x0, w0, z0 }, { x1, -w0, z0 }, { x1, -w1, z1 }, { x0, w1, z1 } }); };
		++b.shape;
		film(b, { { x0, y0 * 1.6f, foot }, { x1, -y0 * 1.6f, foot1 }, { x1, -y0, -9.0f }, { x0, y0, -9.0f } });
		sheets(-9.0f, 0.0f, y0, y0 * 0.3f);
		b.tint = kOchre;
		b.tint.kind = Cloth; b.tint.r2 = 0.5f; b.tint.g2 = 0.34f; b.tint.b2 = 0.1f; b.tint.blotch = 0.4f;
		when(b, !torn, [&] {
			for (float side : { 1.0f, -1.0f })
			{
				const V3 off = kLeft * (0.05f * side), p = V3{ x0, y0 * 1.6f, -17.6f } + off, q = V3{ x1, -y0 * 1.6f, -17.6f } + off;
				++b.shape;
				if (side > 0.0f)
					b.face({ q, p, p + kUp * 0.7f, q + kUp * 0.7f });
				else
					b.face({ p, q, q + kUp * 0.7f, p + kUp * 0.7f });
			}
		});
	}
	b.tint = shade(red, 0.12f); // our own writing on its back
	when(b, !torn, [&] {
		for (int i = 0; i < 4; ++i)
			for (float x : { -2.35f, 2.35f })
				if (x < 0.0f || i < 3)
					glyph(b, { x, -0.55f, -3.6f - 3.3f * static_cast<float>(i) }, kFore, kUp, 2.9f, "HOTFCOZH"[i * 2 + (x > 0.0f ? 1 : 0)]);
	});
	b.tint = kGold; // tassels
	for (float x : { -5.3f, 5.4f })
	{
		bar(b, { x, 0.0f, 0.1f }, { x, 0.0f, -2.6f }, 0.12f);
		b.turned({ x, 0.0f, -2.4f }, { x, 0.0f, -5.4f }, { { 0.0f, 0.2f }, { 0.08f, 0.42f }, { 0.16f, 0.2f }, { 1.0f, 0.46f } }, 6);
	}
}
void lanternRound(Builder &b)
{
	prop(b, 0.16f);
	const Loose hangs(b, { 0.0f, 0.0f, 6.8f }, hit(b) ? 9.0f : 0.0f, 0.0f, hit(b) ? -7.0f : 0.0f);
	b.tint = kInk;
	b.box(-0.75f, 0.75f, -0.75f, 0.75f, -0.75f, 0.0f, 0.1f);
	b.box(-0.6f, 0.6f, -0.6f, 0.6f, -5.35f, -4.75f, 0.1f);
	const Line ball = { { 0.0f, 0.75f }, { 0.08f, 1.45f }, { 0.28f, 2.25f }, { 0.5f, 2.42f }, { 0.72f, 2.15f }, { 0.93f, 1.3f }, { 1.0f, 0.7f } };
	const V3 top = { 0.0f, 0.0f, -0.6f }, low = { 0.0f, 0.0f, -4.85f };
	const Tint paper = { 0.76f, 0.20f, 0.09f, 0.7f };
	b.tint = paper;
	b.turned(top, low, ball, 12, false);
	Line lit_ = ball;
	for (P2 &p : lit_)
		p.y += 0.03f;
	glowing(b, { 1.0f, 0.30f, 0.10f }, [&] { b.turned(top, low, lit_, 12, false); });
	b.tint = shade(kInk, 1.0f); // a word on it
	for (int i = 0; i < 2; ++i)
	{
		const float a = (i == 0 ? 210.0f : 240.0f) * 0.0174533f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		glyph(b, V3{ 0.0f, 0.0f, -2.75f } + out * 2.44f, unit(cross(kUp, out)), kUp, 1.25f, i == 0 ? 'O' : 'H');
	}
	b.tint = { 0.86f, 0.36f, 0.10f, 0.6f }; // its ribs of cane
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i) + 0.02f;
		for (size_t k = 1; k + 2 < ball.size(); ++k)
		{
			auto at = [&](P2 p) { return top + (low - top) * p.x + V3{ std::cos(a), std::sin(a), 0.0f } * (p.y * 0.985f); };
			bar(b, at(ball[k]), at(ball[k + 1]), 0.10f);
		}
	}
	b.tint = { 0.72f, 0.10f, 0.08f, 0.9f };
	b.turned({ 0.0f, 0.0f, -5.3f }, { 0.0f, 0.0f, -6.8f }, { { 0.0f, 0.12f }, { 0.12f, 0.3f }, { 0.25f, 0.16f }, { 1.0f, 0.34f } }, 6);
}
// A lantern of a palace: six panes in a red frame, a skirt of brocade round its top, fringes.
void lanternPalace(Builder &b)
{
	prop(b, 0.16f);
	const bool torn = hit(b);
	const Loose hangs(b, { 0.0f, 0.0f, 8.2f }, torn ? -8.0f : 0.0f, 0.0f, torn ? 6.0f : 0.0f);
	const Tint red = { 0.60f, 0.03f, 0.04f, 0.6f }, brocade = { 0.68f, 0.43f, 0.15f, 0.7f }, fringe = { 0.52f, 0.03f, 0.05f, 0.9f };
	b.tint = red;
	b.rod({ 0.0f, 0.0f, -7.7f }, {}, 0.12f, 5);
	auto ring = [&](float r, float z) { return flat(around(0.0f, 0.0f, r, 6), z); };
	const Ring high = ring(1.35f, -2.2f), low = ring(1.0f, -5.4f);
	b.tint = brocade;
	b.loft({ low, high }, false, false);
	glowing(b, { 1.0f, 0.52f, 0.20f }, [&] { b.loft({ ring(1.03f, -5.35f), ring(1.38f, -2.2f) }, false, false); });
	b.tint = red;
	b.loft({ ring(1.7f, -2.3f), ring(1.72f, -2.05f), ring(0.35f, -1.7f) }, true, true);
	b.loft({ ring(1.02f, -5.8f), ring(1.1f, -5.35f) }, true, true);
	for (size_t i = 0; i < 6u; ++i)
	{
		const size_t j = (i + 1u) % 6u;
		b.tint = red;
		bar(b, low[i], high[i], 0.11f);
		const V3 a = ring(1.7f, -2.15f)[i], c = ring(1.7f, -2.15f)[j], m = (a + c) * 0.5f, out = unit(V3{ m.x, m.y, 0.0f }), drop = torn && (i & 1u) ? unit(out * 1.1f - kUp) : unit(out * 0.3f - kUp);
		const V3 p = a + drop * 1.15f, q = c + drop * 1.15f;
		b.tint = brocade;
		film(b, { p, q, c, a });
		b.tint = red; // a flower on the skirt and on the pane
		b.plaque((p + q + c + a) * 0.25f + out * 0.06f, unit(q - p), unit(a - p), { { -0.55f, 0.0f }, { 0.0f, -0.4f }, { 0.55f, 0.0f }, { 0.0f, 0.4f } }, 0.03f);
		const V3 pane = (low[i] + low[j] + high[i] + high[j]) * 0.25f;
		b.plaque(pane + out * 0.05f - kUp * 0.35f, unit(low[j] - low[i]), unit(high[i] + high[j] - low[i] - low[j]), { { -0.4f, 0.0f }, { 0.0f, -0.75f }, { 0.4f, 0.0f }, { 0.0f, 0.75f } }, 0.03f);
		b.tint = red;
		bar(b, p, q, 0.09f);
		b.tint = fringe;
		const V3 lp = low[i] + kUp * -0.4f, lq = low[j] + kUp * -0.4f;
		for (int k = 0; k < 5; ++k)
		{
			const float t = (static_cast<float>(k) + 0.08f) * 0.2f, u = t + 0.13f;
			film(b, { p + (q - p) * t + drop * (0.75f + 0.25f * chance(4, k)), p + (q - p) * u + drop * (0.75f + 0.25f * chance(4, k)), p + (q - p) * u, p + (q - p) * t });
			film(b, { lp + (lq - lp) * t - kUp * (0.8f + 0.3f * chance(5, k)), lp + (lq - lp) * u - kUp * (0.8f + 0.3f * chance(5, k)), lp + (lq - lp) * u, lp + (lq - lp) * t });
		}
	}
	b.tint = kGold;
	b.turned({ 0.0f, 0.0f, -1.75f }, { 0.0f, 0.0f, -1.0f }, { { 0.0f, 0.4f }, { 0.5f, 0.3f }, { 1.0f, 0.1f } }, 6);
}
// A lantern of stone on four bowed legs.
void lanternStone(Builder &b)
{
	prop(b, 0.17f);
	const Tint stone = { 0.40f, 0.42f, 0.44f, 0.88f, 0.0f, Plaster };
	b.tint = stone;
	for (int i = 0; i < 4; ++i) // each side of the foot an arch, spreading to the ground
	{
		b.aim({}, 0.0f, 90.0f * static_cast<float>(i));
		static const Line arch = { { -1.7f, 0.0f }, { -0.85f, 0.0f }, { -0.72f, 0.62f }, { -0.38f, 1.0f }, { 0.38f, 1.0f }, { 0.72f, 0.62f }, { 0.85f, 0.0f }, { 1.7f, 0.0f }, { 1.36f, 0.75f }, { 1.05f, 1.7f }, { -1.05f, 1.7f }, { -1.36f, 0.75f } };
		auto ring = [&](float in) { Ring r; for (P2 p : arch) { const float out = p.y < 0.01f ? 1.7f : p.y < 0.8f ? 1.36f : p.y < 1.1f ? 1.26f : 1.05f; r.push_back({ out - in, p.x * (out - in) / out, p.y }); } return r; };
		b.block({ ring(0.42f), ring(0.0f) });
	}
	b.level();
	b.box(-1.12f, 1.12f, -1.12f, 1.12f, 1.6f, 2.0f, 0.1f);
	b.box(-0.92f, 0.92f, -0.92f, 0.92f, 1.95f, 3.45f, 0.05f);
	for (V3 right : { kOnFront, kOnLeft, kOnBack, kFore })
	{
		const V3 out = unit(cross(right, kUp)), m = out * 0.92f + kUp * 2.7f;
		b.tint = kBore;
		b.plaque(m, right, kUp, 1.15f, 1.0f, 0.03f);
		glowing(b, { 1.0f, 0.78f, 0.36f }, [&] { sheet(b, m + out * 0.05f, right, kUp, 1.12f, 0.96f); });
		b.tint = stone;
		b.plaque(m, right, kUp, 0.24f, 1.0f, 0.12f);
		b.plaque(m, right, kUp, 1.15f, 0.2f, 0.12f);
	}
	const bool down = hit(b);
	const Loose cap(b, down ? V3{ 0.1f, 0.35f, 3.55f } : V3{ 0.0f, 0.0f, 3.42f }, down ? -6.0f : 0.0f, down ? 28.0f : 0.0f, down ? -16.0f : 0.0f);
	b.tint = stone;
	auto ring = [&](float r, float z) { return rectAt(-r, r, -r, r, z); };
	b.loft({ ring(1.0f, -0.05f), ring(1.68f, 0.05f), ring(1.70f, 0.38f), ring(1.05f, 0.78f), ring(0.40f, 1.38f) }, true, true);
	b.loft({ ring(0.22f, 1.35f), ring(0.48f, 1.62f), ring(0.46f, 1.74f), ring(0.05f, 2.0f) }, false, true);
}
void pondDock(Builder &b)
{
	prop(b, 0.13f);
	const Tint red = wood(0.47f, 0.23f, 0.22f), green = wood(0.36f, 0.42f, 0.32f), post_ = wood(0.27f, 0.18f, 0.11f);
	const bool down = hit(b);
	b.tint = shade(red, 0.8f);
	b.box(-6.7f, 6.7f, -16.9f, 16.9f, 0.0f, 1.5f);
	const int n = 11;
	for (int k = 0; k < 3; ++k) // the planks, two of them gone if it was hit
	{
		b.stamps.clear();
		for (int i = k; i < n; i += 3)
			b.stamps.push_back({ b.part, { 0.0f, 2.72f * static_cast<float>(i - k), 0.0f } });
		b.tint = shade(red, 0.94f + 0.08f * static_cast<float>(k));
		when(b, !(down && k == 1), [&] { b.plate(rect(-5.7f, 5.7f, -14.9f + 2.72f * static_cast<float>(k), -12.3f + 2.72f * static_cast<float>(k)), 1.4f, 2.55f, 0.1f); });
	}
	b.use(red);
	when(b, down, [&] {
		b.tint = shade(red, 0.9f);
		b.plate({ { -5.7f, -12.1f }, { 1.6f, -12.1f }, { 2.6f, -9.7f }, { -5.7f, -9.6f } }, 1.4f, 2.55f, 0.1f);
		b.plate({ { -2.0f, 4.2f }, { 5.7f, 4.2f }, { 5.7f, 6.7f }, { -0.4f, 6.7f } }, 1.4f, 2.55f, 0.1f);
	});
	b.tint = green;
	b.frame(-7.0f, 7.0f, -17.2f, 17.2f, 1.45f, 1.3f, 1.45f);
	b.tint = shade(green, 0.8f);
	for (float x : { -6.6f, 6.6f })
		for (float y : { -16.8f, 0.0f, 16.8f })
			b.box(x - 0.75f, x + 0.75f, y - 0.75f, y + 0.75f, 0.0f, 3.2f, 0.12f);
	for (float y : { -13.4f, 13.4f })
	{
		const bool leans = down && y > 0.0f;
		const Loose stands(b, { -3.7f, y, 2.4f }, leans ? 8.0f : 0.0f, 0.0f, leans ? 12.0f : 0.0f);
		b.tint = post_;
		b.box(-1.0f, 1.0f, -1.0f, 1.0f, 0.0f, 8.8f, 0.15f);
		b.tint = { 0.52f, 0.50f, 0.27f, 0.95f };
		for (float z : { 6.3f, 7.0f, 7.7f }) // a mooring rope
			b.box(-1.18f, 1.18f, -1.18f, 1.18f, z, z + 0.5f, 0.15f);
		tube(b, { { -1.1f, 0.2f, 6.6f }, { -2.2f, 0.6f, 5.6f }, { -2.5f, 0.8f, 3.4f } }, 0.2f, 5);
	}
}
void tomb(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint base = { 0.44f, 0.34f, 0.20f, 0.88f, 0.0f, Plaster }, stone = { 0.54f, 0.49f, 0.40f, 0.85f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f };
	b.tint = base;
	b.loft({ rectAt(-3.2f, 3.2f, -8.0f, 8.0f, 0.0f), rectAt(-3.2f, 3.2f, -8.0f, 8.0f, 1.2f), rectAt(-2.75f, 2.75f, -7.55f, 7.55f, 1.75f), rectAt(-2.75f, 2.75f, -7.55f, 7.55f, 2.0f) }, false, false);
	b.loft({ rectAt(-2.55f, 2.55f, -7.35f, 7.35f, 1.95f), rectAt(-2.55f, 2.55f, -7.35f, 7.35f, 2.75f) }, false, false);
	b.tint = stone;
	{ // the lid; it broke in two
		const Loose half(b, { 0.0f, 0.0f, broken ? 2.5f : 2.7f }, broken ? 3.0f : 0.0f, broken ? 3.0f : 0.0f, broken ? -4.0f : 0.0f);
		b.plate({ { -2.8f, -7.6f }, { 2.8f, -7.6f }, { 2.8f, -0.4f }, { 0.9f, -1.0f }, { -0.6f, -0.1f }, { -2.8f, -0.7f } }, 0.0f, 0.65f, 0.1f);
	}
	b.plate({ { -2.8f, -0.7f }, { -0.6f, -0.1f }, { 0.9f, -1.0f }, { 2.8f, -0.4f }, { 2.8f, 6.0f }, { -2.8f, 6.0f } }, 2.7f, 3.35f, 0.1f);
	b.tint = shade(stone, 0.72f);
	b.plaque({ 0.0f, 2.9f, 3.35f }, kOnTop, kLeft, disc(1.45f, 10), 0.08f);
	b.tint = shade(stone, 1.1f);
	b.plaque({ 0.0f, 2.9f, 3.43f }, kOnTop, kLeft, disc(1.1f, 10), 0.05f);
	const Loose head(b, { 0.0f, 6.7f, 2.7f }, 0.0f, broken ? 4.0f : 0.0f, broken ? -5.0f : 0.0f);
	b.tint = stone;
	b.slab({ { -2.4f, 0.0f }, { 2.4f, 0.0f }, { 1.95f, 2.6f }, { -1.95f, 2.6f } }, -0.65f, 0.65f, 0.08f);
	b.slab({ { -2.5f, 2.5f }, { 2.5f, 2.5f }, { 2.55f, 2.9f }, { 1.6f, 3.55f }, { -1.6f, 3.55f }, { -2.55f, 2.9f } }, -0.85f, 0.85f, 0.12f);
	b.tint = shade(stone, 0.55f);
	print(b, { 0.0f, 0.65f, 1.45f }, kOnLeft, kUp, 2.9f, 1.5f, 3);
}
void tombstone(Builder &b)
{
	prop(b, 0.15f);
	const bool broken = hit(b);
	const Loose stands(b, {}, broken ? 3.0f : 0.0f, 0.0f, broken ? 11.0f : 0.0f);
	const Tint stone = { 0.52f, 0.47f, 0.40f, 0.88f, 0.0f, Plaster };
	b.tint = shade(stone, 0.72f);
	b.box(-2.6f, 2.6f, -0.85f, 0.85f, broken ? -0.5f : 0.0f, 0.9f, 0.1f);
	b.box(-2.45f, 2.45f, -0.65f, 0.65f, 0.85f, 1.5f, 0.1f);
	b.tint = stone;
	b.slab({ { -2.3f, 1.4f }, { 2.3f, 1.4f }, { 2.15f, 5.4f }, { 1.3f, 6.35f }, { 0.0f, 6.8f }, { -1.3f, 6.35f }, { -2.15f, 5.4f } }, -0.42f, 0.42f, 0.1f);
	b.tint = shade(stone, 0.35f);
	for (float s : { 1.0f, -1.0f })
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		letters(b, { 0.0f, s * 0.42f, 4.9f }, right, kUp, 1.15f, "RIP", 0.18f);
		print(b, { 0.0f, s * 0.42f, 3.0f }, right, kUp, 3.0f, 1.7f, 3);
	}
}
void picnicTable(Builder &b)
{
	prop(b, 0.14f);
	const bool broken = hit(b);
	const Tint plank = wood(0.62f, 0.51f, 0.33f), leg = wood(0.40f, 0.26f, 0.15f);
	const float g = -4.1f;
	for (int i = 0; i < 5; ++i)
	{
		const float x = -3.12f + 1.56f * static_cast<float>(i);
		const bool half = i == 2 || i == 3;
		b.tint = shade(plank, 0.90f + 0.2f * chance(12, i));
		when(b, !(broken && half), [&] { b.box(x - 0.72f, x + 0.72f, -10.5f, 10.5f, 4.35f, 4.9f, 0.08f); });
		if (half)
			when(b, broken, [&] {
				b.plate({ { x - 0.72f, -10.5f }, { x + 0.72f, -10.5f }, { x + 0.72f, -1.6f }, { x, -0.4f }, { x - 0.72f, -2.6f } }, 4.35f, 4.9f);
				b.plate({ { x - 0.72f, 3.0f }, { x, 1.8f }, { x + 0.72f, 3.6f }, { x + 0.72f, 10.5f }, { x - 0.72f, 10.5f } }, 4.35f, 4.9f);
			});
	}
	for (float s : { -1.0f, 1.0f })
	{
		const bool off = broken && s > 0.0f;
		const Loose bench(b, { s * 6.3f, 0.0f, 1.9f }, 0.0f, 0.0f, off ? -9.0f : 0.0f);
		b.tint = shade(plank, 1.05f);
		for (float x : { -0.65f, 0.65f })
			b.box(x - 0.6f, x + 0.6f, -10.5f, 10.5f, 0.0f, 0.5f, 0.08f);
	}
	b.tint = leg;
	for (float y : { -7.4f, 7.4f })
	{
		for (float s : { -1.0f, 1.0f })
			strut(b, { s * 2.6f, y, 4.4f }, { s * 7.2f, y, g }, 0.6f, 0.9f);
		b.box(-6.9f, 6.9f, y - 0.95f, y - 0.35f, 1.1f, 2.0f);
		b.box(-3.7f, 3.7f, y - 0.95f, y - 0.35f, 3.6f, 4.4f);
		strut(b, { 0.0f, y, 1.6f }, { 0.0f, y * 0.35f, 4.3f }, 0.5f, 0.6f);
	}
}
// A black flag with white brushwork, no letters of any people.
void bannerBlack(Builder &b)
{
	prop(b, 0.13f);
	const bool down = hit(b);
	const Loose stands(b, { -0.6f, -0.4f, 0.0f }, down ? 7.0f : 0.0f, 0.0f, down ? 9.0f : 0.0f);
	b.tint = { 0.42f, 0.38f, 0.36f, 0.8f, 0.0f, Wood };
	b.turned({}, { 0.0f, 0.0f, 20.1f }, { { 0.0f, 0.42f }, { 0.985f, 0.34f }, { 1.0f, 0.15f } }, 6);
	b.tint = { 0.55f, 0.42f, 0.30f, 0.9f };
	for (float z : { 9.6f, 14.4f, 18.9f })
		b.turned({ 0.0f, 0.0f, z }, { 0.0f, 0.0f, z + 0.45f }, { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 6, false);
	const Tint black = { 0.05f, 0.05f, 0.055f, 0.95f, 0.0f, Cloth, 0.09f, 0.09f, 0.09f, 0.5f };
	// Its cloth: how far out, how high; torn below if it was hit.
	auto at = [&](float u, float v, float off) {
		const float ragged = down && v < 0.01f ? 2.6f * chance(31, static_cast<int>(u * 4.0f + 0.5f)) : 0.0f;
		return V3{ 0.3f + 5.2f * u, 0.28f * std::sin(u * 5.0f + v * 2.0f) * (0.4f + u) + off, 8.7f - 2.2f * u + (10.6f + 0.4f * u) * v + ragged };
	};
	b.tint = black;
	for (int i = 0; i < 4; ++i)
		for (int k = 0; k < 2; ++k)
		{
			const float u0 = 0.25f * static_cast<float>(i), v0 = 0.5f * static_cast<float>(k);
			film(b, { at(u0, v0, 0.0f), at(u0 + 0.25f, v0, 0.0f), at(u0 + 0.25f, v0 + 0.5f, 0.0f), at(u0, v0 + 0.5f, 0.0f) });
		}
	b.tint = { 0.80f, 0.79f, 0.76f, 0.9f };
	// Broad sweeps of a brush, thin at both ends.
	struct Sweep { float u, v, r, from, to, w; };
	for (const Sweep &s : { Sweep{ 0.55f, 0.84f, 0.30f, 150.0f, 395.0f, 0.075f }, Sweep{ 0.42f, 0.60f, 0.34f, -100.0f, 120.0f, 0.08f }, Sweep{ 0.60f, 0.36f, 0.33f, 95.0f, 330.0f, 0.085f }, Sweep{ 0.36f, 0.15f, 0.30f, -70.0f, 130.0f, 0.075f }, Sweep{ 0.84f, 0.60f, 0.09f, 0.0f, 330.0f, 0.06f }, Sweep{ 0.16f, 0.42f, 0.07f, 0.0f, 330.0f, 0.06f }, Sweep{ 0.18f, 0.78f, 0.16f, 60.0f, 250.0f, 0.06f }, Sweep{ 0.82f, 0.17f, 0.15f, -120.0f, 80.0f, 0.06f }, Sweep{ 0.80f, 0.86f, 0.12f, -90.0f, 90.0f, 0.05f } })
		for (float side : { 1.0f, -1.0f })
		{
			++b.shape;
			const int n = 7;
			auto p = [&](int i, float e) {
				const float t = static_cast<float>(i) / static_cast<float>(n), a = (s.from + (s.to - s.from) * t) * 0.0174533f, r = s.r + e * s.w * (0.25f + std::sin(t * 3.1416f));
				const float u = std::clamp(s.u + r * std::cos(a), 0.03f, 0.97f), v = std::clamp(s.v + r * 0.5f * std::sin(a), 0.04f, 0.97f);
				return at(u, v, side * 0.12f);
			};
			for (int i = 0; i < n; ++i)
			{
				for (Ring q : { Ring{ p(i, -1.0f), p(i, 1.0f), p(i + 1, 1.0f) }, Ring{ p(i, -1.0f), p(i + 1, 1.0f), p(i + 1, -1.0f) } })
				{
					if (cross(q[1] - q[0], q[2] - q[0]).y * side < 0.0f)
						std::swap(q[1], q[2]);
					b.face(q);
				}
			}
		}
}
}

namespace
{
// ---- what the town puts up for its people --------------------------------------------------------

// A window or a glass wall: the pane, bars across and up it. at: its middle.
void glazed(Builder &b, V3 at, V3 right, float w, float h, int across, int up, float bar_, Tint pane, Tint bars, float deep = 0.12f)
{
	const V3 r = unit(right);
	b.tint = pane;
	b.plaque(at, r, kUp, w, h, 0.05f);
	b.tint = bars;
	for (int i = 0; i <= across; ++i)
		b.plaque(at + r * (w * (static_cast<float>(i) / static_cast<float>(across) - 0.5f)), r, kUp, bar_, h + bar_, deep);
	for (int i = 0; i <= up; ++i)
		b.plaque(at + kUp * (h * (static_cast<float>(i) / static_cast<float>(up) - 0.5f)), r, kUp, w + bar_, bar_, deep + 0.02f);
}
// The receiver of a telephone, as the sign for one.
void handset(Builder &b, V3 at, V3 right, float s)
{
	const V3 x = unit(right * 0.75f + kUp * 0.66f), y = unit(right * -0.66f + kUp * 0.75f);
	b.plaque(at, x, y, { { -0.95f * s, -0.5f * s }, { -0.45f * s, -0.5f * s }, { -0.4f * s, 0.0f }, { 0.4f * s, 0.0f }, { 0.45f * s, -0.5f * s }, { 0.95f * s, -0.5f * s }, { 0.95f * s, 0.25f * s }, { 0.6f * s, 0.45f * s }, { -0.6f * s, 0.45f * s }, { -0.95f * s, 0.25f * s } }, 0.05f);
}
void telephone(Builder &b, V3 at, V3 out, float s)
{
	const V3 right = unit(cross(kUp, out));
	b.tint = kInk;
	b.plaque(at, right, kUp, 2.2f * s, 4.0f * s, 0.9f * s, 0.12f * s);
	b.tint = kGalvanised;
	b.plaque(at + out * (0.9f * s) + kUp * (0.2f * s) + right * (0.3f * s), right, kUp, 1.1f * s, 1.3f * s, 0.06f);
	b.tint = kSignWhite;
	b.plaque(at + out * (0.9f * s) + kUp * (1.4f * s), right, kUp, 1.6f * s, 0.6f * s, 0.06f);
	b.tint = kGunmetal;
	const V3 o = at + out * (1.15f * s) - right * (0.72f * s);
	b.rod(o - kUp * (1.1f * s), o + kUp * (1.2f * s), 0.24f * s, 6);
	tube(b, { o - kUp * (1.1f * s), o - kUp * (2.6f * s) + right * (0.4f * s), at + right * (0.4f * s) - kUp * (1.9f * s) + out * (0.4f * s) }, 0.08f * s, 4);
}
void busStopAsian(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint blue = { 0.10f, 0.20f, 0.25f, 0.55f, 0.0f, Plaster }, pale = { 0.60f, 0.63f, 0.62f, 0.5f, 0.0f, Plaster };
	b.gives(3.0f, 3.0f, 4.0f);
	b.tint = shade(blue, 1.15f);
	b.box(-5.9f, 5.9f, 3.2f, 4.7f, 0.0f, 1.6f, 0.12f);
	for (float s : { -1.0f, 1.0f })
		b.box(s * 5.2f - 0.7f, s * 5.2f + 0.7f, -4.5f, 3.3f, 0.0f, 1.6f, 0.12f);
	b.tint = kDirtyConcrete;
	b.box(-4.5f, 4.5f, -4.3f, 3.2f, 0.0f, 0.3f);
	b.tint = blue;
	for (float x : { -5.3f, 5.3f })
		for (float y : { -4.0f, 4.0f })
			b.box(x - 0.3f, x + 0.3f, y - 0.3f, y + 0.3f, 1.5f, 13.1f);
	auto bars = [&](V3 from, V3 to, int n) { // a wall of glass in pale bars: a few are bent out if it was hit
		b.tint = pale;
		const V3 d = to - from;
		for (int i = 0; i < n; ++i)
		{
			const V3 p = from + d * ((static_cast<float>(i) + 0.5f) / static_cast<float>(n));
			when(b, !(broken && (i & 1)), [&] { bar(b, p + kUp * 1.5f, p + kUp * 12.9f, 0.18f); });
			when(b, broken && (i & 1), [&] { bar(b, p + kUp * 1.5f, p + kUp * 6.0f + unit(cross(d, kUp)) * 1.3f, 0.18f); });
		}
		for (float z : { 5.4f, 9.2f })
			bar(b, from + kUp * z, to + kUp * z, 0.18f);
	};
	bars({ -5.3f, 4.0f, 0.0f }, { 5.3f, 4.0f, 0.0f }, 4);
	bars({ -5.3f, -4.0f, 0.0f }, { -5.3f, 4.0f, 0.0f }, 3);
	bars({ 5.3f, 4.0f, 0.0f }, { 5.3f, -4.0f, 0.0f }, 3);
	const Tint seat = { 0.17f, 0.34f, 0.35f, 0.5f, 0.0f, Plaster };
	b.tint = seat;
	repeat(b, { 0.0f, 0.95f, 0.0f }, 3);
	b.box(-4.8f, 4.8f, 0.7f, 1.4f, 3.6f, 4.0f);
	repeat(b, { 0.0f, 0.18f, 1.0f }, 2);
	b.box(-4.8f, 4.8f, 3.3f, 3.6f, 4.8f, 5.5f);
	b.use(blue);
	for (float x : { -3.6f, 3.6f })
		b.box(x - 0.2f, x + 0.2f, 0.8f, 3.4f, 0.2f, 3.7f);
	const Loose roof(b, { 0.0f, 0.1f, 13.0f }, broken ? 3.0f : 0.0f, 0.0f, broken ? -4.0f : 0.0f);
	b.tint = blue;
	b.box(-7.1f, 7.1f, -5.5f, 5.5f, 0.0f, 1.1f, 0.15f);
	b.tint = shade(blue, 1.25f);
	b.frame(-6.9f, 6.9f, -5.3f, 5.3f, 1.05f, 0.9f, 0.32f);
	b.tint = shade(blue, 0.9f);
	b.box(-4.9f, 4.9f, -3.3f, 3.3f, 1.05f, 1.25f, 0.1f);
}
// Posters nobody has seen elsewhere: hills and a sun, or a cup.
void poster(Builder &b, V3 at, V3 right, float w, float h, int kind)
{
	const Canvas c = { b, at, right };
	b.tint = kGalvanised;
	b.plaque(at, right, kUp, w + 0.5f, h + 0.5f, 0.1f);
	const Tint sky = kind == 0 ? plain(0.17f, 0.44f, 0.62f) : kind == 1 ? plain(0.72f, 0.62f, 0.42f) : plain(0.62f, 0.20f, 0.16f);
	c.shape(sky, oblong(w, h), 0.1f);
	if (kind == 0)
	{
		c.shape(kSignWhite, { { -w * 0.5f, h * 0.05f }, { -w * 0.2f, h * 0.40f }, { 0.0f, h * 0.12f }, { w * 0.22f, h * 0.36f }, { w * 0.5f, -h * 0.02f }, { w * 0.5f, -h * 0.18f }, { -w * 0.5f, -h * 0.18f } }, 0.15f);
		c.shape(plain(0.06f, 0.26f, 0.44f), { { -w * 0.5f, -h * 0.5f }, { w * 0.5f, -h * 0.5f }, { w * 0.5f, -h * 0.14f }, { 0.0f, -h * 0.24f }, { -w * 0.5f, -h * 0.10f } }, 0.2f);
		c.text(kSignWhite, 0.0f, -h * 0.34f, h * 0.17f, "ALPORA", 0.25f);
	}
	else
	{
		c.shape(kind == 1 ? plain(0.20f, 0.34f, 0.22f) : plain(0.80f, 0.70f, 0.42f), disc(w * 0.36f, 9), 0.15f, 0.0f, h * 0.14f);
		c.shape(kind == 1 ? kSignWhite : kInk, { { -w * 0.16f, -h * 0.02f }, { w * 0.16f, -h * 0.02f }, { w * 0.22f, h * 0.26f }, { -w * 0.22f, h * 0.26f } }, 0.2f);
		c.text(kInk, 0.0f, -h * 0.30f, w * 0.24f, kind == 1 ? "TEA" : "JAZZ", 0.15f);
	}
}
void busStopTown(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint grey = { 0.38f, 0.38f, 0.385f, 0.55f, 0.1f, Plaster }, roof = { 0.36f, 0.145f, 0.145f, 0.6f, 0.0f, Plaster };
	const float x0 = -10.8f, x1 = 7.6f, y0 = -3.9f, y1 = 3.4f;
	b.gives(4.0f, 2.0f, 5.0f);
	const Loose stands(b, {}, 0.0f, 0.0f, broken ? 5.0f : 0.0f);
	b.tint = shade(grey, 0.75f);
	b.box(x0, x1, y0, y0 + 0.5f, 0.0f, 3.0f);
	b.tint = grey;
	b.box(x0, x1, y0 + 0.05f, y0 + 0.45f, 3.0f, 13.6f);
	for (float x : { x0, x1 - 0.5f })
	{
		b.tint = shade(grey, 0.75f);
		b.box(x, x + 0.5f, y0 + 0.5f, y1, 0.0f, 3.0f);
		b.tint = grey;
		b.box(x + 0.05f, x + 0.45f, y0 + 0.5f, y1 - 0.1f, 3.0f, 13.6f);
		b.tint = kGalvanised;
		b.box(x - 0.05f, x + 0.55f, y1 - 0.5f, y1 + 0.1f, 0.0f, 13.8f, 0.08f);
	}
	const float m = (x0 + x1) * 0.5f, ym = (y0 + y1) * 0.5f;
	poster(b, { m, y0 + 0.45f, 9.4f }, kOnLeft, 11.8f, 6.0f, 0);
	poster(b, { m, y0 + 0.05f, 9.0f }, kFore, 11.8f, 6.4f, 0);
	poster(b, { x0 + 0.05f, ym, 8.2f }, kOnBack, 4.8f, 8.6f, 1);
	poster(b, { x0 + 0.45f, ym, 8.4f }, kOnFront, 4.6f, 7.8f, 2);
	poster(b, { x1 - 0.45f, ym, 8.4f }, kOnBack, 4.6f, 7.8f, 1);
	const Canvas end = { b, { x1 - 0.05f, ym, 9.0f }, kOnFront }; // the timetable, a map
	end.shape(kSignWhite, oblong(2.2f, 3.4f), 0.0f, -1.2f, 0.9f);
	end.shape(plain(0.62f, 0.10f, 0.10f), oblong(2.2f, 0.7f), 0.05f, -1.2f, 2.2f);
	end.shape(plain(0.76f, 0.62f, 0.10f), oblong(1.9f, 1.9f), 0.0f, 1.4f, 1.6f);
	end.shape(kInk, oblong(1.9f, 0.4f), 0.0f, 1.4f, -0.2f);
	b.tint = kInk;
	print(b, end.to(-1.2f, 0.5f, 0.05f), kOnFront, kUp, 1.8f, 2.0f, 5);
	{
		const Loose bench(b, { m, y0 + 2.2f, broken ? 1.2f : 4.2f }, 0.0f, 0.0f, broken ? 14.0f : 0.0f);
		b.tint = wood(0.40f, 0.29f, 0.19f);
		b.box(-7.0f, 7.0f, -0.95f, 0.95f, -0.25f, 0.25f, 0.08f);
	}
	b.tint = kIron;
	for (float x : { m - 5.0f, m + 5.0f })
		b.box(x - 0.2f, x + 0.2f, y0 + 0.4f, y0 + 2.6f, 3.4f, 3.95f);
	auto arch = [&](float x, float in) { // the roof: a half round of sheet
		Ring r;
		for (int i = 0; i <= 8; ++i)
		{
			const float a = 3.1415927f * static_cast<float>(i) / 8.0f;
			r.push_back({ x, ym + (4.9f - in) * std::cos(a), 13.4f + (4.7f - in) * std::sin(a) });
		}
		return r;
	};
	b.tint = roof;
	b.block({ arch(x0 - 2.0f, 0.0f), arch(x1 + 2.0f, 0.0f) });
	b.tint = shade(roof, 0.55f);
	b.block({ arch(x0 - 2.12f, 0.75f), arch(x1 + 2.12f, 0.75f) });
	b.tint = shade(roof, 1.25f);
	for (float x : { x0 - 1.9f, m, x1 + 1.9f })
	{
		Ring hoop;
		for (V3 p : arch(x, -0.05f))
			hoop.push_back(p);
		for (size_t i = 0; i + 1 < hoop.size(); ++i)
			bar(b, hoop[i], hoop[i + 1], 0.17f);
	}
	glowing(b, kColdLight, [&] { // tubes round the posters and under the roof
		auto tubes = [&](V3 at, V3 right, float w, float h) {
			for (float s : { -1.0f, 1.0f })
			{
				b.plaque(at + kUp * (s * h * 0.5f), right, kUp, w, 0.28f, 0.16f);
				b.plaque(at + right * (s * w * 0.5f), right, kUp, 0.28f, h, 0.16f);
			}
		};
		tubes({ m, y0 + 0.45f, 9.4f }, kOnLeft, 12.1f, 6.3f);
		tubes({ m, y0 + 0.05f, 9.0f }, kFore, 12.1f, 6.7f);
		tubes({ x0 + 0.05f, ym, 8.2f }, kOnBack, 5.1f, 8.9f);
		b.box(m - 6.0f, m + 6.0f, y1 - 0.2f, y1 + 0.25f, 13.1f, 13.5f);
	});
}
// A machine that sells drinks and sweets.
void vending(Builder &b, bool dark)
{
	prop(b, 0.14f);
	const bool broken = hit(b);
	const Tint steel = dark ? Tint{ 0.075f, 0.10f, 0.135f, 0.45f, 0.0f, Plaster } : Tint{ 0.44f, 0.44f, 0.56f, 0.45f, 0.0f, Plaster };
	const float w = dark ? 3.5f : 3.9f, d = dark ? 2.4f : 2.6f, h = dark ? 13.9f : 14.6f, front = dark ? 1.0f : -1.0f;
	const V3 right = dark ? kOnLeft : kFore, out = kLeft * front;
	const Loose stands(b, {}, broken ? 7.0f : 0.0f, 0.0f, broken ? 4.0f : 0.0f);
	b.tint = kInk;
	b.box(-w + 0.3f, w - 0.3f, -d + 0.3f, d - 0.3f, 0.0f, 0.6f);
	b.tint = steel;
	b.box(-w, w, -d + (dark ? 0.0f : 0.25f), d - (dark ? 0.25f : 0.0f), 0.5f, h, 0.18f);
	if (!dark) // bright edges, stripes round its foot
	{
		b.tint = shade(kSignWhite, 1.05f);
		for (float z : { 1.1f, 1.8f, 2.5f })
			b.box(-w - 0.05f, w + 0.05f, -d + 0.2f, d + 0.05f, z, z + 0.25f);
		for (float x : { -w, w })
			bar(b, { x, d, 0.6f }, { x, d, h }, 0.14f);
		b.box(-w - 0.06f, w + 0.06f, -d + 0.2f, d + 0.06f, h - 0.3f, h + 0.02f);
	}
	const V3 o = out * (d - 0.25f);
	b.tint = shade(steel, 1.25f);
	b.plaque(o + kUp * (h * 0.5f + 0.25f), right, kUp, w * 2.0f - 0.2f, h - 0.7f, 0.25f, 0.06f);
	const Canvas c = { b, o + out * 0.25f + kUp * (h * 0.5f), right };
	c.shape(kInk, oblong(w * 1.36f, h * 0.60f), 0.0f, -w * 0.22f, h * 0.10f);
	static const Tint ware[5] = { { 0.72f, 0.10f, 0.08f, 0.5f }, { 0.76f, 0.60f, 0.10f, 0.5f }, { 0.70f, 0.70f, 0.66f, 0.5f }, { 0.12f, 0.42f, 0.24f, 0.5f }, { 0.12f, 0.28f, 0.62f, 0.5f } };
	for (int row = 0; row < 5; ++row)
		for (int i = 0; i < 5; ++i)
			c.shape(ware[static_cast<size_t>(5.0f * chance(row + 2, i))], oblong(w * 0.17f, h * 0.072f), 0.05f, w * (-0.78f + 0.28f * static_cast<float>(i)), h * (0.345f - 0.118f * static_cast<float>(row)));
	c.shape(kInk, oblong(w * 1.3f, h * 0.11f), 0.05f, -w * 0.22f, -h * 0.34f);
	c.shape(kGunmetal, oblong(w * 1.1f, h * 0.075f), 0.1f, -w * 0.22f, -h * 0.34f);
	c.shape(dark ? plain(0.10f, 0.14f, 0.62f) : plain(0.62f, 0.12f, 0.12f), oblong(w * 0.38f, h * 0.20f), 0.0f, w * 0.72f, h * 0.29f); // its price, its slot
	c.shape(kSignWhite, oblong(w * 0.24f, h * 0.05f), 0.05f, w * 0.72f, h * 0.12f);
	c.shape(kInk, oblong(w * 0.24f, h * 0.10f), 0.05f, w * 0.72f, 0.0f);
	if (dark)
		c.shape(plain(0.08f, 0.12f, 0.62f), oblong(w * 1.36f, h * 0.10f), 0.05f, -w * 0.22f, -h * 0.25f);
	glowing(b, dark ? V3{ 0.80f, 0.88f, 1.0f } : V3{ 0.90f, 0.95f, 1.0f }, [&] { // a tube over every shelf and up the sides
		for (int row = 0; row < 5; ++row)
			b.plaque(o + out * 0.25f + kUp * (h * (0.90f - 0.118f * static_cast<float>(row))) - right * (w * 0.22f), right, kUp, w * 1.3f, h * 0.030f, 0.08f);
		for (float s : { -1.0f, 1.0f })
			b.plaque(o + out * 0.25f + kUp * (h * 0.60f) - right * (w * (0.22f + s * 0.655f)), right, kUp, w * 0.06f, h * 0.58f, 0.08f);
	});
}
void phoneAsian(Builder &b)
{
	prop(b, 0.14f);
	const Tint white = { 0.68f, 0.66f, 0.62f, 0.6f, 0.0f, Plaster }, red = { 0.42f, 0.09f, 0.055f, 0.6f, 0.0f, Plaster }, tiles = { 0.17f, 0.105f, 0.10f, 0.8f, 0.0f, Tiles };
	b.gives(2.0f, 2.0f, 4.0f);
	b.tint = { 0.34f, 0.35f, 0.36f, 0.85f, 0.0f, Concrete };
	b.box(-3.2f, 3.2f, -3.2f, 3.2f, 0.0f, 0.9f, 0.12f);
	b.tint = white;
	for (float x : { -2.6f, 2.6f })
		for (float y : { -2.6f, 2.6f })
			b.box(x - 0.3f, x + 0.3f, y - 0.3f, y + 0.3f, 0.8f, 16.4f);
	for (Facing f : { Front, Left, Back })
	{
		const WallSide s = sideOf(f, -2.6f, 2.6f, -2.6f, 2.6f);
		b.tint = red;
		b.plaque(s.at(2.6f, 4.4f, -0.15f), s.right, kUp, 4.7f, 6.0f, 0.2f);
		b.plaque(s.at(2.6f, 4.4f, -0.15f), s.right * -1.0f, kUp, 4.7f, 6.0f, 0.1f);
		b.tint = white;
		for (float z : { 7.6f, 15.9f })
		{
			b.plaque(s.at(2.6f, z, -0.2f), s.right, kUp, 4.8f, 0.5f, 0.35f);
			b.plaque(s.at(2.6f, z, -0.05f), s.right * -1.0f, kUp, 4.8f, 0.5f, 0.3f);
		}
	}
	b.box(-2.4f, 2.4f, -2.8f, -2.4f, 15.6f, 16.2f);
	telephone(b, { -2.3f, 0.0f, 11.0f }, kFore, 1.0f);
	b.tint = tiles;
	auto ring = [&](float r, float z) { return rectAt(-r, r, -r, r, z); };
	b.loft({ ring(3.0f, 16.2f), ring(3.85f, 16.1f), ring(3.9f, 16.45f), ring(2.5f, 17.5f), ring(1.3f, 18.7f), ring(0.35f, 20.0f) }, true, true);
	b.tint = shade(tiles, 1.5f);
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
		{
			bar(b, { x * 4.0f, y * 4.0f, 16.6f }, { x * 2.5f, y * 2.5f, 17.55f }, 0.24f);
			bar(b, { x * 2.5f, y * 2.5f, 17.55f }, { x * 0.3f, y * 0.3f, 20.0f }, 0.24f);
		}
	b.turned({ 0.0f, 0.0f, 19.8f }, { 0.0f, 0.0f, 20.3f }, { { 0.0f, 0.5f }, { 1.0f, 0.2f } }, 6);
	glowing(b, kLamplight, [&] { b.box(-1.0f, 1.0f, -1.0f, 1.0f, 15.9f, 16.15f); });
}
void phoneTown(Builder &b)
{
	prop(b, 0.14f);
	const Tint red = { 0.48f, 0.10f, 0.11f, 0.5f, 0.0f, Plaster }, pane = { 0.27f, 0.32f, 0.34f, 0.3f }, blue = { 0.05f, 0.17f, 0.58f, 0.5f };
	const float r = 3.75f;
	b.gives(2.0f, 2.0f, 4.0f);
	b.tint = shade(red, 0.7f);
	b.box(-r - 0.1f, r + 0.1f, -r - 0.1f, r + 0.1f, 0.0f, 0.7f, 0.1f);
	b.tint = pane;
	b.box(-r + 0.3f, r - 0.3f, -r + 0.3f, r - 0.3f, 0.6f, 13.0f);
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, -r, r, -r, r);
		b.tint = red;
		repeat(b, kUp * 3.0f, 5);
		b.plaque(s.at(r, 0.95f, -0.3f), s.right, kUp, 2.0f * r, 0.42f, 0.3f);
		b.use(red);
		b.plaque(s.at(0.25f, 6.8f, -0.3f), s.right, kUp, 0.5f, 12.4f, 0.34f);
		b.plaque(s.at(2.0f * r - 0.25f, 6.8f, -0.3f), s.right, kUp, 0.5f, 12.4f, 0.34f);
		if (f == Right) // the door folds in the middle
		{
			b.plaque(s.at(r, 6.8f, -0.3f), s.right, kUp, 0.55f, 12.4f, 0.32f);
			b.tint = kGalvanised;
			b.plaque(s.at(r + 0.7f, 6.4f, -0.25f), s.right, kUp, 0.3f, 1.6f, 0.4f);
		}
		b.tint = kSignWhite;
		b.plaque(s.at(r, 14.55f), s.right, kUp, 2.0f * r, 2.9f, 0.18f);
		b.tint = blue;
		b.plaque(s.at(r, 14.55f, 0.18f), s.right, kUp, 2.0f * r - 0.35f, 2.5f, 0.05f);
		b.tint = kSignWhite;
		handset(b, s.at(1.25f, 14.55f, 0.24f), s.right, 0.85f);
		letters(b, s.at(4.7f, 14.5f, 0.22f), s.right, kUp, 1.35f, "PHONE", 0.19f);
		glowing(b, { 0.70f, 0.82f, 1.0f }, [&] { letters(b, s.at(4.7f, 14.5f, 0.27f), s.right, kUp, 1.38f, "PHONE", 0.22f); handset(b, s.at(1.25f, 14.55f, 0.29f), s.right, 0.88f); sheet(b, s.at(r, 7.0f, -0.24f), s.right, kUp, 2.0f * r - 1.0f, 11.8f); });
	}
	b.tint = shade(red, 0.9f);
	b.box(-r + 0.05f, r - 0.05f, -r + 0.05f, r - 0.05f, 12.8f, 16.0f);
	b.tint = { 0.66f, 0.30f, 0.29f, 0.45f, 0.0f, Plaster };
	b.loft({ rectAt(-4.1f, 4.1f, -4.1f, 4.1f, 15.9f), rectAt(-4.1f, 4.1f, -4.1f, 4.1f, 16.3f), rectAt(-2.6f, 2.6f, -2.6f, 2.6f, 17.0f), rectAt(-0.5f, 0.5f, -0.5f, 0.5f, 17.3f) }, true, true);
}
// A kiosk of cast iron with a domed roof and small panes.
void phoneOld(Builder &b, Tint paint, Tint foot, Tint ink)
{
	prop(b, 0.12f);
	const float x0 = -2.25f, x1 = 2.05f, y0 = -0.95f, y1 = 3.25f, mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f, w = x1 - x0;
	b.gives(1.2f, 2.0f, 2.0f);
	b.tint = shade(paint, 0.6f);
	b.box(x0 - 0.15f, x1 + 0.15f, y0 - 0.15f, y1 + 0.15f, 0.0f, 0.35f, 0.06f);
	b.tint = paint;
	b.box(x0, x1, y0, y1, 0.3f, 7.0f);
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, x0, x1, y0, y1);
		b.tint = shade(paint, 0.55f); // the opening, its panes in three rows of four
		b.plaque(s.at(w * 0.5f, 4.25f), s.right, kUp, w * 0.72f, 4.3f, 0.02f);
		glazed(b, s.at(w * 0.5f, 4.35f, 0.02f), s.right, w * 0.62f, 3.9f, 3, 4, 0.14f, kPane, shade(paint, 1.05f), 0.08f);
		b.tint = foot;
		b.plaque(s.at(w * 0.5f, 1.15f), s.right, kUp, w * 0.74f, 1.1f, 0.05f);
		b.tint = shade(paint, 1.1f);
		for (float a : { 0.12f, w - 0.12f })
			b.plaque(s.at(a, 3.6f), s.right, kUp, 0.34f, 6.4f, 0.1f);
		b.tint = kGold;
		b.plaque(s.at(w * 0.115f, 3.6f), s.right, kUp, 0.14f, 0.5f, 0.2f);
		b.tint = kInk;
		b.plaque(s.at(w * 0.5f, 7.45f), s.right, kUp, w * 0.94f, 0.85f, 0.1f);
		b.tint = ink;
		letters(b, s.at(w * 0.5f, 7.45f, 0.1f), s.right, kUp, 0.55f, "TELEPHONE", 0.2f);
		glowing(b, { 1.0f, 0.88f, 0.60f }, [&] { sheet(b, s.at(w * 0.5f, 4.35f, 0.09f), s.right, kUp, w * 0.62f, 3.9f); letters(b, s.at(w * 0.5f, 7.45f, 0.13f), s.right, kUp, 0.56f, "TELEPHONE", 0.22f); });
	}
	b.tint = paint;
	b.box(x0 - 0.05f, x1 + 0.05f, y0 - 0.05f, y1 + 0.05f, 6.9f, 7.98f);
	b.box(x0 - 0.22f, x1 + 0.22f, y0 - 0.22f, y1 + 0.22f, 7.95f, 8.25f, 0.06f);
	auto ring = [&](float r, float z) { return rectAt(mx - r, mx + r, my - r, my + r, z); };
	b.loft({ ring(2.2f, 8.2f), ring(2.1f, 8.75f), ring(1.75f, 9.2f), ring(1.0f, 9.5f), ring(0.3f, 9.6f) }, false, true);
}
// Pillar boxes. at: how many sides, how far from the middle.
void pillarBox(Builder &b, V3 mid, float r, int sides, float h, float cap, Tint red, V3 face, bool old)
{
	prop(b, 0.12f);
	const bool broken = hit(b);
	const Loose stands(b, mid, broken ? 9.0f : 0.0f, 0.0f, broken ? -6.0f : 0.0f);
	const Line plan = around(0.0f, 0.0f, r, sides);
	auto ring = [&](float by, float z) { return flat(grown(plan, by), z); };
	b.tint = shade(red, 0.5f);
	b.plate(grown(plan, 0.12f), 0.0f, 0.5f, 0.08f);
	b.tint = red;
	b.loft({ ring(0.0f, 0.4f), ring(0.0f, h * 0.52f), ring(0.12f, h * 0.53f), ring(0.12f, h * 0.57f), ring(0.0f, h * 0.58f), ring(0.0f, h - 1.3f) }, false, false);
	b.tint = shade(red, 1.08f);
	b.loft({ ring(0.0f, h - 1.35f), ring(cap, h - 1.1f), ring(cap, h - 0.45f), ring(cap * 0.3f, h - 0.12f), ring(-r * 0.6f, h) }, false, true);
	const V3 out = unit(face), right = unit(cross(kUp, out)), o = out * r;
	b.tint = kInk;
	b.plaque(o + kUp * (h * 0.76f), right, kUp, r * 0.95f, 0.42f, 0.06f);
	b.tint = shade(red, 0.8f);
	b.plaque(o + kUp * (h * 0.76f + 0.42f), right, kUp, r * 1.05f, 0.22f, 0.3f, 0.05f);
	b.tint = old ? shade(red, 1.7f) : kSignWhite;
	b.plaque(o + kUp * (h * 0.40f), right, kUp, r * 0.72f, h * 0.15f, 0.06f);
	b.tint = old ? shade(red, 0.4f) : kInk;
	print(b, o + kUp * (h * 0.40f) + out * 0.06f, right, kUp, r * 0.6f, h * 0.12f, 3);
	b.tint = old ? shade(red, 2.0f) : kSignWhite;
	letters(b, o + kUp * (h * 0.66f), right, kUp, r * 0.36f, "POST", 0.2f);
}
void dumpster(Builder &b, Tint green, Tint one, Tint two)
{
	prop(b, 0.14f);
	const bool broken = hit(b);
	const Loose stands(b, {}, 0.0f, 0.0f, 0.0f);
	const float hx = 8.6f, yb = 5.3f, yf = -5.6f;
	b.tint = kInk;
	for (float x : { -7.0f, 7.0f })
		for (float y : { -4.6f, 4.3f })
			b.turned({ x - 0.4f, y, 0.6f }, { x + 0.4f, y, 0.6f }, { { 0.0f, 0.6f }, { 1.0f, 0.6f } }, 6);
	b.tint = green;
	b.block({ { { -hx, yf, 0.7f }, { -hx, yb, 0.7f }, { -hx, yb, 11.6f }, { -hx, yf, 8.0f } }, { { hx, yf, 0.7f }, { hx, yb, 0.7f }, { hx, yb, 11.6f }, { hx, yf, 8.0f } } });
	b.tint = shade(green, 0.8f);
	repeat(b, { 4.1f, 0.0f, 0.0f }, 5); // its ribs
	b.box(-8.5f, -7.9f, yf - 0.35f, yf + 0.05f, 0.9f, 7.6f);
	b.use(green);
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = shade(green, 0.65f); // where the lorry takes hold
		b.box(s * hx - 0.35f, s * hx + 0.35f, -4.4f, 3.2f, 5.0f, 6.3f, 0.08f);
	}
	b.tint = shade(green, 1.2f);
	b.box(-hx - 0.2f, hx + 0.2f, yf - 0.45f, yf + 0.05f, 7.3f, 8.0f, 0.08f);
	b.box(-hx - 0.2f, hx + 0.2f, yb - 0.05f, yb + 0.3f, 10.9f, 11.6f, 0.08f);
	const Canvas back = { b, { 0.0f, yb, 6.0f }, kOnLeft }, front = { b, { 0.0f, yf, 4.4f }, kFore };
	const float g = back.right.x; // across the back runs the other way
	back.shape(kInk, oblong(3.9f, 2.9f), 0.0f, 5.4f * g, 2.6f);
	back.shape(one, oblong(3.5f, 2.5f), 0.05f, 5.4f * g, 2.6f);
	back.text(kInk, 5.4f * g, 2.6f, 1.2f, "KEEP", 0.1f);
	back.shape(kSignWhite, oblong(4.1f, 3.6f), 0.0f, -5.8f * g, 2.6f);
	back.shape(two, oblong(3.8f, 1.4f), 0.05f, -5.8f * g, 3.6f);
	b.tint = two;
	print(b, back.to(-5.8f * g, 1.9f, 0.05f), kOnLeft, kUp, 3.4f, 1.6f, 3);
	front.text(kSignWhite, -5.4f, -2.2f, 1.1f, "0417", 0.0f, 0.2f);
	front.shape(one, oblong(2.2f, 1.6f), 0.0f, -6.2f, 1.6f);
	front.shape(two, oblong(2.2f, 1.6f), 0.0f, 6.2f, 1.6f);
	const float rise = std::atan2(3.6f, yb - yf) * 57.29578f;
	for (float s : { -1.0f, 1.0f }) // two lids of ribbed plastic
	{
		const bool open = broken && s > 0.0f;
		const Loose lid(b, { s * 4.45f, yb + 0.1f, 11.65f }, 0.0f, open ? 6.0f : 0.0f, rise - (open ? 17.0f : 0.0f));
		b.tint = { 0.075f, 0.10f, 0.11f, 0.7f, 0.0f, Plaster };
		b.box(-4.45f, 4.45f, -12.0f, 0.2f, 0.0f, 0.4f, 0.08f);
		b.tint = { 0.14f, 0.185f, 0.19f, 0.6f, 0.0f, Plaster };
		repeat(b, { 1.42f, 0.0f, 0.0f }, 6);
		b.box(-3.9f, -3.2f, -11.3f, -0.4f, 0.38f, 0.72f);
		b.use(kInk);
	}
}
void spokedWheel(Builder &b, V3 m, V3 axis, float r, float rim, Tint tyre, Tint spoke, int n, float bar_)
{
	const V3 a = unit(axis), x = unit(cross(a, kUp)), y = kUp;
	b.tint = tyre;
	b.turned(m - a * rim, m + a * rim, { { 0.0f, r }, { 1.0f, r }, { 1.0f, r - rim * 2.0f }, { 0.0f, r - rim * 2.0f }, { 0.0f, r } }, 12, false);
	b.tint = spoke;
	b.turned(m - a * (rim * 1.4f), m + a * (rim * 1.4f), { { 0.0f, r * 0.14f }, { 1.0f, r * 0.14f } }, 6);
	for (int i = 0; i < n; ++i)
	{
		const float t = 6.2831853f * static_cast<float>(i) / static_cast<float>(n);
		const V3 d = x * std::cos(t) + y * std::sin(t);
		bar(b, m + d * (r * 0.1f), m + d * (r - rim * 1.6f), bar_);
	}
}
void bicycleRack(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint tube_ = { 0.46f, 0.46f, 0.43f, 0.5f, 0.3f }, red = { 0.52f, 0.05f, 0.07f, 0.45f };
	const float x0 = -7.4f, x1 = -4.0f, xm = -5.7f, top = 4.6f;
	b.tint = tube_;
	b.structure = false; // (bent or straight, as many faces)
	for (V3 p : { V3{ x0, 0.0f, 0.2f }, V3{ x1, 0.0f, 0.2f }, V3{ xm, 0.0f, top } })
		bar(b, p - kLeft * 6.4f, p + kLeft * 6.4f, 0.17f);
	for (int i = 0; i < 12; ++i)
	{
		const float y = -6.3f + 1.145f * static_cast<float>(i);
		const V3 bend = broken && (i == 4 || i == 5 || i == 9) ? V3{ 0.9f, 0.4f, -1.2f } : V3{};
		for (float x : { x0, x1 })
		{
			const V3 foot = { x, y, 0.2f }, head = { xm, y, top }, knee = (foot + head) * 0.5f + bend;
			bar(b, foot, knee, 0.11f);
			bar(b, knee, head, 0.11f);
		}
	}
	b.structure = true;
	const Loose bike(b, broken ? V3{ 1.2f, -2.2f, 1.1f } : V3{ 1.2f, -2.2f, 0.0f }, 0.0f, broken ? 10.0f : 0.0f, broken ? 66.0f : 7.0f);
	const V3 rear = { 4.4f, 0.0f, 2.55f }, fore = { -4.4f, 0.0f, 2.55f };
	for (V3 m : { rear, fore })
		spokedWheel(b, m, kLeft, 2.55f, 0.16f, kInk, kSteel, 8, 0.045f);
	const V3 crank = { 1.0f, 0.0f, 2.2f }, seat = { 2.2f, 0.0f, 6.2f }, head = { -2.9f, 0.0f, 6.4f }, low = { -3.2f, 0.0f, 5.3f };
	b.tint = red;
	for (const auto &[p, q] : { std::pair<V3, V3>{ crank, seat }, { seat, head }, { crank, low }, { rear, crank }, { rear, seat - kUp * 0.4f } })
		b.rod(p, q, 0.20f, 5);
	b.rod(head + (head - low) * 0.5f, fore, 0.2f, 5);
	b.tint = kGunmetal;
	b.turned(crank - kLeft * 0.25f, crank + kLeft * 0.25f, { { 0.0f, 0.75f }, { 1.0f, 0.75f } }, 8);
	bar(b, crank + V3{ 0.0f, 0.5f, 0.0f }, crank + V3{ 0.7f, 0.5f, -0.9f }, 0.1f);
	bar(b, crank - V3{ 0.0f, 0.5f, 0.0f }, crank + V3{ -0.7f, -0.5f, 0.9f }, 0.1f);
	b.tint = kSteel;
	b.rod(seat, seat + V3{ 0.2f, 0.0f, 0.9f }, 0.13f, 5);
	b.rod(head, head + V3{ -0.15f, 0.0f, 1.4f }, 0.13f, 5);
	b.rod(head + V3{ -0.15f, -1.3f, 1.4f }, head + V3{ -0.15f, 1.3f, 1.4f }, 0.14f, 5);
	b.tint = kInk;
	for (float s : { -1.0f, 1.0f })
		b.rod(head + V3{ -0.15f, s * 1.3f, 1.4f }, head + V3{ 0.8f, s * 1.5f, 1.35f }, 0.2f, 5);
	b.plate({ { seat.x + 1.5f, -0.6f }, { seat.x + 1.5f, 0.6f }, { seat.x + 0.2f, 0.3f }, { seat.x - 1.1f, 0.12f }, { seat.x - 1.1f, -0.12f }, { seat.x + 0.2f, -0.3f } }, seat.z + 0.8f, seat.z + 1.2f, 0.1f);
}
void parkBench(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint cast = { 0.085f, 0.09f, 0.09f, 0.6f, 0.0f, Plaster }, arm = wood(0.55f, 0.36f, 0.27f), slat = wood(0.36f, 0.24f, 0.15f);
	for (float s : { -1.0f, 1.0f })
	{
		const bool off = broken && s > 0.0f;
		const Loose side(b, { s * 5.6f + (off ? 1.4f : 0.0f), 0.0f, off ? 0.3f : 0.0f }, 0.0f, 0.0f, 0.0f);
		b.aim({ s * 5.6f + (off ? 1.4f : 0.0f), 0.0f, off ? 0.3f : 0.0f }, off ? -78.0f : 0.0f, off ? 12.0f : 0.0f);
		b.tint = cast;
		static const Line shape = { { -1.9f, 0.0f }, { -1.0f, 0.0f }, { -0.5f, 1.4f }, { 0.6f, 1.4f }, { 1.3f, 0.0f }, { 2.2f, 0.0f }, { 1.75f, 2.4f }, { 1.6f, 4.3f }, { -1.75f, 4.3f }, { -1.6f, 2.4f } };
		auto ring = [&](float x) { Ring r; for (P2 p : shape) r.push_back({ x, p.x, p.y }); return r; };
		b.block({ ring(-0.28f), ring(0.28f) });
		b.tint = arm;
		b.box(-0.6f, 0.6f, -2.1f, 1.7f, 4.25f, 4.75f, 0.12f);
	}
	const Loose seat(b, broken ? V3{ 0.4f, 0.0f, -0.6f } : V3{}, broken ? -9.0f : 0.0f, broken ? -5.0f : 0.0f, broken ? 5.0f : 0.0f);
	for (int i = 0; i < 4; ++i)
	{
		b.tint = shade(slat, 0.9f + 0.3f * chance(3, i));
		const float y = -1.65f + 0.8f * static_cast<float>(i);
		when(b, !(broken && i == 1), [&] { b.box(-5.4f, 5.4f, y, y + 0.66f, 2.45f, 2.8f, 0.08f); });
	}
	for (int i = 0; i < 4; ++i)
	{
		b.tint = shade(slat, 0.9f + 0.3f * chance(4, i));
		const float z = 3.2f + 0.88f * static_cast<float>(i), y = 1.35f + 0.2f * static_cast<float>(i);
		when(b, !(broken && i == 2), [&] { b.box(-6.1f, 6.1f, y, y + 0.32f, z, z + 0.72f, 0.08f); });
	}
	b.tint = cast;
	for (float x : { -4.6f, 0.0f, 4.6f })
		strut(b, { x, 1.55f, 2.4f }, { x, 2.35f, 6.4f }, 0.4f, 0.25f);
}
void parkingMeter(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Loose stands(b, {}, broken ? -10.0f : 0.0f, 0.0f, broken ? 7.0f : 0.0f);
	const Tint head = { 0.19f, 0.185f, 0.18f, 0.45f, 0.2f, Plaster }, pole = { 0.47f, 0.44f, 0.43f, 0.6f, 0.2f };
	b.tint = pole;
	b.turned({}, { 0.0f, 0.0f, 6.9f }, { { 0.0f, 0.68f }, { 0.05f, 0.68f }, { 0.07f, 0.36f }, { 1.0f, 0.34f } }, 8);
	b.tint = head;
	auto ring = [&](float x, float y, float z) { return rectAt(-x, x, -y, y, z); };
	b.loft({ ring(0.35f, 0.4f, 6.6f), ring(0.5f, 0.62f, 7.4f), ring(0.55f, 0.72f, 9.5f), ring(0.45f, 0.6f, 9.7f) }, true, true);
	b.tint = shade(head, 1.5f);
	Line dome;
	for (int i = 0; i <= 6; ++i)
		dome.push_back({ 0.72f * std::cos(0.5235988f * static_cast<float>(i)), 9.75f + 1.3f * std::sin(0.5235988f * static_cast<float>(i)) });
	auto cap = [&](float x) { Ring r; for (P2 p : dome) r.push_back({ x, p.x, p.y }); return r; };
	b.block({ cap(-0.42f), cap(0.42f) });
	for (float s : { -1.0f, 1.0f })
	{
		const V3 right = s > 0.0f ? kOnFront : kOnBack;
		b.tint = kSignWhite;
		b.plaque({ s * 0.42f, 0.0f, 9.85f }, right, kUp, { { -0.55f, 0.0f }, { 0.55f, 0.0f }, { 0.42f, 0.62f }, { 0.0f, 0.95f }, { -0.42f, 0.62f } }, 0.05f);
		b.tint = kSignRed;
		b.plaque({ s * 0.47f, 0.0f, 9.9f }, right, kUp, { { -0.5f, 0.0f }, { -0.05f, 0.0f }, { -0.05f, 0.75f }, { -0.38f, 0.55f } }, 0.04f);
		b.tint = kGalvanised;
		b.plaque({ s * 0.53f, 0.0f, 8.7f }, right, kUp, 0.95f, 0.8f, 0.08f);
		b.tint = kInk;
		b.plaque({ s * 0.60f, 0.0f, 8.75f }, right, kUp, 0.1f, 0.45f, 0.05f);
	}
}
void policeFence(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint steel = { 0.47f, 0.51f, 0.54f, 0.45f, 0.3f };
	const Loose stands(b, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, broken ? 5.0f : 0.0f);
	b.tint = steel;
	for (float x : { -10.0f, 9.0f })
	{
		b.box(x - 1.2f, x + 1.2f, -1.7f, 0.9f, 0.0f, 0.22f);
		b.box(x - 0.3f, x + 0.3f, -0.3f, 0.3f, 0.2f, 9.0f, 0.06f);
	}
	b.rod({ -10.0f, 0.0f, 8.75f }, { 9.0f, 0.0f, 8.75f }, 0.3f, 6);
	b.rod({ -10.0f, 0.0f, 1.7f }, { 9.0f, 0.0f, 1.7f }, 0.3f, 6);
	for (int i = 0; i < 12; ++i)
	{
		const float x = -8.55f + 1.46f * static_cast<float>(i);
		const bool out = broken && (i == 3 || i == 4 || i == 8);
		when(b, !out, [&] { bar(b, { x, 0.0f, 1.7f }, { x, 0.0f, 8.7f }, 0.16f); });
		if (i == 3 || i == 4 || i == 8)
			when(b, out, [&] { bar(b, { x, 0.0f, 1.7f }, { x + 0.8f, 1.6f, 5.4f }, 0.16f); });
	}
}
}

namespace
{
// ---- stalls, carts and what they sell -----------------------------------------------------------

const Tint kTomato = { 0.60f, 0.09f, 0.055f, 0.5f }, kLeek = { 0.42f, 0.55f, 0.15f, 0.6f }, kLemon = { 0.74f, 0.60f, 0.16f, 0.6f }, kCarrot = { 0.70f, 0.28f, 0.07f, 0.6f }, kBeet = { 0.32f, 0.04f, 0.075f, 0.5f }, kBean = { 0.72f, 0.66f, 0.48f, 0.7f }, kPeach = { 0.76f, 0.44f, 0.30f, 0.6f }, kCob = { 0.76f, 0.67f, 0.34f, 0.7f };

// Fruit in rows on a board that may slope: across and up it, seen from its upper side.
void fruit(Builder &b, V3 at, V3 right, V3 up, float w, float h, Tint t, int across, int rows, float r)
{
	const V3 x = unit(right), y = unit(up), out = unit(cross(x, y));
	b.tint = shade(t, 0.62f);
	b.plaque(at, x, y, w, h, r * 0.45f);
	++b.shape;
	for (int j = 0; j < rows; ++j)
	{
		b.tint = shade(t, 0.88f + 0.3f * chance(j + across, rows + 5));
		for (int i = 0; i < across; ++i)
		{
			const float u = w * ((static_cast<float>(i) + 0.5f + ((j & 1) ? 0.12f : -0.12f)) / static_cast<float>(across) - 0.5f), v = h * ((static_cast<float>(j) + 0.5f) / static_cast<float>(rows) - 0.5f);
			const V3 o = at + x * u + y * v + out * (r * 0.3f);
			b.turned(o, o + out * (r * 1.15f), { { 0.0f, r }, { 0.6f, r * 0.8f }, { 1.0f, 0.0f } }, 4, false);
		}
	}
}
// An open box of planks with something in it. x and y: its middle.
void fruitBox(Builder &b, float x, float y, float w, float d, float z0, float z1, Tint box_, Tint t, int across, int rows)
{
	b.tint = box_;
	b.block({ rectAt(x - w * 0.5f, x + w * 0.5f, y - d * 0.5f, y + d * 0.5f, z0), rectAt(x - w * 0.5f, x + w * 0.5f, y - d * 0.5f, y + d * 0.5f, z1 - 0.12f) }, false, true);
	b.frame(x - w * 0.5f - 0.05f, x + w * 0.5f + 0.05f, y - d * 0.5f - 0.05f, y + d * 0.5f + 0.05f, z1 - 0.3f, 0.3f, 0.18f);
	fruit(b, { x, y, z1 - 0.15f }, kOnTop, kLeft, w - 0.36f, d - 0.36f, t, across, rows, std::min((w - 0.36f) / static_cast<float>(across), (d - 0.36f) / static_cast<float>(rows)) * 0.52f);
}
// Cloth over a frame: a row of points from one side to the other, the same along its length; its ends hang.
void awning(Builder &b, const Line &over, float x0, float x1, int bays, float sag, Tint t, Tint under, float ragged = 0.0f)
{
	auto at = [&](size_t k, int i) {
		const float u = static_cast<float>(i) / static_cast<float>(bays * 2);
		const bool rim = k == 0 || k + 1 == over.size();
		return V3{ x0 + (x1 - x0) * u, over[k].x, over[k].y - ((i & 1) && !rim ? sag : 0.0f) + (rim ? ragged * (chance(17 + static_cast<int>(k), i) - 0.3f) : 0.0f) };
	};
	for (bool top : { true, false })
	{
		b.tint = top ? t : under;
		++b.shape;
		for (size_t k = 0; k + 1 < over.size(); ++k)
			for (int i = 0; i < bays * 2; ++i)
			{
				Ring q = { at(k, i), at(k, i + 1), at(k + 1, i + 1), at(k + 1, i) };
				if (!top)
					std::reverse(q.begin(), q.end());
				b.face(q);
			}
	}
}
void merchantCrate(Builder &b, float x, float y, float s, float h, float turn, float z = 0.0f)
{
	const Tint frame = wood(0.60f, 0.45f, 0.24f), inner = wood(0.34f, 0.22f, 0.12f);
	Aside aside(b);
	b.aim({ x, y, z }, 0.0f, turn);
	b.structure = false;
	const float r = s * 0.5f;
	b.tint = inner;
	b.box(-r + 0.2f, r - 0.2f, -r + 0.2f, r - 0.2f, 0.05f, h - 0.15f);
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide w = sideOf(f, -r + 0.2f, r - 0.2f, -r + 0.2f, r - 0.2f);
		b.tint = frame;
		const V3 m = w.at(r - 0.2f, h * 0.5f);
		for (float e : { -1.0f, 1.0f })
		{
			b.plaque(m + w.right * (e * (r - 0.45f)), w.right, kUp, 0.6f, h, 0.22f);
			b.plaque(m + kUp * (e * (h * 0.5f - 0.3f)), w.right, kUp, s - 0.1f, 0.6f, 0.2f);
		}
		b.plaque(m, unit(w.right * s + kUp * h), unit(w.right * -h + kUp * s), std::sqrt(s * s + h * h) * 0.82f, 0.5f, 0.14f);
		b.tint = { 0.68f, 0.70f, 0.70f, 0.7f };
		b.plaque(m, w.right, kUp, s * 0.42f, h * 0.42f, 0.24f);
		b.tint = { 0.10f, 0.13f, 0.30f, 0.7f };
		glyph(b, m + w.out() * 0.25f, w.right, kUp, s * 0.32f, "HOTX"[f]);
	}
	b.tint = frame;
	b.frame(-r + 0.05f, r - 0.05f, -r + 0.05f, r - 0.05f, h - 0.3f, 0.3f, 0.55f);
	b.structure = true;
}
// A small dark box with bottles or fruit standing in it.
void darkBox(Builder &b, float x, float y, float s, float z, float h, Tint what)
{
	fruitBox(b, x, y, s, s * 0.9f, z, z + h, wood(0.17f, 0.11f, 0.075f), what, 3, 3);
}
void cartWooden(Builder &b)
{
	prop(b, 0.13f, "PAFOODCART");
	const bool torn = hit(b);
	const Tint dark = wood(0.27f, 0.185f, 0.095f), light = wood(0.46f, 0.33f, 0.18f), pole_ = wood(0.34f, 0.15f, 0.085f), green = { 0.13f, 0.24f, 0.115f, 0.95f, 0.0f, Cloth, 0.115f, 0.215f, 0.102f, 0.5f };
	const Loose stands(b, {}, 0.0f, 0.0f, torn ? -4.0f : 0.0f);
	b.tint = dark;
	b.box(-4.3f, 3.4f, -3.1f, 3.1f, 2.4f, 8.0f, 0.1f);
	b.tint = light;
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, -4.3f, 3.4f, -3.1f, 3.1f);
		for (float a : { 0.3f, s.width * 0.5f, s.width - 0.3f })
			b.plaque(s.at(a, 5.2f), s.right, kUp, 0.55f, 5.4f, 0.2f);
		for (float z : { 2.8f, 7.6f })
			b.plaque(s.at(s.width * 0.5f, z), s.right, kUp, s.width, 0.6f, 0.24f);
	}
	b.box(-4.8f, 6.0f, -3.6f, 3.6f, 8.0f, 8.55f, 0.1f); // its counter, pans let into it
	for (int i = 0; i < 3; ++i)
	{
		b.tint = kSteel;
		const float x = 3.6f - 2.9f * static_cast<float>(i), y = i == 1 ? -1.1f : 1.0f;
		b.turned({ x, y, 8.5f }, { x, y, 8.95f }, { { 0.0f, 1.2f }, { 1.0f, 1.35f }, { 1.0f, 1.15f }, { 0.4f, 1.05f } }, 10, true);
		b.tint = i == 0 ? kTomato : i == 1 ? kBean : kLeek;
		b.turned({ x, y, 8.6f }, { x, y, 8.95f }, { { 0.0f, 1.05f }, { 0.6f, 0.8f }, { 1.0f, 0.2f } }, 8, true);
	}
	b.tint = light;
	for (float y : { -2.6f, 2.6f }) // the shafts to push it by
		b.rod({ -4.0f, y, 6.6f }, { -9.6f, y, 7.4f }, 0.24f, 5);
	b.rod({ -9.4f, -2.8f, 7.4f }, { -9.4f, 2.8f, 7.4f }, 0.24f, 5);
	b.tint = pole_;
	for (float x : { -4.0f, 3.2f })
		for (float y : { -2.9f, 2.9f })
			b.rod({ x, y, 8.4f }, { x, y, 13.6f }, 0.2f, 5);
	for (float s : { -1.0f, 1.0f })
		b.rod({ 11.6f, s * 3.8f, 13.9f }, { -9.6f, s * 3.5f, 13.5f }, 0.24f, 5);
	awning(b, { { -4.7f, 12.5f }, { -3.7f, 13.8f }, { 0.0f, 14.7f }, { 3.7f, 13.8f }, { 4.7f, 12.5f } }, -8.0f, 6.2f, 4, 0.16f, green, shade(green, 0.55f), torn ? 1.4f : 0.7f);
	b.tint = shade(green, 0.85f); // it runs out to a point at the back
	film(b, { { -8.0f, -3.7f, 13.8f }, { -8.0f, 0.0f, 14.7f }, { -11.0f, 0.0f, 13.0f } });
	film(b, { { -8.0f, 0.0f, 14.7f }, { -8.0f, 3.7f, 13.8f }, { -11.0f, 0.0f, 13.0f } });
	b.tint = kOchre;
	bar(b, { -8.0f, 0.0f, 14.75f }, { 6.2f, 0.0f, 14.75f }, 0.13f);
	for (float x : { -4.0f, 3.2f })
		for (float s : { -1.0f, 1.0f })
			bar(b, { x, 0.0f, 14.75f }, { x, s * 3.75f, 13.85f }, 0.12f);
	b.tint = kInk; // a paper lantern at the end of the pole
	bar(b, { 7.8f, 3.75f, 13.8f }, { 7.8f, 3.75f, 12.3f }, 0.07f);
	const Line paper = { { 0.0f, 0.4f }, { 0.12f, 0.72f }, { 0.88f, 0.72f }, { 1.0f, 0.4f } };
	b.tint = { 0.68f, 0.10f, 0.05f, 0.7f };
	b.turned({ 7.8f, 3.75f, 12.3f }, { 7.8f, 3.75f, 9.7f }, paper, 8);
	glowing(b, { 1.0f, 0.36f, 0.14f }, [&] { b.turned({ 7.8f, 3.75f, 12.32f }, { 7.8f, 3.75f, 9.68f }, { { 0.0f, 0.43f }, { 0.12f, 0.75f }, { 0.88f, 0.75f }, { 1.0f, 0.43f } }, 8); });
	b.tint = kIron;
	b.rod({ 0.2f, -4.6f, 2.85f }, { 0.2f, 4.6f, 2.85f }, 0.25f, 6);
	b.on("WHEELS", "WHEEL");
	for (float s : { -1.0f, 1.0f })
	{
		const Loose wheel(b, { 0.2f, s * 4.25f, 2.85f }, 0.0f, torn && s > 0.0f ? 12.0f : 0.0f, torn && s > 0.0f ? 13.0f : 0.0f);
		spokedWheel(b, {}, kLeft, 2.85f, 0.24f, wood(0.22f, 0.15f, 0.09f), wood(0.40f, 0.25f, 0.13f), 10, 0.14f);
	}
}
void cartWhite(Builder &b)
{
	prop(b, 0.13f, "PAFOODCART");
	const bool torn = hit(b);
	const Tint white = { 0.64f, 0.64f, 0.67f, 0.5f, 0.0f, Plaster };
	b.tint = white;
	b.block({ { { -6.1f, -3.4f, 3.4f }, { -6.1f, 3.4f, 3.4f }, { -6.1f, 3.4f, 7.9f }, { -6.1f, -3.4f, 7.9f } }, { { -4.8f, -3.4f, 2.1f }, { -4.8f, 3.4f, 2.1f }, { -4.8f, 3.4f, 7.9f }, { -4.8f, -3.4f, 7.9f } }, { { 4.0f, -3.4f, 2.1f }, { 4.0f, 3.4f, 2.1f }, { 4.0f, 3.4f, 7.9f }, { 4.0f, -3.4f, 7.9f } } });
	for (Facing f : { Front, Left, Back, Right })
	{
		const WallSide s = sideOf(f, f == Back ? -6.1f : -4.8f, 4.0f, -3.4f, 3.4f);
		b.tint = { 0.07f, 0.13f, 0.62f, 0.5f };
		b.plaque(s.at(s.width * 0.5f, 3.9f), s.right, kUp, s.width, 0.36f, 0.05f);
		b.tint = { 0.64f, 0.06f, 0.05f, 0.5f };
		b.plaque(s.at(s.width * 0.5f, 3.45f), s.right, kUp, s.width, 0.3f, 0.05f);
		if (f == Front || f == Back)
			letters(b, s.at(s.width * 0.5f, 6.0f), s.right, kUp, 1.5f, "SNACK", 0.2f);
	}
	b.tint = { 0.15f, 0.16f, 0.17f, 0.4f, 0.2f };
	b.box(-6.4f, 6.8f, -3.9f, 3.9f, 7.85f, 8.3f, 0.1f);
	b.tint = kSteel;
	b.frame(-6.2f, 4.2f, -3.7f, 3.7f, 8.25f, 0.35f, 0.25f);
	b.tint = { 0.24f, 0.25f, 0.26f, 0.35f, 0.3f };
	for (float x : { -4.0f, -0.6f })
		b.box(x - 1.4f, x + 1.4f, -2.6f, 0.6f, 8.25f, 8.75f, 0.1f);
	for (const auto &[x, t] : { std::pair<float, Tint>{ 1.8f, kSignRed }, { 2.8f, kLemon } }) // bottles of sauce
	{
		b.tint = t;
		b.turned({ x, 2.4f, 8.3f }, { x, 2.4f, 10.2f }, { { 0.0f, 0.36f }, { 0.65f, 0.36f }, { 0.75f, 0.16f }, { 1.0f, 0.08f } }, 6);
	}
	const Loose roof(b, { 0.0f, 0.0f, 8.3f }, torn ? -6.0f : 0.0f, 0.0f, torn ? 7.0f : 0.0f);
	b.tint = { 0.48f, 0.10f, 0.09f, 0.5f };
	for (float x : { -5.6f, 3.7f })
		for (float y : { -3.0f, 3.0f })
			b.rod({ x, y, -0.1f }, { x, y, 5.9f }, 0.18f, 5);
	const Tint red = { 0.66f, 0.025f, 0.02f, 0.8f }, yellow = { 0.76f, 0.66f, 0.03f, 0.8f }, blue = { 0.055f, 0.14f, 0.58f, 0.8f }, purple = { 0.20f, 0.05f, 0.40f, 0.8f };
	const float at[9] = { -8.5f, -7.7f, -6.9f, -5.9f, -5.1f, 3.6f, 4.4f, 5.4f, 7.0f };
	const Tint band[8] = { yellow, blue, purple, yellow, red, yellow, purple, yellow };
	for (int i = 0; i < 8; ++i)
		awning(b, { { -5.2f, torn ? 4.6f : 5.1f }, { 0.0f, 7.2f }, { 5.1f, torn ? 4.3f : 5.1f } }, at[i], at[i + 1], 1, i == 4 && torn ? 0.9f : 0.0f, band[i], shade(band[i], 0.55f), 0.0f);
	b.on("WHEELS", "WHEEL");
	b.tint = kIron;
	b.rod({ -0.7f, -3.9f, 2.85f }, { -0.7f, 3.9f, 2.85f }, 0.22f, 6);
	for (float s : { -1.0f, 1.0f })
		spokedWheel(b, { -0.7f, s * 4.0f, 2.85f }, kLeft, 2.85f, 0.2f, kInk, kSignWhite, 10, 0.08f);
}
// A shop like a box, all in yellow, its shutters propped open.
void standYellow(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint yellow = { 0.70f, 0.46f, 0.045f, 0.7f, 0.0f, Plaster }, orange = { 0.66f, 0.20f, 0.03f, 0.7f, 0.0f, Plaster };
	const float x0 = -6.6f, x1 = 7.5f, y0 = -4.0f, y1 = 3.6f, top = broken ? 10.3f : 11.6f;
	b.gives(3.0f, 0.0f, 4.0f);
	b.tint = orange;
	b.box(x0, x1, y0, y1, 0.0f, 2.8f, 0.1f);
	b.box(x0, x1, y1 - 0.5f, y1, 2.7f, top);
	for (float x : { x0, x1 - 0.8f })
		b.box(x, x + 0.8f, y0, y0 + 0.8f, 2.7f, top, 0.08f);
	b.box(x0, x1, y0 + 0.05f, y1, 6.6f, 7.4f);
	b.tint = shade(orange, 0.25f); // it is dark in there
	b.box(x0 + 0.7f, x1 - 0.7f, y1 - 1.4f, y1 - 0.4f, 2.7f, top);
	const Canvas side = { b, { (x0 + x1) * 0.5f, y1, 5.9f }, kOnLeft };
	side.shape(yellow, oblong(11.4f, 9.0f), 0.0f);
	b.tint = orange;
	writing(b, side.to(0.0f, 1.0f, 0.05f), kOnLeft, kUp, 10.0f, 5.2f, "FOH");
	print(b, side.to(0.0f, -3.0f, 0.05f), kOnLeft, kUp, 8.6f, 1.4f, 2);
	const Tint goods[4] = { kTomato, kLeek, kBean, kCarrot };
	for (int i = 0; i < 4; ++i)
	{
		const float x = x0 + 2.3f + 3.15f * static_cast<float>(i);
		fruitBox(b, x, y0 + 2.4f, 2.8f, 3.4f, 2.8f, 3.9f, wood(0.42f, 0.30f, 0.16f), goods[i], 3, 3);
		fruitBox(b, x, y0 + 2.4f, 2.8f, 3.4f, 7.4f, 8.2f, wood(0.42f, 0.30f, 0.16f), goods[(i + 2) % 4], 3, 2);
	}
	b.tint = yellow;
	auto flap = [&](V3 hinge, V3 along, float l, float out, float drop, bool gone) {
		const V3 way = unit(cross(along, kUp));
		const V3 low = way * out - kUp * (gone ? drop * 2.6f : drop), thin = kUp * 0.22f;
		const V3 a = hinge - along * (l * 0.5f), c = hinge + along * (l * 0.5f);
		b.tint = yellow;
		b.block({ { a, c, c + low, a + low }, { a + thin, c + thin, c + low + thin, a + low + thin } });
		b.tint = shade(yellow, 1.2f);
		for (int i = 0; i < 4; ++i) // corrugated
		{
			const V3 p = a + (c - a) * ((static_cast<float>(i) + 0.5f) / 4.0f) + thin;
			strut(b, p, p + low, l * 0.10f, 0.22f);
		}
		b.tint = kIron;
		for (V3 e : { a, c })
			bar(b, e + low, e - kUp * 2.9f, 0.09f);
	};
	for (float z : { 6.7f, top - 0.6f })
	{
		flap({ 0.45f, y0, z }, kFore, 12.4f, 2.9f, 1.3f, broken && z < 7.0f);
		flap({ x1, -0.2f, z }, kLeft, 6.6f, 2.9f, 1.2f, false);
		flap({ x0, -0.2f, z }, kRight, 6.6f, 2.9f, 1.2f, broken && z > 7.0f);
	}
	b.tint = yellow;
	b.plate(rect(x0 - 0.4f, x1 + 0.4f, y0 - 0.4f, y1 + 0.4f), top - 0.1f, top + 0.3f, 0.08f);
	b.tint = shade(yellow, 1.15f);
	repeat(b, { 0.0f, 1.45f, 0.0f }, 5);
	b.box(x0 - 0.3f, x1 + 0.3f, y0 + 0.2f, y0 + 0.75f, top + 0.25f, top + 0.42f);
	b.use(yellow);
}
// A stall of planks grown grey, fruit heaped behind its boards.
void standGrey(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint grey = { 0.39f, 0.37f, 0.335f, 0.92f, 0.0f, Boards }, pale = wood(0.42f, 0.395f, 0.36f);
	b.gives(3.0f, 1.0f, 4.0f);
	b.tint = grey;
	b.box(-7.5f, 7.5f, -4.8f, 4.8f, 0.1f, 7.2f);
	b.tint = shade(pale, 0.8f);
	b.frame(-7.75f, 7.75f, -5.05f, 5.05f, 6.7f, 0.75f, 0.7f);
	const Tint goods[6] = { kLemon, kCob, kLeek, kCob, kPeach, kLemon };
	for (int i = 0; i < 6; ++i)
		fruit(b, { -4.6f + 4.6f * static_cast<float>(i % 3), i < 3 ? -2.1f : 2.1f, 7.2f }, kOnTop, kLeft, 4.5f, 4.1f, goods[i], 4, 3, 0.66f);
	b.tint = pale;
	for (float x : { -7.0f, 7.0f }) // walls of two boards at the back, thin posts in front
	{
		b.box(x - 0.25f, x + 0.25f, 1.7f, 4.7f, 7.3f, 14.0f, 0.06f);
		b.box(x - 0.2f, x + 0.2f, -4.7f, -4.2f, 7.3f, 14.4f);
	}
	const Canvas note = { b, { -7.25f, 3.2f, 11.2f }, kOnBack };
	note.shape(kSignWhite, oblong(2.0f, 2.2f), 0.0f);
	b.tint = kInk;
	print(b, note.to(0.0f, 0.0f, 0.05f), kOnBack, kUp, 1.6f, 1.6f, 4);
	const Loose roof(b, { 0.0f, 4.9f, broken ? 12.6f : 13.5f }, broken ? 5.0f : 0.0f, 0.0f, broken ? -13.0f : -6.0f);
	b.tint = pale;
	const int n = 7;
	for (int k = 0; k < 2; ++k)
	{
		const bool gap = k == 1;
		b.stamps.clear();
		for (int i = k; i < n; i += 2)
			b.stamps.push_back({ b.part, { 2.34f * static_cast<float>(i - k), 0.0f, 0.0f } });
		b.tint = shade(pale, gap ? 0.86f : 1.08f);
		const float x = -8.15f + 2.34f * static_cast<float>(k);
		b.plate(rect(x, x + 2.26f, broken && gap ? -8.0f : -10.9f, 1.1f), 0.0f, 0.45f, 0.08f);
	}
	b.use(shade(pale, 0.75f));
	for (float y : { -9.4f, -0.4f })
		b.box(-7.9f, 7.9f, y - 0.35f, y + 0.35f, -0.55f, 0.02f);
	b.tint = kFadedRed; // a cloth along the front with writing
	b.box(-8.1f, 8.1f, -11.15f, -10.85f, -1.75f, 0.35f);
	b.tint = kSignWhite;
	writing(b, { 0.0f, -11.15f, -0.7f }, kFore, kUp, 13.0f, 1.8f, "wOaTsHgo");
}
void standMat(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint box_ = wood(0.58f, 0.46f, 0.36f), straw = { 0.52f, 0.43f, 0.24f, 0.95f, 0.0f, Marking, 0.31f, 0.235f, 0.11f, 0.45f };
	const Tint goods[4] = { kTomato, kLeek, kBean, kBeet };
	for (int i = 0; i < 4; ++i)
	{
		const float x = 5.6f - 3.75f * static_cast<float>(i);
		b.tint = box_;
		b.box(x - 1.83f, x + 1.83f, -2.5f, 1.4f, 0.0f, 2.35f, 0.06f);
		fruitBox(b, x, -0.55f, 3.6f, 3.9f, 2.35f, 4.7f, shade(box_, 1.1f), goods[i], 4, 4);
		b.tint = shade(box_, 0.55f);
		for (float z : { 1.15f, 3.5f })
			for (float s : { -1.0f, 1.0f })
				b.plaque({ x, s > 0.0f ? 1.4f : -2.5f, z }, s > 0.0f ? kOnLeft : kFore, kUp, 3.3f, 0.16f, 0.02f);
	}
	for (float s : { -1.0f, 1.0f }) // what it costs
	{
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		b.tint = { 0.62f, 0.66f, 0.56f, 0.8f };
		b.plaque({ 0.0f, s > 0.0f ? 1.45f : -2.55f, 2.6f }, right, kUp, 4.2f, 2.7f, 0.12f);
		b.tint = kInk;
		writing(b, { 0.0f, s > 0.0f ? 1.57f : -2.67f, 2.6f }, right, kUp, 3.8f, 2.4f, "CO");
	}
	b.tint = wood(0.34f, 0.19f, 0.12f);
	b.structure = false; // (leaning or upright, as many faces)
	for (float x : { -8.0f, 8.2f })
		for (float y : { -6.0f, 4.1f })
		{
			const bool low = broken && x > 0.0f && y > 0.0f;
			b.rod({ x, y, 0.0f }, low ? V3{ x - 2.0f, y + 0.5f, 6.6f } : V3{ x, y, 12.1f }, 0.17f, 5);
		}
	b.structure = true;
	b.tint = straw;
	auto at = [&](int i, int j) {
		const float u = static_cast<float>(i) / 4.0f, v = static_cast<float>(j) / 3.0f;
		const bool rim = i == 0 || j == 0 || i == 4 || j == 3;
		const float down = broken ? 5.6f * u * u * v * v : 0.0f;
		return V3{ -8.4f + 17.2f * u + (rim ? 0.4f * (chance(i, j) - 0.5f) : 0.0f), -6.4f + 11.0f * v, 12.2f - 1.0f * std::sin(u * 3.1416f) * std::sin(v * 3.1416f) - down };
	};
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 3; ++j)
			film(b, { at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1) });
	b.tint = shade(straw, 0.6f);
	for (int j = 0; j <= 3; j += 3)
		for (int i = 0; i < 4; ++i)
			bar(b, at(i, j), at(i + 1, j), 0.13f);
}
// Strings of dried things and lanterns under the roof of a stall.
void hangings(Builder &b, V3 at)
{
	const Tint all[3] = { { 0.64f, 0.09f, 0.05f, 0.7f }, { 0.72f, 0.52f, 0.09f, 0.7f }, { 0.34f, 0.16f, 0.07f, 0.8f } };
	for (int i = 0; i < 3; ++i)
	{
		const V3 o = at + kFore * (-1.7f * static_cast<float>(i));
		b.tint = kInk;
		bar(b, o, o - kUp * 0.9f, 0.05f);
		b.tint = all[i];
		b.turned(o - kUp * 0.8f, o - kUp * (2.6f + 0.6f * static_cast<float>(i & 1)), { { 0.0f, 0.2f }, { 0.2f, 0.55f }, { 0.8f, 0.5f }, { 1.0f, 0.15f } }, 6);
	}
}
void junkDealerRed(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint red = { 0.44f, 0.06f, 0.065f, 0.9f, 0.0f, Cloth, 0.405f, 0.055f, 0.06f, 0.6f }, dark = wood(0.18f, 0.12f, 0.08f);
	b.gives(2.0f, 3.0f, 5.0f);
	b.tint = dark;
	for (float x : { -10.8f, 10.8f })
		for (float y : { -4.0f, 9.9f })
			b.box(x - 0.3f, x + 0.3f, y - 0.3f, y + 0.3f, 0.0f, 13.0f);
	b.box(-10.3f, 10.3f, -3.4f, 0.8f, 0.3f, 6.3f, 0.08f); // the counter, a cloth over its front
	b.tint = shade(dark, 1.5f);
	b.box(-10.6f, 10.6f, -3.8f, 1.1f, 6.2f, 6.8f, 0.08f);
	b.tint = shade(dark, 1.8f);
	for (float x : { -10.0f, -5.0f, 0.0f, 5.0f, 10.0f })
		b.plaque({ x, -3.4f, 3.3f }, kFore, kUp, 0.6f, 5.8f, 0.2f);
	b.tint = { 0.55f, 0.06f, 0.16f, 0.85f };
	b.plaque({ -1.0f, -3.4f, 4.2f }, kFore, kUp, 11.0f, 2.3f, 0.3f);
	b.tint = kSignWhite;
	writing(b, { -1.0f, -3.7f, 4.2f }, kFore, kUp, 10.0f, 2.0f, "HOTwOF");
	b.tint = dark; // a chest at the side
	b.box(7.2f, 11.4f, 2.4f, 8.6f, 0.0f, 6.0f, 0.12f);
	b.tint = { 0.52f, 0.17f, 0.05f, 0.8f };
	b.plaque({ 11.4f, 5.5f, 3.2f }, kOnFront, kUp, 2.6f, 3.2f, 0.12f);
	merchantCrate(b, 5.0f, -1.2f, 3.4f, 3.0f, 12.0f, 6.8f);
	darkBox(b, -4.2f, -1.3f, 3.2f, 6.8f, 1.6f, kCarrot);
	darkBox(b, -8.0f, -1.3f, 3.0f, 6.8f, 1.4f, kBeet);
	darkBox(b, 0.6f, -1.3f, 3.0f, 6.8f, 1.2f, kLemon);
	hangings(b, { -2.6f, 8.6f, 12.6f });
	merchantCrate(b, broken ? 17.2f : 17.4f, 5.6f, 5.4f, 5.9f, -14.0f);
	darkBox(b, 13.4f, 0.8f, 2.6f, 0.0f, 3.4f, kBeet);
	merchantCrate(b, -14.4f, 3.6f, 5.4f, 5.9f, 9.0f);
	darkBox(b, -14.4f, 3.6f, 4.4f, 5.9f, 3.9f, kCarrot);
	darkBox(b, -14.8f, -2.4f, 3.6f, 0.0f, 3.6f, kTomato);
	const Loose roof(b, { 0.0f, 3.0f, 0.0f }, broken ? 3.0f : 0.0f);
	awning(b, { { -7.5f, broken ? 10.6f : 12.4f }, { -7.5f, 15.6f }, { 0.0f, 16.4f }, { 7.4f, 14.9f }, { 7.4f, broken ? 10.0f : 11.9f } }, -11.4f, 11.4f, 4, broken ? 1.5f : 0.35f, red, shade(red, 0.5f), 0.4f);
	b.tint = shade(red, 0.8f);
	for (float x : { -11.4f, 11.4f })
	{
		film(b, { { x, -7.5f, 12.4f }, { x, 7.4f, 11.9f }, { x, 7.4f, 14.9f }, { x, -7.5f, 15.6f } });
		film(b, { { x, -7.5f, 15.6f }, { x, 7.4f, 14.9f }, { x, 0.0f, 16.4f } });
	}
}
void junkDealerBlue(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint blue = { 0.095f, 0.195f, 0.27f, 0.85f, 0.0f, Cloth, 0.087f, 0.18f, 0.25f, 0.6f }, dark = wood(0.18f, 0.12f, 0.08f);
	b.tint = wood(0.24f, 0.15f, 0.10f);
	for (float x : { -5.9f, 12.0f })
		for (float y : { -6.0f, 6.0f })
			b.rod({ x, y, broken && x > 0.0f ? -1.0f : -7.8f }, { x, y, broken && x > 0.0f ? 9.4f : 12.2f }, 0.24f, 5);
	b.rod({ -5.9f, 6.0f, 5.9f }, { 12.0f, 6.0f, 5.9f }, 0.16f, 5);
	b.tint = dark;
	b.box(7.4f, 11.6f, -5.6f, 5.2f, 0.0f, 5.8f, 0.12f);
	b.tint = shade(dark, 1.7f);
	b.box(7.1f, 11.9f, -5.9f, 5.5f, 5.7f, 6.2f, 0.08f);
	for (float y : { -5.0f, -1.6f, 1.8f, 4.8f })
		for (float s : { -1.0f, 1.0f })
			b.plaque({ s > 0.0f ? 11.6f : 7.4f, y, 2.9f }, s > 0.0f ? kOnFront : kOnBack, kUp, 0.6f, 5.4f, 0.16f);
	b.tint = { 0.52f, 0.08f, 0.13f, 0.85f };
	b.plaque({ 7.4f, 0.0f, 3.6f }, kOnBack, kUp, 7.4f, 2.0f, 0.26f);
	b.tint = kSignWhite;
	writing(b, { 7.14f, 0.0f, 3.6f }, kOnBack, kUp, 6.8f, 1.7f, "OaTH");
	b.tint = { 0.58f, 0.20f, 0.05f, 0.8f };
	b.plaque({ 9.6f, 5.2f, 3.0f }, kOnLeft, kUp, 2.2f, 2.8f, 0.12f);
	merchantCrate(b, 9.4f, -2.8f, 3.0f, 2.6f, 10.0f, 6.2f);
	darkBox(b, 9.5f, 2.4f, 2.8f, 6.2f, 1.2f, kLemon);
	hangings(b, { 1.0f, 5.6f, 12.4f });
	merchantCrate(b, -9.8f, 1.0f, 5.0f, 5.5f, -10.0f);
	darkBox(b, -8.8f, 1.6f, 2.6f, 5.5f, 3.1f, kCarrot);
	darkBox(b, -11.4f, 0.6f, 2.4f, 5.5f, 3.1f, kTomato);
	const Loose roof(b, { 2.9f, 0.0f, 0.0f }, broken ? -7.0f : 0.0f);
	const float low = broken ? -1.2f : 0.0f;
	awning(b, { { -6.6f, 11.0f + low }, { -6.6f, 13.5f + low }, { 0.0f, 14.6f + low }, { 6.7f, 13.7f + low }, { 6.7f, 11.2f + low } }, -9.7f, 9.9f, 4, broken ? 1.3f : 0.3f, blue, shade(blue, 0.5f), broken ? 1.2f : 0.3f);
	b.tint = shade(blue, 0.85f);
	for (float x : { -9.7f, 9.9f })
	{
		film(b, { { x, -6.6f, 11.0f + low }, { x, 6.7f, 11.2f + low }, { x, 6.7f, 13.7f + low }, { x, -6.6f, 13.5f + low } });
		film(b, { { x, -6.6f, 13.5f + low }, { x, 6.7f, 13.7f + low }, { x, 0.0f, 14.6f + low } });
	}
	b.tint = kSignWhite;
	writing(b, { 0.1f, 6.8f, 12.4f + low }, kOnLeft, kUp, 17.5f, 2.2f, "TwOaFCsHgo");
	writing(b, { 0.1f, -6.7f, 12.2f + low }, kFore, kUp, 17.5f, 2.2f, "TwOaFCsHgo");
}
// A tent of salmon cloth, its goods on a slope under the awning.
void marketTent(Builder &b)
{
	prop(b, 0.13f);
	const Tint salmon = { 0.50f, 0.22f, 0.155f, 0.95f, 0.0f, Cloth, 0.46f, 0.20f, 0.14f, 0.7f };
	b.gives(-4.0f, 5.0f, 4.0f);
	const float x0 = -10.6f, x1 = 10.4f, y0 = 1.0f, y1 = 9.2f, top = 12.2f;
	b.tint = salmon;
	auto wall = [&](V3 p, V3 q, int n) { // cloth that hangs in folds, outside and in
		const V3 out = unit(cross(q - p, kUp));
		for (int i = 0; i < n; ++i)
		{
			const float u = static_cast<float>(i) / static_cast<float>(n), v = static_cast<float>(i + 1) / static_cast<float>(n);
			const V3 a = p + (q - p) * u, c = p + (q - p) * v, fa = out * ((i & 1) ? 0.35f : 0.0f), fc = out * ((i & 1) ? 0.0f : 0.35f);
			film(b, { a + fa * 1.6f, c + fc * 1.6f, c + kUp * top, a + kUp * top });
		}
	};
	wall({ x1, y1, 0.1f }, { x0, y1, 0.1f }, 8);
	wall({ x0, y1, 0.1f }, { x0, y0, 0.1f }, 4);
	wall({ x1, y0, 0.1f }, { x1, y1, 0.1f }, 4);
	b.tint = shade(salmon, 1.12f);
	awning(b, { { -8.5f, 7.0f }, { -8.0f, 8.0f }, { y0, 12.6f }, { y1 + 0.1f, 12.2f } }, x0, x1, 3, 0.35f, b.tint, shade(salmon, 0.55f), 0.0f);
	const Tint pole_ = { 0.10f, 0.22f, 0.13f, 0.6f };
	b.tint = pole_;
	for (float x : { x0 + 0.3f, x1 - 0.3f })
	{
		b.rod({ x, y0, 0.1f }, { x, y0, 12.2f }, 0.22f, 5);
		b.rod({ x, y0, 5.6f }, { x, -8.0f, 7.9f }, 0.2f, 5);
	}
	b.rod({ x0 + 0.3f, -8.0f, 7.9f }, { x1 - 0.3f, -8.0f, 7.9f }, 0.18f, 5);
	b.tint = wood(0.44f, 0.33f, 0.21f);
	const float bx0 = -9.4f, bx1 = 9.2f;
	b.block({ { { bx0, 1.6f, 0.1f }, { bx0, -8.7f, 0.1f }, { bx0, -8.7f, 1.6f }, { bx0, 1.6f, 5.4f } }, { { bx1, 1.6f, 0.1f }, { bx1, -8.7f, 0.1f }, { bx1, -8.7f, 1.6f }, { bx1, 1.6f, 5.4f } } });
	const V3 up = unit(V3{ 0.0f, 10.3f, 3.8f });
	const Tint goods[12] = { kBeet, kLemon, kCob, kPeach, kCarrot, kLemon, kLeek, kCob, kTomato, kCob, kLeek, kCarrot };
	for (int i = 0; i < 12; ++i)
	{
		const int c = i % 4, r = i / 4;
		const V3 at = V3{ bx0 + 2.35f + 4.63f * static_cast<float>(c), -8.7f, 1.6f } + up * (1.85f + 3.6f * static_cast<float>(r));
		fruit(b, at, kFore, up, 4.3f, 3.3f, goods[i], 3, 3, 0.66f);
	}
	b.tint = wood(0.52f, 0.40f, 0.26f);
	for (int c = 0; c <= 4; ++c)
	{
		const V3 p = { bx0 + 0.05f + 4.63f * static_cast<float>(c), -8.7f, 1.7f };
		strut(b, p, p + up * 10.9f, 0.3f, 0.6f);
	}
}
void cobs(Builder &b, V3 at, float turn)
{
	Aside aside(b);
	b.tint = kCob;
	for (int i = 0; i < 3; ++i)
	{
		b.aim(at + kUp * (0.18f * static_cast<float>(i)), 4.0f, turn + 14.0f * static_cast<float>(i));
		b.turned({ -1.3f, 0.35f * static_cast<float>(i) - 0.35f, 0.2f }, { 1.3f, 0.35f * static_cast<float>(i) - 0.35f, 0.2f }, { { 0.0f, 0.10f }, { 0.25f, 0.27f }, { 0.8f, 0.24f }, { 1.0f, 0.05f } }, 6);
	}
}
void marketBoxes(Builder &b)
{
	prop(b, 0.15f);
	const Tint box_ = wood(0.52f, 0.49f, 0.40f);
	fruitBox(b, 3.65f, -1.4f, 3.3f, 2.4f, 0.0f, 2.05f, box_, kPeach, 5, 4);
	fruitBox(b, -0.5f, -1.4f, 3.4f, 2.4f, 0.0f, 1.95f, shade(box_, 0.6f), kBeet, 5, 4);
	fruitBox(b, -3.7f, -0.1f, 2.3f, 3.4f, 0.0f, 1.95f, shade(box_, 0.55f), kLeek, 4, 5);
	b.tint = box_;
	b.box(-4.85f, -2.65f, 1.8f, 4.75f, 0.0f, 2.0f, 0.06f);
	b.tint = kCob; // grain heaped high
	b.loft({ rectAt(-4.75f, -2.75f, 1.9f, 4.65f, 1.95f), rectAt(-4.6f, -2.9f, 2.1f, 4.45f, 2.5f), rectAt(-4.2f, -3.3f, 2.6f, 3.9f, 2.85f) }, false, true);
	cobs(b, { 4.2f, -2.9f, 2.25f }, 70.0f);
	cobs(b, { 0.0f, -2.8f, 2.15f }, 100.0f);
	b.tint = { 0.055f, 0.06f, 0.21f, 0.5f };
	b.turned({ 0.9f, 3.6f, 0.0f }, { 0.9f, 3.6f, 1.1f }, { { 0.0f, 0.95f }, { 0.75f, 1.2f }, { 1.0f, 1.25f }, { 1.0f, 1.05f }, { 0.6f, 0.95f } }, 8);
	fruit(b, { 0.9f, 3.6f, 0.85f }, kOnTop, kLeft, 1.5f, 1.5f, kTomato, 3, 3, 0.36f);
	b.tint = kTomato;
	b.turned({ 0.9f, 3.6f, 1.1f }, { 0.9f, 3.6f, 1.7f }, { { 0.0f, 0.45f }, { 0.6f, 0.4f }, { 1.0f, 0.06f } }, 6);
}
void marketSlope(Builder &b)
{
	prop(b, 0.13f);
	const float x0 = 1.8f, x1 = 19.5f, y0 = -8.0f, y1 = 4.0f;
	b.tint = wood(0.44f, 0.36f, 0.26f);
	b.block({ { { x0, y0, -0.3f }, { x0, y1, -0.3f }, { x0, y1, 1.6f }, { x0, y0, 9.8f } }, { { x1, y0, -0.3f }, { x1, y1, -0.3f }, { x1, y1, 1.6f }, { x1, y0, 9.8f } } });
	b.tint = wood(0.30f, 0.23f, 0.16f);
	for (int i = 0; i < 6; ++i)
		b.plaque({ x0 + 0.5f + 3.3f * static_cast<float>(i), y0, 4.8f }, kFore, kUp, 0.7f, 9.6f, 0.15f);
	const V3 up = unit(V3{ 0.0f, y0 - y1, 8.2f });
	const Tint goods[12] = { kCarrot, kLeek, kLeek, kLemon, kLemon, kLemon, kCob, kCarrot, kBeet, kLemon, kCob, kCarrot };
	for (int i = 0; i < 12; ++i)
	{
		const int c = i % 4, r = i / 4;
		fruit(b, V3{ x1 - 2.25f - 4.4f * static_cast<float>(c), y1, 1.65f } + up * (2.5f + 4.75f * static_cast<float>(r)), kOnLeft, up, 4.0f, 4.4f, goods[i], 3, 4, 0.66f);
	}
	b.tint = wood(0.54f, 0.43f, 0.29f);
	for (int c = 0; c <= 4; ++c)
	{
		const V3 p = { x1 - 0.1f - 4.4f * static_cast<float>(c), y1, 1.75f };
		strut(b, p, p + up * 14.5f, 0.36f, 0.6f);
	}
	for (int r = 0; r <= 3; ++r)
	{
		const V3 p = V3{ x0, y1, 1.75f } + up * (0.15f + 4.75f * static_cast<float>(r));
		strut(b, p, p + kFore * (x1 - x0), 0.36f, 0.6f);
	}
	fruitBox(b, -3.2f, 1.2f, 7.4f, 6.2f, -0.3f, 4.4f, wood(0.52f, 0.49f, 0.40f), kTomato, 5, 4);
	const Tint blue = { 0.055f, 0.20f, 0.36f, 0.6f, 0.0f, Plaster };
	b.tint = blue;
	b.turned({ -15.6f, -2.0f, -0.3f }, { -15.6f, -2.0f, 8.6f }, { { 0.0f, 3.5f }, { 0.32f, 3.5f }, { 0.33f, 3.75f }, { 0.36f, 3.75f }, { 0.37f, 3.5f }, { 0.65f, 3.5f }, { 0.66f, 3.75f }, { 0.69f, 3.75f }, { 0.70f, 3.5f }, { 1.0f, 3.5f }, { 1.0f, 3.15f }, { 0.9f, 3.1f } }, 10);
	b.tint = kBean;
	b.turned({ -15.6f, -2.0f, 8.0f }, { -15.6f, -2.0f, 9.7f }, { { 0.0f, 3.15f }, { 0.5f, 2.5f }, { 1.0f, 0.4f } }, 8);
	b.tint = { 0.46f, 0.20f, 0.10f, 0.6f };
	b.turned({ -11.4f, 4.5f, -0.3f }, { -11.4f, 4.5f, 8.3f }, { { 0.0f, 1.9f }, { 0.2f, 2.7f }, { 0.55f, 3.1f }, { 0.82f, 2.2f }, { 0.88f, 2.1f }, { 0.96f, 3.2f }, { 1.0f, 3.3f }, { 1.0f, 2.9f }, { 0.93f, 2.5f } }, 10);
	b.tint = kCob;
	b.turned({ -11.4f, 4.5f, 7.7f }, { -11.4f, 4.5f, 9.1f }, { { 0.0f, 2.8f }, { 0.5f, 2.1f }, { 1.0f, 0.3f } }, 8);
	b.tint = wood(0.34f, 0.24f, 0.15f);
	b.turned({ -18.0f, 5.0f, -0.3f }, { -18.0f, 5.0f, 3.6f }, { { 0.0f, 1.8f }, { 1.0f, 2.4f } }, 8);
	b.tint = shade(kLeek, 0.75f);
	for (int i = 0; i < 6; ++i)
	{
		const float a = 1.0471976f * static_cast<float>(i);
		b.turned(V3{ -18.0f + 1.35f * std::cos(a), 5.0f + 1.35f * std::sin(a), 3.4f }, V3{ -18.0f + 1.5f * std::cos(a), 5.0f + 1.5f * std::sin(a), 5.0f }, { { 0.0f, 0.95f }, { 0.6f, 0.75f }, { 1.0f, 0.1f } }, 5);
	}
	b.turned({ -18.0f, 5.0f, 3.5f }, { -18.0f, 5.0f, 5.5f }, { { 0.0f, 1.1f }, { 0.6f, 0.8f }, { 1.0f, 0.1f } }, 6);
}
// A kiosk hung all over with papers and posters.
void newsstand(Builder &b)
{
	prop(b, 0.14f);
	const Tint boards = { 0.25f, 0.215f, 0.175f, 0.9f, 0.0f, Boards }, roof = { 0.135f, 0.165f, 0.205f, 0.85f, 0.0f, Deck }, canvas_ = { 0.32f, 0.155f, 0.115f, 0.9f, 0.0f, Cloth, 0.29f, 0.14f, 0.104f, 0.7f };
	const float x0 = -14.8f, x1 = 13.4f, y0 = -14.6f, y1 = 15.2f, top = 25.4f;
	b.gives(-2.0f, 4.0f, 9.0f);
	b.tint = boards;
	b.box(x0, x1, y0, y1, 0.1f, 9.0f);
	b.box(x0, x1 - 6.0f, y0, y1, 8.9f, top);
	for (float y : { y0, y1 - 1.6f })
		b.box(x1 - 6.1f, x1, y, y + 1.6f, 8.9f, top);
	b.box(x1 - 1.0f, x1, y0 + 1.5f, y1 - 1.5f, 21.6f, top);
	b.tint = kBore;
	b.plaque({ x1 - 5.95f, (y0 + y1) * 0.5f, 15.2f }, kOnFront, kUp, 26.0f, 12.0f, 0.05f);
	static const Tint sheets[7] = { { 0.62f, 0.60f, 0.53f, 0.9f }, { 0.55f, 0.50f, 0.40f, 0.9f }, { 0.66f, 0.64f, 0.60f, 0.9f }, { 0.44f, 0.38f, 0.30f, 0.9f }, { 0.52f, 0.14f, 0.09f, 0.85f }, { 0.14f, 0.25f, 0.40f, 0.85f }, { 0.60f, 0.46f, 0.14f, 0.85f } };
	auto papers = [&](V3 corner, V3 right, float w, float h, int across, int rows, int seed) { // one lapped over the next
		const float sx = w / static_cast<float>(across), sy = h / static_cast<float>(rows);
		for (int j = 0; j < rows; ++j)
			for (int i = 0; i < across; ++i)
			{
				if (chance(seed + 40, i * 7 + j) < 0.13f)
					continue;
				const float t = 0.12f * (chance(seed + 9, i * 5 + j) - 0.5f);
				const V3 x = unit(right + kUp * t), y = unit(kUp - right * t), m = corner + right * (sx * (static_cast<float>(i) + 0.5f)) + kUp * (sy * (static_cast<float>(j) + 0.5f));
				const Tint paper = sheets[static_cast<size_t>(6.99f * chance(seed, i * 3 + j * 11))];
				const float off = 0.06f + 0.10f * static_cast<float>((i + j) % 3), hw = sx * (0.86f + 0.2f * chance(seed + 3, i + j * 13)), hh = sy * 0.92f;
				b.tint = paper;
				b.plaque(m, x, y, hw, hh, off);
				if (chance(seed + 21, i + j * 5) > 0.45f)
				{
					b.tint = paper.r > 0.5f && paper.g > 0.4f ? kInk : kSignWhite;
					print(b, m + unit(cross(x, y)) * off + y * (hh * 0.08f), x, y, hw * 0.78f, hh * 0.7f, 3);
				}
			}
	};
	papers({ x1 - 1.0f, y1, 1.0f }, kAft, 24.0f, 22.5f, 7, 6, 3);
	papers({ x1, y0 + 1.0f, 0.8f }, kLeft, 27.0f, 7.0f, 8, 2, 5);
	papers({ x0 + 1.5f, y0, 2.0f }, kFore, 17.0f, 17.0f, 5, 4, 7);
	b.tint = shade(boards, 0.7f);
	b.plaque({ x0, 5.0f, 8.6f }, kOnBack, kUp, 7.6f, 17.0f, 0.25f, 0.05f); // the door
	b.tint = kGalvanised;
	b.plaque({ x0 - 0.25f, 2.4f, 8.6f }, kOnBack, kUp, 0.5f, 1.2f, 0.4f);
	b.tint = wood(0.38f, 0.28f, 0.17f); // the counter, two rows of magazines on it
	b.box(x1 - 5.8f, 18.4f, y0 + 0.4f, y1 - 0.4f, 8.8f, 9.7f, 0.12f);
	const V3 up = unit(V3{ -1.0f, 0.0f, 0.55f });
	for (int r = 0; r < 2; ++r)
		for (int i = 0; i < 10; ++i)
		{
			const V3 at = V3{ 16.9f, y0 + 2.3f + 2.75f * static_cast<float>(i), 10.0f } + up * (3.6f * static_cast<float>(r));
			b.tint = sheets[static_cast<size_t>(6.99f * chance(61 + r, i))];
			b.plaque(at, kOnFront, up, 2.3f, 3.1f, 0.3f);
			b.tint = sheets[static_cast<size_t>(6.99f * chance(71 + r, i))];
			b.plaque(at + unit(cross(kOnFront, up)) * 0.3f + up * 0.6f, kOnFront, up, 1.7f, 1.1f, 0.05f);
		}
	b.tint = kIron;
	for (float y : { y0 + 0.8f, y1 - 0.8f })
		b.rod({ x1, y, 15.6f }, { 24.4f, y, 21.4f }, 0.26f, 5);
	{
		Aside aside(b);
		b.aim({ x1, 0.3f, 0.0f }, 0.0f, -90.0f); // the awning: across is now along y
		awning(b, { { 0.2f, 25.6f }, { 6.2f, 23.8f }, { 11.4f, 21.6f }, { 11.8f, 20.2f } }, -15.4f, 15.4f, 5, 0.3f, canvas_, shade(canvas_, 0.5f), 0.3f);
	}
	glowing(b, kLamplight, [&] { sheet(b, { x1 - 5.85f, (y0 + y1) * 0.5f, 15.4f }, kOnFront, kUp, 25.6f, 11.4f); });
	const Loose lid(b, { 0.0f, 0.0f, top - 0.1f }, 1.2f);
	b.tint = roof;
	b.plate(rect(x0 - 2.0f, x1 + 3.4f, y0 - 2.0f, y1 + 2.1f), 0.0f, 1.3f, 0.2f);
	b.tint = shade(roof, 0.7f);
	for (float y : { -5.4f, 5.6f })
		b.box(x0 - 2.05f, x1 + 3.45f, y - 0.3f, y + 0.3f, 1.2f, 1.5f);
}
void sunCanvas(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint ochre = { 0.50f, 0.32f, 0.09f, 0.95f, 0.0f, Marking, 0.29f, 0.165f, 0.04f, 0.45f }, pole_ = wood(0.27f, 0.18f, 0.10f);
	b.tint = pole_;
	for (float x : { -5.8f, 5.8f })
		for (float y : { -9.6f, 9.6f })
		{
			const bool leans = broken && x > 0.0f && y > 0.0f;
			b.rod({ x, y, 0.0f }, leans ? V3{ x - 1.6f, y - 1.0f, 8.8f } : V3{ x * 0.98f, y, x > 0.0f ? 13.4f : 15.0f }, 0.27f, 5);
		}
	const int nx = 4, ny = 6;
	auto at = [&](int i, int j) {
		const float u = static_cast<float>(i) / nx, v = static_cast<float>(j) / ny;
		const bool rim = i == 0 || j == 0 || i == nx || j == ny;
		const float ragged = rim ? 0.75f * (chance(i + 3, j + 7) - 0.4f) : 0.0f, down = broken ? 5.0f * u * u * v * v : 0.0f;
		return V3{ -6.7f + 13.4f * u + (i == 0 ? -ragged : i == nx ? ragged : 0.0f), -10.6f + 21.2f * v + (j == 0 ? -ragged : j == ny ? ragged : 0.0f), 15.2f - 1.6f * u - 0.9f * std::sin(u * 3.1416f) * std::sin(v * 3.1416f) + 0.22f * ((i + j) & 1 ? 1.0f : -1.0f) * (rim ? 0.4f : 1.0f) - down };
	};
	b.tint = ochre;
	for (int i = 0; i < nx; ++i)
		for (int j = 0; j < ny; ++j)
		{
			const V3 p = at(i, j), q = at(i + 1, j), r = at(i + 1, j + 1), s = at(i, j + 1), m = (p + q + r + s) * 0.25f;
			const bool hole = i == 2 && j == 1, more = (i == 1 && j == 4) || (i == 3 && j == 3);
			if (!hole && !more)
				film(b, { p, q, r, s });
			else // a hole worn or burnt in it
			{
				b.tint = shade(ochre, 0.75f);
				const V3 c[4] = { p, q, r, s };
				for (int k = 0; k < 4; ++k)
				{
					const V3 a = c[k], e = c[(k + 1) % 4], ia = m + (a - m) * (0.42f + 0.25f * chance(i, k)), ie = m + (e - m) * (0.42f + 0.25f * chance(i, (k + 1) % 4));
					film(b, { a, e, ie, ia });
				}
				b.tint = ochre;
				if (more)
					when(b, !broken, [&] { film(b, { m + (p - m) * 0.7f, m + (q - m) * 0.7f, m + (r - m) * 0.7f, m + (s - m) * 0.7f }); });
			}
		}
	const V3 patch = (at(1, 3) + at(2, 4)) * 0.5f + kUp * 0.12f; // and a patch sewn on
	b.tint = { 0.62f, 0.52f, 0.40f, 0.95f };
	b.plaque(patch, unit(at(2, 3) - at(1, 3)), unit(at(1, 4) - at(1, 3)), 1.8f, 1.7f, 0.06f);
	b.tint = { 0.44f, 0.10f, 0.07f, 0.95f };
	b.plaque(patch + kUp * 0.06f, unit(at(2, 3) - at(1, 3)), unit(at(1, 4) - at(1, 3)), 0.9f, 1.1f, 0.05f);
}
void cafeTable(Builder &b)
{
	prop(b, 0.14f);
	const bool broken = hit(b);
	const Tint weave = wood(0.45f, 0.31f, 0.21f), chair = wood(0.31f, 0.185f, 0.10f), leg = wood(0.46f, 0.26f, 0.15f);
	const float g = broken ? -0.4f : -2.2f;
	{
		const Loose shade_(b, { 0.0f, 0.0f, 5.0f }, broken ? 19.0f : 0.0f, broken ? 15.0f : 0.0f, broken ? -9.0f : 0.0f);
		b.tint = leg;
		b.rod({ 0.0f, 0.0f, broken ? -4.0f : -7.0f }, { 0.0f, 0.0f, 9.6f }, 0.24f, 6);
		const float r[5] = { 0.75f, 2.6f, 4.4f, 6.1f, 7.6f }, z[5] = { 9.8f, 9.35f, 8.85f, 8.35f, 7.85f };
		for (int k = 0; k < 4; ++k)
		{
			b.tint = shade(weave, k & 1 ? 0.78f : 1.12f);
			b.loft({ flat(corners(r[k + 1], 7, 12.0f), z[k + 1]), flat(corners(r[k], 7, 12.0f), z[k]) }, false, false);
		}
		b.tint = shade(weave, 0.5f);
		Ring under = flat(corners(7.6f, 7, 12.0f), 7.75f);
		b.loft({ under, flat(corners(7.6f, 7, 12.0f), 7.86f) }, false, false);
		++b.shape;
		b.face(Ring(under.rbegin(), under.rend()));
		b.tint = { 0.62f, 0.50f, 0.37f, 0.9f };
		for (P2 p : corners(1.0f, 7, 12.0f))
			bar(b, { p.x * 0.7f, p.y * 0.7f, 9.85f }, { p.x * 7.6f, p.y * 7.6f, 7.92f }, 0.14f);
		b.tint = { 0.22f, 0.055f, 0.045f, 0.8f };
		b.turned({ 0.0f, 0.0f, 9.7f }, { 0.0f, 0.0f, 10.0f }, { { 0.0f, 0.8f }, { 1.0f, 0.5f } }, 7);
	}
	b.tint = leg;
	for (float x : { -2.3f, 2.3f })
		for (float y : { -2.3f, 2.3f })
			b.turned({ x * 1.18f, y * 1.18f, g }, { x, y, 4.0f }, { { 0.0f, 0.13f }, { 1.0f, 0.34f } }, 5);
	b.tint = { 0.70f, 0.68f, 0.63f, 0.8f };
	b.loft({ rectAt(-3.55f, 3.55f, -3.55f, 3.55f, 3.0f), rectAt(-3.3f, 3.3f, -3.3f, 3.3f, 4.95f), rectAt(-3.2f, 3.2f, -3.2f, 3.2f, 5.05f) }, false, true);
	for (int i = 0; i < 4; ++i) // four places laid
	{
		Aside aside(b);
		b.aim({ 0.0f, 0.0f, 5.05f }, 0.0f, 90.0f * static_cast<float>(i));
		b.tint = { 0.23f, 0.12f, 0.085f, 0.8f };
		b.plaque({ 2.1f, 0.0f, 0.0f }, kOnTop, kLeft, 1.7f, 2.4f, 0.05f);
		b.tint = kSignWhite;
		b.turned({ 2.1f, 0.0f, 0.02f }, { 2.1f, 0.0f, 0.17f }, { { 0.0f, 0.5f }, { 1.0f, 0.7f }, { 0.6f, 0.45f } }, 7);
	}
	for (float s : { -1.0f, 1.0f })
	{
		const bool falls = broken && s > 0.0f;
		const Loose seat(b, falls ? V3{ s * 5.8f, 1.0f, 0.5f } : V3{ s * 5.0f, 0.0f, 0.0f }, falls ? -62.0f : 0.0f, falls ? 30.0f : 0.0f);
		b.tint = shade(leg, 0.8f);
		for (float x : { -1.2f, 1.2f })
			for (float y : { -1.3f, 1.3f })
				b.rod({ x, y, g }, { x, y, 2.7f }, 0.15f, 4);
		b.tint = chair;
		b.box(-1.5f, 1.5f, -1.6f, 1.6f, 2.6f, 3.0f, 0.1f);
		b.tint = shade(chair, 1.25f);
		b.block({ { { s * 1.3f, -1.5f, 3.0f }, { s * 1.55f, -1.5f, 3.0f }, { s * 1.55f, 1.5f, 3.0f }, { s * 1.3f, 1.5f, 3.0f } }, { { s * 1.75f, -1.6f, 6.6f }, { s * 2.0f, -1.6f, 6.6f }, { s * 2.0f, 1.6f, 6.6f }, { s * 1.75f, 1.6f, 6.6f } } });
		b.tint = shade(chair, 0.55f);
		for (int k = 0; k < 3; ++k)
		{
			const float z = 3.7f + 1.0f * static_cast<float>(k), x = s * (1.55f + 0.125f * (z - 3.0f));
			b.box(std::min(x, x + s * 0.1f), std::max(x, x + s * 0.1f), -1.4f, 1.4f, z, z + 0.25f);
		}
	}
}
}

namespace
{
// ---- fountains and pavilions --------------------------------------------------------------------

const Tint kCarved = { 0.50f, 0.44f, 0.36f, 0.85f, 0.0f, Plaster }, kTurquoise = { 0.05f, 0.47f, 0.50f, 0.10f }, kStaleWater = { 0.13f, 0.18f, 0.20f, 0.12f }, kFoam = { 0.58f, 0.80f, 0.80f, 0.5f };

// Water that falls over the edge of a bowl, in streams; it is gone when the fountain is hit.
void falls(Builder &b, float r, float z1, float z0, int n)
{
	when(b, !hit(b), [&] {
		const bool loose = b.loose;
		b.loose = true;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * (static_cast<float>(i) + 0.3f * chance(n, i)) / static_cast<float>(n);
			const V3 out = { std::cos(a), std::sin(a), 0.0f }, side = { -out.y, out.x, 0.0f };
			const float w = 0.25f + 0.3f * chance(n + 1, i);
			b.tint = i % 3 == 0 ? kFoam : Tint{ 0.28f, 0.66f, 0.68f, 0.2f };
			const V3 p = out * r + kUp * z1, q = out * (r + 0.9f) + kUp * (z1 - (z1 - z0) * 0.25f), s = out * (r + 1.2f) + kUp * z0;
			film(b, { q - side * w, q + side * w, p + side * w, p - side * w });
			film(b, { s - side * (w * 0.8f), s + side * (w * 0.8f), q + side * w, q - side * w });
			b.tint = kFoam;
			b.turned(s, s + kUp * 0.5f, { { 0.0f, 0.75f }, { 1.0f, 0.15f } }, 5, false);
		}
		b.loose = loose;
	});
}
void pool(Builder &b, const Line &edge, float z)
{
	for (bool still : { true, false })
	{
		b.tint = still ? kStaleWater : kTurquoise;
		when(b, still == hit(b), [&] { ++b.shape; b.face(flat(edge, z)); });
	}
}
void rosettes(Builder &b, const Line &plan, float z0, float z1, float out0, float out1, Tint t, int each)
{
	b.tint = t;
	for (size_t i = 0; i < plan.size(); ++i)
	{
		const P2 p = plan[i], q = plan[(i + 1) % plan.size()];
		const V3 d = unit(V3{ q.x - p.x, q.y - p.y, 0.0f }), out = unit(cross(d, kUp));
		const float l = std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y)), h = z1 - z0;
		const V3 up = unit(kUp * h + out * (out1 - out0));
		for (int k = 0; k < each; ++k)
		{
			const float s = l / static_cast<float>(each);
			const V3 m = V3{ p.x, p.y, (z0 + z1) * 0.5f } + d * (s * (static_cast<float>(k) + 0.5f)) + out * ((out0 + out1) * 0.5f);
			b.plaque(m, d, up, { { -s * 0.38f, 0.0f }, { 0.0f, -h * 0.38f }, { s * 0.38f, 0.0f }, { 0.0f, h * 0.38f } }, 0.18f);
		}
	}
}
void fountainRound(Builder &b)
{
	prop(b, 0.13f);
	b.gives(5.0f, 5.0f, 5.0f);
	const int n = 12;
	auto ring = [&](float r, float z) { return flat(around(0.0f, 0.0f, r, n), z); };
	b.tint = shade(kCarved, 0.75f);
	b.loft({ ring(8.6f, 0.0f), ring(8.9f, 0.9f), ring(8.3f, 1.4f), ring(10.6f, 3.9f), ring(11.2f, 4.1f) }, false, false);
	b.tint = kCarved;
	b.loft({ ring(11.2f, 4.1f), ring(11.6f, 7.0f), ring(11.85f, 7.1f), ring(11.85f, 8.0f), ring(10.7f, 8.0f), ring(10.7f, 6.2f) }, false, false);
	rosettes(b, around(0.0f, 0.0f, 11.4f, n), 4.5f, 6.8f, -0.12f, 0.12f, shade(kCarved, 1.3f), 1);
	pool(b, around(0.0f, 0.0f, 10.7f, n), 7.3f);
	const bool broken = hit(b);
	b.tint = shade(kCarved, 0.8f);
	b.loft({ flat(around(0.0f, 0.0f, 3.3f, 6), 6.0f), flat(around(0.0f, 0.0f, 3.1f, 6), 8.0f), flat(around(0.0f, 0.0f, 2.5f, 6), 8.4f), flat(around(0.0f, 0.0f, 2.4f, 6), 12.2f) }, false, true);
	rosettes(b, around(0.0f, 0.0f, 2.45f, 6), 8.6f, 11.8f, 0.0f, 0.0f, kCarved, 1);
	{
		const Loose bowl(b, broken ? V3{ -0.8f, 0.6f, 11.4f } : V3{ 0.0f, 0.0f, 12.0f }, broken ? 13.0f : 0.0f, 0.0f, broken ? -16.0f : 0.0f);
		b.tint = kCarved;
		b.loft({ flat(around(0.0f, 0.0f, 2.4f, 8), 0.0f), flat(around(0.0f, 0.0f, 4.3f, 8), 1.9f), flat(around(0.0f, 0.0f, 4.8f, 8), 2.2f), flat(around(0.0f, 0.0f, 4.8f, 8), 3.1f), flat(around(0.0f, 0.0f, 4.1f, 8), 3.1f), flat(around(0.0f, 0.0f, 4.0f, 8), 2.4f) }, true, false);
		pool(b, around(0.0f, 0.0f, 4.05f, 8), 2.8f);
		b.tint = shade(kCarved, 1.15f);
		b.turned({ 0.0f, 0.0f, 2.2f }, { 0.0f, 0.0f, 3.65f }, { { 0.0f, 0.9f }, { 0.4f, 0.55f }, { 0.6f, 0.75f }, { 1.0f, 0.2f } }, 6);
	}
	falls(b, 4.8f, 15.0f, 7.4f, 14);
}
void fountainTiers(Builder &b)
{
	prop(b, 0.13f);
	b.gives(6.0f, 5.0f, 6.0f);
	const bool broken = hit(b);
	const Line wide = corners(18.5f, 6, 0.0f), low = corners(13.6f, 6, 0.0f);
	b.tint = shade(kCarved, 0.75f);
	b.loft({ flat(grown(low, 0.25f), 0.0f), flat(grown(low, 0.25f), 0.9f), flat(low, 1.1f), flat(corners(17.4f, 6, 0.0f), 6.2f) }, false, false);
	rosettes(b, corners(15.5f, 6, 0.0f), 1.4f, 5.8f, -1.55f, 1.55f, kCarved, 3);
	b.tint = shade(kCarved, 1.1f);
	b.loft({ flat(corners(17.4f, 6, 0.0f), 6.1f), flat(wide, 6.5f), flat(wide, 7.7f), flat(corners(17.1f, 6, 0.0f), 7.7f), flat(corners(17.1f, 6, 0.0f), 6.0f) }, false, false);
	pool(b, corners(17.1f, 6, 0.0f), 7.0f);
	auto tier = [&](V3 at, float r, float h, float bowl, float up, float left, float roll) {
		const Loose stands(b, at, up, left, roll);
		b.tint = shade(kCarved, 0.8f);
		b.loft({ flat(corners(r * 1.3f, 6, 0.0f), 0.0f), flat(corners(r * 1.2f, 6, 0.0f), h * 0.12f), flat(corners(r, 6, 0.0f), h * 0.18f), flat(corners(r * 0.95f, 6, 0.0f), h * 0.8f), flat(corners(bowl * 0.92f, 6, 0.0f), h * 0.98f) }, true, false);
		rosettes(b, corners(r, 6, 0.0f), h * 0.2f, h * 0.76f, 0.0f, 0.0f, kCarved, 1);
		b.tint = shade(kCarved, 1.1f);
		b.loft({ flat(corners(bowl * 0.92f, 6, 0.0f), h * 0.97f), flat(corners(bowl, 6, 0.0f), h), flat(corners(bowl, 6, 0.0f), h + 1.1f), flat(corners(bowl * 0.9f, 6, 0.0f), h + 1.1f), flat(corners(bowl * 0.9f, 6, 0.0f), h + 0.3f) }, false, false);
		pool(b, corners(bowl * 0.9f, 6, 0.0f), h + 0.75f);
	};
	tier({ 0.0f, 0.0f, 6.4f }, 3.1f, 7.6f, 10.1f, 0.0f, 0.0f, broken ? 4.0f : 0.0f);
	tier(broken ? V3{ 2.4f, 1.6f, 14.0f } : V3{ 0.0f, 0.0f, 14.4f }, 2.4f, 7.2f, 5.4f, broken ? 26.0f : 0.0f, broken ? 20.0f : 0.0f, broken ? 21.0f : 0.0f);
	b.tint = kFoam;
	when(b, !broken, [&] { b.turned({ 0.0f, 0.0f, 22.3f }, { 0.0f, 0.0f, 24.3f }, { { 0.0f, 1.6f }, { 0.4f, 0.8f }, { 1.0f, 0.2f } }, 6, false); });
	falls(b, 5.0f, 22.6f, 15.2f, 12);
	falls(b, 9.4f, 15.0f, 7.1f, 18);
}
// A roof of shingles on rafters, each side by itself: what was hit has lost some of them.
void shingleRoof(Builder &b, const Line &eave, const Line &top, float z0, float z1, Tint tiles, Tint rib, float r, unsigned lost)
{
	const size_t n = eave.size();
	auto at = [&](size_t i, float t, float off) { const P2 p = eave[i % n], q = top[i % n]; return V3{ p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, z0 + (z1 - z0) * t + off }; };
	for (size_t i = 0; i < n; ++i)
	{
		const float at_[4] = { 0.0f, 0.30f, 0.62f, 1.0f };
		for (int k = 0; k < 3; ++k) // the courses lap over each other
		{
			const bool gone = hit(b) && ((lost >> i) & 1u) && k > (i & 1u ? 0 : -1);
			b.tint = shade(tiles, 0.92f + 0.16f * chance(static_cast<int>(i), k));
			when(b, !gone, [&] {
				film(b, { at(i, at_[k], 0.34f), at(i + 1, at_[k], 0.34f), at(i + 1, at_[k + 1], 0.06f), at(i, at_[k + 1], 0.06f) });
				b.tint = shade(tiles, 0.6f);
				++b.shape;
				b.face({ at(i, at_[k], 0.0f), at(i + 1, at_[k], 0.0f), at(i + 1, at_[k], 0.34f), at(i, at_[k], 0.34f) });
			});
		}
		b.tint = rib;
		b.rod(at(i, 0.0f, 0.2f), at(i, 1.0f, 0.2f), r, 5);
		b.tint = shade(rib, 0.8f);
		strut(b, at(i, 0.0f, -0.2f), at(i + 1, 0.0f, -0.2f), r * 0.8f, r * 1.4f);
	}
}
void gazeboWhite(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint white = { 0.66f, 0.65f, 0.64f, 0.65f, 0.0f, Plaster };
	const Line at = corners(8.9f, 6, 0.0f);
	b.gives(3.0f, 3.0f, 6.0f);
	b.tint = shade(white, 0.85f);
	b.plate(corners(9.7f, 6, 0.0f), 0.0f, 1.0f, 0.15f);
	b.tint = shade(white, 1.05f);
	b.plate(corners(9.4f, 6, 0.0f), 0.95f, 1.3f, 0.1f);
	for (size_t i = 0; i < 6u; ++i)
	{
		const P2 q = at[(i + 1u) % 6u];
		const V3 p0 = { at[i].x, at[i].y, 0.0f }, p1 = { q.x, q.y, 0.0f }, d = unit(p1 - p0);
		const float w = std::sqrt(dot(p1 - p0, p1 - p0));
		b.tint = white;
		{
			Aside aside(b);
			b.aim(p0, 0.0f, 60.0f * static_cast<float>(i));
			b.box(-0.62f, 0.62f, -0.62f, 0.62f, 1.2f, 14.6f, 0.1f);
		}
		strut(b, p0 + kUp * 14.0f, p1 + kUp * 14.0f, 0.5f, 1.2f);
		strut(b, p0 + kUp * 12.6f, p1 + kUp * 12.6f, 0.3f, 0.3f);
		for (int k = 1; k < 7; ++k) // lace of wood under the eaves
			bar(b, p0 + d * (w * static_cast<float>(k) / 7.0f) + kUp * 12.6f, p0 + d * (w * static_cast<float>(k) / 7.0f) + kUp * 13.5f, 0.13f);
		for (const auto &[e, s] : { std::pair<V3, float>{ p0, 1.0f }, { p1, -1.0f } })
		{
			strut(b, e + d * (s * 0.5f) + kUp * 10.4f, e + d * (s * 2.4f) + kUp * 12.6f, 0.3f, 0.45f);
			bar(b, e + d * (s * 1.4f) + kUp * 11.5f, e + d * (s * 1.4f) + kUp * 12.6f, 0.13f);
		}
		if (i == 4u)
			continue; // where one goes in
		strut(b, p0 + kUp * 6.2f, p1 + kUp * 6.2f, 0.7f, 0.5f);
		strut(b, p0 + kUp * 1.9f, p1 + kUp * 1.9f, 0.5f, 0.45f);
		for (int k = 1; k < 7; ++k)
		{
			const V3 m = p0 + d * (w * static_cast<float>(k) / 7.0f);
			when(b, !(broken && (k + static_cast<int>(i)) % 3 == 0), [&] { b.turned(m + kUp * 2.0f, m + kUp * 6.0f, { { 0.0f, 0.24f }, { 0.32f, 0.46f }, { 0.68f, 0.19f }, { 1.0f, 0.34f } }, 4, false); });
		}
	}
	shingleRoof(b, corners(10.5f, 6, 0.0f), Line(6, P2{ 0.0f, 0.0f }), 14.7f, 18.7f, { 0.50f, 0.17f, 0.06f, 0.8f, 0.0f, Tiles }, { 0.42f, 0.15f, 0.06f, 0.8f, 0.0f, Wood }, 0.36f, 0x1Bu);
	b.tint = { 0.42f, 0.15f, 0.06f, 0.8f };
	b.turned({ 0.0f, 0.0f, 18.4f }, { 0.0f, 0.0f, 19.3f }, { { 0.0f, 0.75f }, { 0.4f, 0.4f }, { 1.0f, 0.0f } }, 6, false);
}
void pavilionLattice(Builder &b)
{
	prop(b, 0.13f);
	const bool broken = hit(b);
	const Tint white = { 0.64f, 0.59f, 0.50f, 0.7f, 0.0f, Plaster }, shingle = { 0.20f, 0.165f, 0.165f, 0.85f, 0.0f, Tiles }, rib = { 0.27f, 0.225f, 0.22f, 0.8f, 0.0f, Wood };
	const Line at = corners(14.2f, 6, 0.0f);
	b.gives(5.0f, 3.0f, 8.0f);
	b.tint = shade(white, 0.75f);
	b.plate(corners(14.9f, 6, 0.0f), 0.0f, 1.8f, 0.15f);
	b.tint = shade(white, 1.05f);
	b.plate(corners(14.5f, 6, 0.0f), 1.75f, 2.2f, 0.1f);
	b.tint = wood(0.48f, 0.36f, 0.26f); // steps
	b.box(-3.6f, 3.6f, -14.4f, -12.5f, 0.0f, 1.45f, 0.1f);
	b.box(-3.6f, 3.6f, -15.7f, -14.2f, 0.0f, 0.75f, 0.1f);
	for (size_t i = 0; i < 6u; ++i)
	{
		const P2 q = at[(i + 1u) % 6u];
		const V3 p0 = { at[i].x, at[i].y, 0.0f }, p1 = { q.x, q.y, 0.0f }, d = unit(p1 - p0), out = unit(cross(d, kUp));
		const float w = std::sqrt(dot(p1 - p0, p1 - p0));
		b.tint = white;
		{
			Aside aside(b);
			b.aim(p0, 0.0f, 60.0f * static_cast<float>(i));
			b.box(-0.75f, 0.75f, -0.75f, 0.75f, 2.0f, 15.6f, 0.12f);
		}
		strut(b, p0 + kUp * 14.7f, p1 + kUp * 14.7f, 0.8f, 1.7f);
		for (const auto &[e, s] : { std::pair<V3, float>{ p0, 1.0f }, { p1, -1.0f } })
			strut(b, e + d * (s * 0.6f) + kUp * 11.6f, e + d * (s * 2.9f) + kUp * 14.0f, 0.35f, 0.5f);
		if (i == 4u) // the steps lead in here
			continue;
		strut(b, p0 + kUp * 7.7f, p1 + kUp * 7.7f, 0.9f, 0.6f);
		strut(b, p0 + kUp * 2.8f, p1 + kUp * 2.8f, 0.7f, 0.6f);
		for (int k = 0; k < 8; ++k) // the lattice
		{
			const float u = 0.7f + (w - 1.4f) * static_cast<float>(k) / 8.0f, v = 0.7f + (w - 1.4f) * static_cast<float>(k + 1) / 8.0f;
			const bool gone = broken && (k * 5 + static_cast<int>(i) * 3) % 7 < 2;
			when(b, !gone, [&] {
				bar(b, p0 + d * u + kUp * 3.0f, p0 + d * v + kUp * 7.5f, 0.17f);
				bar(b, p0 + d * v + kUp * 3.0f + out * 0.12f, p0 + d * u + kUp * 7.5f + out * 0.12f, 0.17f);
			});
		}
	}
	shingleRoof(b, corners(15.6f, 6, 0.0f), corners(3.0f, 6, 0.0f), 15.5f, 20.4f, shingle, rib, 0.42f, 0x15u);
	const Loose cupola(b, broken ? V3{ 3.6f, 1.0f, 18.6f } : V3{ 0.0f, 0.0f, 20.0f }, broken ? -24.0f : 0.0f, broken ? 20.0f : 0.0f, broken ? 16.0f : 0.0f);
	b.tint = white;
	b.loft({ flat(corners(3.0f, 6, 0.0f), 0.0f), flat(corners(3.0f, 6, 0.0f), 4.0f) }, false, false);
	for (int i = 0; i < 6; ++i)
	{
		const float a = (30.0f + 60.0f * static_cast<float>(i)) * 0.0174533f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		b.tint = shade(rib, 0.45f);
		b.plaque(out * 2.6f + kUp * 2.1f, unit(cross(kUp, out)), kUp, { { -0.75f, -0.9f }, { 0.75f, -0.9f }, { 0.75f, 0.5f }, { 0.4f, 1.05f }, { -0.4f, 1.05f }, { -0.75f, 0.5f } }, 0.05f);
	}
	b.tint = shingle;
	b.loft({ flat(corners(3.75f, 6, 0.0f), 3.8f), flat(corners(3.8f, 6, 0.0f), 4.1f), flat(corners(1.9f, 6, 0.0f), 5.4f), flat(corners(0.3f, 6, 0.0f), 6.7f) }, true, true);
	b.tint = rib;
	b.turned({ 0.0f, 0.0f, 6.5f }, { 0.0f, 0.0f, 7.3f }, { { 0.0f, 0.4f }, { 0.5f, 0.35f }, { 1.0f, 0.0f } }, 6);
}

// ---- small things of parks and yards ------------------------------------------------------------

void firePit(Builder &b)
{
	prop(b, 0.14f);
	const bool broken = hit(b);
	const Tint stone = { 0.30f, 0.29f, 0.32f, 0.85f, 0.0f, Plaster };
	b.tint = { 0.075f, 0.06f, 0.055f, 1.0f, 0.0f, Earth };
	b.plate(rect(-4.2f, 4.2f, -4.2f, 4.2f), 0.0f, 0.35f);
	for (int i = 0; i < 4; ++i) // a kerb of dressed stones
	{
		Aside aside(b);
		b.aim({}, 0.0f, 90.0f * static_cast<float>(i));
		for (int k = 0; k < 4; ++k)
		{
			const bool out = broken && (i * 4 + k) % 7 == 3;
			b.tint = shade(stone, 0.85f + 0.35f * chance(i, k));
			const float y0 = -5.0f + 2.25f * static_cast<float>(k);
			b.box(3.95f + (out ? 0.35f : 0.0f), 4.98f + (out ? 0.35f : 0.0f), y0 + 0.03f, y0 + 2.2f, 0.0f, 1.95f + 0.15f * chance(i + 5, k) - (out ? 0.5f : 0.0f), 0.12f);
		}
	}
	const Tint char_ = { 0.24f, 0.10f, 0.055f, 0.95f, 0.0f, Wood };
	struct Log { V3 from, to; float r; };
	const Log logs[4] = { { { -2.9f, -1.9f, 0.6f }, { 2.6f, 1.6f, 1.3f }, 0.58f }, { { 2.6f, -2.2f, 0.55f }, { -1.9f, 2.3f, 1.7f }, 0.62f }, { { 0.2f, 2.9f, 0.6f }, { -0.3f, -2.4f, 1.5f }, 0.5f }, { { -3.0f, 1.4f, 0.5f }, { 1.2f, 0.4f, 1.6f }, 0.45f } };
	for (const Log &l : logs)
	{
		b.tint = char_;
		b.rod(l.from, l.to, l.r, 7);
		b.tint = { 0.78f, 0.17f, 0.03f, 0.9f };
		const V3 d = l.to - l.from;
		for (const auto &[t, u] : { std::pair<float, float>{ 0.26f, 0.56f }, { 0.64f, 0.84f } })
			b.turned(l.from + d * t, l.from + d * u, { { 0.0f, l.r * 0.96f }, { 0.5f, l.r * 1.03f }, { 1.0f, l.r * 0.96f } }, 7, false);
	}
	Aside aside(b);
	b.on("EMBERS", "BOX01", nullptr, Light); // they glow where they touch
	b.loose = true;
	for (const Log &l : logs)
	{
		b.tint = { 0.95f, 0.26f, 0.05f, 0.9f, 0.0f, Glow };
		const V3 d = l.to - l.from;
		b.turned(l.from + d * 0.30f, l.from + d * 0.52f, { { 0.0f, l.r * 0.98f }, { 0.5f, l.r * 1.05f }, { 1.0f, l.r * 0.98f } }, 7, false);
		b.tint = { 1.0f, 0.55f, 0.14f, 0.9f, 0.0f, Glow };
		b.turned(l.from + d * 0.62f, l.from + d * 0.74f, { { 0.0f, l.r * 0.98f }, { 0.5f, l.r * 1.05f }, { 1.0f, l.r * 0.98f } }, 7, false);
	}
	b.loose = false;
}
void hedge(Builder &b)
{
	prop(b, 0.16f);
	const Tint leaf_ = { 0.055f, 0.15f, 0.045f, 0.95f, 0.0f, Earth };
	b.tint = leaf_;
	b.block({ rectAt(-8.1f, 8.1f, -2.5f, 2.5f, 0.2f), rectAt(-8.3f, 8.3f, -2.7f, 2.7f, 1.0f), rectAt(-8.3f, 8.3f, -2.7f, 2.7f, 6.3f), rectAt(-8.0f, 8.0f, -2.4f, 2.4f, 6.9f) });
	static const Tint green[3] = { { 0.085f, 0.22f, 0.055f, 0.9f }, { 0.05f, 0.14f, 0.04f, 0.95f }, { 0.13f, 0.28f, 0.075f, 0.9f } };
	auto tufts = [&](V3 corner, V3 right, V3 up, int across, int rows, float w, float h, int seed) {
		const V3 out = unit(cross(right, up));
		for (int j = 0; j < rows; ++j)
			for (int i = 0; i < across; ++i)
			{
				const float u = w * (static_cast<float>(i) + 0.15f + 0.7f * chance(seed, i * 7 + j)) / static_cast<float>(across), v = h * (static_cast<float>(j) + 0.15f + 0.7f * chance(seed + 1, i + j * 5)) / static_cast<float>(rows);
				const V3 o = corner + right * u + up * v;
				const float s = 0.42f + 0.25f * chance(seed + 2, i * 3 + j), a = 6.28f * chance(seed + 3, i + j * 9);
				b.tint = green[static_cast<size_t>(2.99f * chance(seed + 4, i * 5 + j * 3))];
				const V3 x = right * std::cos(a) + up * std::sin(a), y = right * -std::sin(a) + up * std::cos(a), tip = o + out * 0.32f;
				++b.shape;
				b.face({ o - x * s - y * (s * 0.6f), o + x * s - y * (s * 0.6f), tip });
				b.face({ o + x * s - y * (s * 0.6f), o + y * s, tip });
				b.face({ o + y * s, o - x * s - y * (s * 0.6f), tip });
			}
	};
	tufts({ 8.3f, 2.7f, 0.4f }, kAft, kUp, 14, 5, 16.6f, 6.3f, 1);
	tufts({ -8.3f, -2.7f, 0.4f }, kFore, kUp, 14, 5, 16.6f, 6.3f, 7);
	tufts({ 8.3f, -2.7f, 0.4f }, kLeft, kUp, 5, 5, 5.4f, 6.3f, 13);
	tufts({ -8.3f, 2.7f, 0.4f }, kRight, kUp, 5, 5, 5.4f, 6.3f, 19);
	tufts({ -8.0f, -2.4f, 6.9f }, kFore, kLeft, 14, 5, 16.0f, 4.8f, 25);
}
void lumber(Builder &b)
{
	prop(b, 0.15f);
	b.tint = wood(0.40f, 0.29f, 0.17f);
	for (float x : { -5.2f, 0.0f, 5.2f })
		b.box(x - 0.4f, x + 0.4f, -3.2f, 3.5f, 0.0f, 0.5f);
	for (int k = 0; k < 3; ++k)
		for (int i = 0; i < 4; ++i)
		{
			const float y = -3.3f + 1.74f * static_cast<float>(i), z = 0.5f + 0.83f * static_cast<float>(k), off = 0.35f * (chance(k, i) - 0.5f);
			b.tint = shade(wood(0.74f, 0.57f, 0.34f), 0.86f + 0.28f * chance(k + 8, i));
			b.box(-7.4f + off, 7.4f + off, y, y + 1.7f, z, z + 0.8f, 0.06f);
		}
	b.tint = kGunmetal; // held together by straps
	for (float x : { -3.6f, 3.6f })
		for (V3 p : { V3{ x, -3.36f, 0.5f }, V3{ x, 3.7f, 0.5f } })
			bar(b, p, p + kUp * 2.5f, 0.1f);
	for (float x : { -3.6f, 3.6f })
		bar(b, { x, -3.36f, 3.0f }, { x, 3.7f, 3.0f }, 0.1f);
	for (float s : { -1.0f, 1.0f })
		for (int i = 0; i < 3; ++i) // tags of the mill
		{
			const V3 right = s > 0.0f ? kOnLeft : kFore, at = { 5.8f - 2.3f * static_cast<float>(i), s > 0.0f ? 3.68f : -3.32f, 1.5f + 0.35f * static_cast<float>(i & 1) };
			b.tint = { 0.72f, 0.71f, 0.62f, 0.8f };
			b.plaque(at, unit(right + kUp * 0.15f), unit(kUp - right * 0.15f), 1.25f, 1.7f, 0.1f);
			b.tint = { 0.09f, 0.17f, 0.42f, 0.7f };
			b.plaque(at + unit(cross(right, kUp)) * 0.1f + kUp * 0.3f, right, kUp, disc(0.42f, 6), 0.04f);
			b.tint = { 0.66f, 0.46f, 0.08f, 0.7f };
			b.plaque(at + unit(cross(right, kUp)) * 0.1f - kUp * 0.45f, right, kUp, 0.8f, 0.3f, 0.04f);
		}
}
void manhole(Builder &b)
{
	prop(b, 0.16f);
	const Tint iron = { 0.27f, 0.215f, 0.185f, 0.6f, 0.2f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f };
	auto ring = [&](float r, float z) { return flat(around(0.0f, 0.0f, r, 20), z); };
	b.tint = shade(iron, 0.55f);
	b.loft({ ring(3.02f, 0.0f), ring(2.95f, 0.36f), ring(2.62f, 0.40f), ring(2.58f, 0.30f) }, false, true);
	b.tint = shade(iron, 1.25f);
	for (float r : { 2.35f, 1.35f })
		b.loft({ ring(r, 0.29f), ring(r - 0.06f, 0.42f), ring(r - 0.34f, 0.42f), ring(r - 0.40f, 0.29f) }, false, false);
	b.tint = shade(iron, 1.7f);
	for (int i = 0; i < 12; ++i)
	{
		const float a = 0.5235988f * static_cast<float>(i);
		b.plaque(V3{ 1.66f * std::cos(a), 1.66f * std::sin(a), 0.29f }, { std::cos(a), std::sin(a), 0.0f }, { -std::sin(a), std::cos(a), 0.0f }, 0.5f, 0.32f, 0.12f);
		if (i & 1)
			b.plaque(V3{ 0.62f * std::cos(a), 0.62f * std::sin(a), 0.29f }, { std::cos(a), std::sin(a), 0.0f }, { -std::sin(a), std::cos(a), 0.0f }, 0.5f, 0.2f, 0.12f);
	}
	b.tint = kBore;
	for (float s : { -1.0f, 1.0f })
		b.plaque({ s * 2.45f, 0.0f, 0.36f }, kOnTop, kLeft, 0.2f, 0.7f, 0.08f);
}
void planterRound(Builder &b)
{
	prop(b, 0.14f);
	const Tint cream = { 0.62f, 0.61f, 0.50f, 0.8f, 0.0f, Plaster };
	auto ring = [&](float r, float z) { return flat(around(0.0f, 0.0f, r, 8), z); };
	b.tint = cream;
	b.loft({ ring(7.9f, 0.0f), ring(8.0f, 1.9f), ring(8.45f, 2.1f), ring(8.45f, 2.7f), ring(8.35f, 2.8f), ring(6.5f, 2.8f), ring(6.4f, 1.9f) }, false, false);
	b.tint = shade(cream, 0.6f); // joints of the kerb
	for (P2 p : corners(8.75f, 8, 22.5f))
		b.box(p.x * 0.97f - 0.08f, p.x * 0.97f + 0.08f, p.y * 0.97f - 0.08f, p.y * 0.97f + 0.08f, 0.2f, 2.7f);
	b.tint = { 0.25f, 0.235f, 0.11f, 1.0f, 0.0f, Earth };
	b.loft({ ring(6.45f, 2.0f), ring(4.2f, 2.5f), ring(1.2f, 2.65f) }, false, true);
	for (int i = 0; i < 34; ++i) // grass and herbs
	{
		const float a = 2.4f * static_cast<float>(i), r = 1.0f * std::sqrt(static_cast<float>(i)) * 0.98f, s = 0.55f + 0.4f * chance(2, i);
		const V3 o = { r * std::cos(a), r * std::sin(a), 2.62f - 0.09f * r };
		b.tint = i % 4 == 0 ? plain(0.36f, 0.42f, 0.16f, 0.9f) : i % 4 == 1 ? plain(0.17f, 0.30f, 0.09f, 0.9f) : plain(0.24f, 0.34f, 0.12f, 0.9f);
		b.turned(o - kUp * 0.1f, o + V3{ 0.3f * std::cos(a * 3.0f), 0.3f * std::sin(a * 3.0f), 0.35f + 0.45f * chance(3, i) }, { { 0.0f, s }, { 1.0f, 0.0f } }, 5, false);
	}
}
void smokestack(Builder &b)
{
	prop(b, 0.10f);
	const Tint brick = { 0.52f, 0.49f, 0.45f, 0.9f, 0.0f, Brick, 0.33f, 0.31f, 0.29f }, red = { 0.34f, 0.105f, 0.095f, 0.85f, 0.0f, Brick, 0.22f, 0.075f, 0.07f };
	b.gives(2.0f, 1.0f, 3.0f);
	const int n = 14, courses = 9;
	const float h = 71.0f;
	auto r = [&](float z) { return 4.25f - 1.35f * z / 83.0f; };
	b.tint = kFooting;
	b.turned({}, { 0.0f, 0.0f, 1.2f }, { { 0.0f, 4.4f }, { 1.0f, 4.4f } }, n);
	for (int i = 0; i < courses; ++i)
	{
		const float z0 = 1.0f + (h - 1.0f) * static_cast<float>(i) / courses, z1 = 1.0f + (h - 1.0f) * static_cast<float>(i + 1) / courses;
		b.tint = shade(brick, 0.86f + 0.24f * chance(1, i) + (i > 1 ? 0.12f : 0.0f));
		b.turned({ 0.0f, 0.0f, z0 }, { 0.0f, 0.0f, z1 }, { { 0.0f, r(z0) }, { 1.0f, r(z1) } }, n, false);
		b.tint = kGunmetal; // iron hoops
		b.turned({ 0.0f, 0.0f, z1 - 0.35f }, { 0.0f, 0.0f, z1 + 0.35f }, { { 0.0f, r(z1) + 0.02f }, { 0.1f, r(z1) + 0.16f }, { 0.9f, r(z1) + 0.16f }, { 1.0f, r(z1) + 0.02f } }, n, false);
	}
	b.tint = red;
	b.turned({ 0.0f, 0.0f, h }, { 0.0f, 0.0f, 83.2f }, { { 0.0f, r(h) + 0.05f }, { 0.78f, r(80.0f) + 0.05f }, { 0.80f, r(80.0f) + 0.45f }, { 1.0f, r(83.0f) + 0.45f }, { 1.0f, 2.35f }, { 0.55f, 2.3f } }, n, false);
	b.tint = kBore;
	b.turned({ 0.0f, 0.0f, 78.0f }, { 0.0f, 0.0f, 78.2f }, { { 0.0f, 2.4f }, { 1.0f, 2.4f } }, n);
	const Tint iron = { 0.16f, 0.13f, 0.12f, 0.7f, 0.2f };
	b.tint = iron;
	for (float x : { -0.62f, 0.62f })
		for (int i = 0; i < 4; ++i)
			bar(b, { x, r(20.0f * static_cast<float>(i)) + 0.62f, 2.0f + 20.0f * static_cast<float>(i) }, { x, r(20.0f * static_cast<float>(i + 1)) + 0.62f, 2.0f + 20.0f * static_cast<float>(i + 1) }, 0.13f);
	for (int i = 0; i < 27; ++i)
	{
		const float z = 3.0f + 2.9f * static_cast<float>(i);
		bar(b, { -0.62f, r(z) + 0.62f, z }, { 0.62f, r(z) + 0.62f, z }, 0.12f);
	}
}
void transformer(Builder &b)
{
	prop(b, 0.13f);
	const Tint green = { 0.135f, 0.175f, 0.17f, 0.6f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f };
	b.gives(1.0f, 1.0f, 4.0f);
	b.tint = shade(green, 0.7f);
	b.box(-3.2f, 3.2f, -5.6f, 5.6f, 0.0f, 0.7f, 0.1f);
	b.tint = green;
	b.box(-2.9f, 0.9f, -5.3f, 5.3f, 0.6f, 10.6f, 0.15f);
	b.box(0.8f, 3.0f, -4.0f, 4.0f, 0.6f, 7.9f, 0.15f);
	b.tint = shade(green, 1.2f);
	b.plate(rect(-3.25f, 1.2f, -5.65f, 5.65f), 10.5f, 11.2f, 0.15f);
	b.tint = shade(green, 0.55f);
	repeat(b, { 0.0f, 0.0f, 0.75f }, 5);
	b.plaque({ 3.0f, 0.0f, 3.2f }, kOnFront, kUp, 5.6f, 0.32f, 0.03f);
	b.use(shade(green, 1.15f));
	for (float s : { -1.0f, 1.0f }) // two doors at the back, what they warn of
	{
		b.plaque({ -2.9f, s * 2.55f, 5.6f }, kOnBack, kUp, 4.85f, 9.0f, 0.16f, 0.05f);
		b.tint = kInk;
		b.plaque({ -3.06f, s * 0.6f, 5.4f }, kOnBack, kUp, 0.3f, 1.5f, 0.2f);
		b.tint = shade(green, 1.15f);
	}
	b.tint = kSignWhite;
	b.plaque({ -3.06f, 3.9f, 8.6f }, kOnBack, kUp, 1.3f, 1.5f, 0.05f);
	b.plaque({ -3.06f, -2.0f, 8.7f }, kOnBack, kUp, 1.9f, 1.4f, 0.05f);
	b.tint = { 0.60f, 0.08f, 0.06f, 0.6f };
	b.plaque({ -3.11f, -2.0f, 9.05f }, kOnBack, kUp, 1.9f, 0.6f, 0.04f);
	b.tint = kSignal;
	b.plaque({ -3.06f, 1.8f, 8.6f }, kOnBack, kUp, { { -0.95f, -0.75f }, { 0.95f, -0.75f }, { 0.0f, 0.95f } }, 0.05f);
	b.tint = kInk;
	b.plaque({ -3.11f, 1.8f, 8.5f }, kOnBack, kUp, { { -0.05f, -0.55f }, { 0.3f, 0.1f }, { 0.02f, 0.05f }, { 0.12f, 0.55f }, { -0.3f, -0.12f }, { 0.0f, -0.08f } }, 0.04f);
}
void oldTyres(Builder &b)
{
	prop(b, 0.15f);
	const Tint hub = { 0.36f, 0.14f, 0.09f, 0.85f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f };
	{
		const Loose one(b, { -0.2f, 0.1f, 0.8f }, 0.0f, 0.0f, 90.0f);
		b.tyre({}, 2.45f, 1.5f, 0, hub);
	}
	{
		const Loose two(b, { 0.1f, 0.4f, 2.35f }, 5.0f, 30.0f, 86.0f);
		b.tyre({}, 2.4f, 1.5f, 0, hub);
	}
	const Loose three(b, { 3.6f, 0.9f, 2.35f }, 0.0f, 78.0f, 18.0f);
	b.tyre({}, 2.45f, 1.5f, 0, hub);
}
// A dustbin of ribbed zinc. in: what is in it, or with a lid on.
void dustbin(Builder &b, float r, float h, bool lid, Tint zinc, bool lies)
{
	const bool broken = hit(b) && !lies;
	const Loose stands(b, lies ? V3{ 1.45f, 0.0f, r + 0.05f } : V3{}, lies ? 90.0f : broken ? 9.0f : 0.0f, 0.0f, broken ? 7.0f : 0.0f);
	const int n = 22;
	auto ring = [&](float k, float z, float ribs) { Ring q; for (int i = 0; i < n; ++i) { const float a = 6.2831853f * static_cast<float>(i) / n, s = r * k * ((i & 1) ? 1.0f - ribs : 1.0f); q.push_back({ s * std::cos(a), s * std::sin(a), z }); } return q; };
	b.tint = zinc;
	b.loft({ ring(0.86f, 0.0f, 0.0f), ring(0.87f, h * 0.04f, 0.07f), ring(0.90f, h * 0.45f, 0.07f), ring(0.95f, h * 0.94f, 0.07f) }, true, false);
	b.tint = shade(zinc, 1.15f);
	b.turned({ 0.0f, 0.0f, h * 0.6f }, { 0.0f, 0.0f, h }, { { 0.825f, r * 0.94f }, { 0.86f, r }, { 1.0f, r }, { 1.0f, r * 0.9f } }, 12, false);
	b.turned({ 0.0f, 0.0f, h * 0.48f }, { 0.0f, 0.0f, h * 0.53f }, { { 0.0f, r * 0.90f }, { 0.3f, r * 0.96f }, { 0.7f, r * 0.96f }, { 1.0f, r * 0.91f } }, 12, false);
	b.tint = shade(zinc, 0.35f);
	b.turned({ 0.0f, 0.0f, h * 0.6f }, { 0.0f, 0.0f, h }, { { 1.0f, r * 0.9f }, { 0.0f, r * 0.82f } }, 12, false);
	b.tint = kGunmetal;
	for (float s : { -1.0f, 1.0f }) // handles
		tube(b, { { s * r * 0.95f, -r * 0.25f, h * 0.76f }, { s * r * 1.08f, -r * 0.2f, h * 0.70f }, { s * r * 1.08f, r * 0.2f, h * 0.70f }, { s * r * 0.95f, r * 0.25f, h * 0.76f } }, r * 0.045f, 4);
	if (lid)
	{
		b.tint = shade(zinc, 1.1f);
		b.turned({ 0.0f, 0.0f, h * 0.99f }, { 0.0f, 0.0f, h * 1.10f }, { { 0.0f, r * 1.04f }, { 0.4f, r * 1.04f }, { 0.75f, r * 0.7f }, { 1.0f, r * 0.12f } }, 12);
		b.tint = kGunmetal;
		tube(b, { { -r * 0.28f, 0.0f, h * 1.07f }, { -r * 0.2f, 0.0f, h * 1.16f }, { r * 0.2f, 0.0f, h * 1.16f }, { r * 0.28f, 0.0f, h * 1.07f } }, r * 0.06f, 4);
		return;
	}
	b.tint = { 0.05f, 0.05f, 0.06f, 0.35f }; // a black bag and papers
	b.turned({ 0.0f, 0.0f, h * 0.6f }, { 0.0f, 0.0f, h * 0.92f }, { { 0.0f, r * 0.86f }, { 0.55f, r * 0.78f }, { 0.85f, r * 0.35f }, { 1.0f, r * 0.12f } }, 9);
	b.tint = kSignWhite;
	b.plaque({ r * 0.38f, r * 0.2f, h * 0.82f }, unit(V3{ 0.8f, 0.1f, -0.6f }), unit(V3{ 0.1f, 1.0f, 0.1f }), r * 0.6f, r * 0.45f, 0.05f);
	b.tint = kPaling;
	b.plaque({ -r * 0.4f, r * 0.3f, h * 0.82f }, unit(V3{ 0.8f, 0.2f, 0.6f }), unit(V3{ -0.2f, 1.0f, 0.0f }), r * 0.55f, r * 0.55f, 0.06f);
}
void trafficCone(Builder &b)
{
	prop(b, 0.17f);
	const bool crushed = hit(b);
	const Tint orange = { 0.68f, 0.13f, 0.03f, 0.7f, 0.0f, Plaster };
	b.tint = shade(orange, 0.8f);
	b.box(-1.85f, 1.85f, -1.85f, 1.85f, 0.05f, 0.5f, 0.12f);
	const Loose stands(b, { 0.0f, 0.0f, 0.45f }, crushed ? 14.0f : 0.0f, 0.0f, crushed ? 16.0f : 0.0f);
	const float h = crushed ? 4.3f : 5.75f;
	const float at[7] = { 0.0f, 0.30f, 0.44f, 0.53f, 0.66f, 0.88f, 1.0f };
	auto r = [](float t) { return 1.22f - 1.0f * t; };
	for (int i = 0; i < 6; ++i)
	{
		b.tint = i == 1 || i == 3 ? Tint{ 0.80f, 0.79f, 0.76f, 0.6f, 0.0f, Plaster } : orange;
		b.turned({ 0.0f, 0.0f, h * at[i] }, { 0.0f, 0.0f, h * at[i + 1] }, { { 0.0f, r(at[i]) }, { 1.0f, r(at[i + 1]) } }, 10, i == 5);
	}
}
void hydrant(Builder &b, Tint paint, Tint caps)
{
	prop(b, 0.17f);
	b.tint = shade(paint, 0.8f);
	b.turned({}, { 0.0f, 0.0f, 0.45f }, { { 0.0f, 0.70f }, { 0.75f, 0.70f }, { 1.0f, 0.55f } }, 8);
	b.tint = paint;
	b.turned({ 0.0f, 0.0f, 0.4f }, { 0.0f, 0.0f, 3.5f }, { { 0.0f, 0.46f }, { 0.52f, 0.46f }, { 0.55f, 0.62f }, { 0.62f, 0.62f }, { 0.66f, 0.55f }, { 0.80f, 0.44f }, { 0.90f, 0.22f }, { 0.91f, 0.15f }, { 1.0f, 0.13f } }, 8);
	b.rod({ 0.0f, -0.95f, 1.75f }, { 0.0f, 0.95f, 1.75f }, 0.30f, 8);
	b.tint = caps;
	for (float s : { -1.0f, 1.0f })
	{
		b.turned({ 0.0f, s * 0.9f, 1.75f }, { 0.0f, s * 1.18f, 1.75f }, { { 0.0f, 0.38f }, { 1.0f, 0.36f } }, 6);
		b.rod({ 0.0f, s * 1.15f, 1.75f }, { 0.0f, s * 1.32f, 1.75f }, 0.12f, 5);
	}
	b.turned({ 0.4f, 0.0f, 1.6f }, { 0.70f, 0.0f, 1.6f }, { { 0.0f, 0.36f }, { 1.0f, 0.34f } }, 6);
	b.rod({ 0.0f, 0.0f, 3.2f }, { 0.0f, 0.0f, 3.5f }, 0.16f, 5);
}
// A board on two trestles against traffic, a lamp on it that the game lets blink.
void trestle(Builder &b)
{
	prop(b, 0.13f, "BARRICADE");
	const bool broken = hit(b);
	const Tint white = { 0.68f, 0.66f, 0.62f, 0.7f, 0.0f, Plaster }, orange = { 0.58f, 0.21f, 0.05f, 0.65f, 0.0f, Plaster };
	const float tilt = 18.5f;
	for (float s : { -1.0f, 1.0f })
	{
		const Loose side(b, { 0.0f, 0.0f, 8.8f }, broken && s > 0.0f ? 5.0f : 0.0f, 0.0f, s * (tilt + (broken && s > 0.0f ? 4.0f : 0.0f)));
		b.tint = white;
		for (float x : { -3.0f, 3.0f })
			b.box(x - 0.3f, x + 0.3f, -0.15f, 0.15f, -9.2f, 0.1f, 0.05f);
		const V3 right = s > 0.0f ? kOnLeft : kFore;
		for (const auto &[z, h] : { std::pair<float, float>{ -1.8f, 2.7f }, { -6.4f, 1.6f } })
		{
			const bool off = broken && z < -5.0f && s < 0.0f;
			const Loose board_(b, V3{}, 0.0f, 0.0f, 0.0f);
			b.aim({ 0.0f, 0.0f, 8.8f }, off ? 13.0f : 0.0f, 0.0f, s * tilt);
			b.tint = white;
			const V3 m = { 0.0f, s * 0.28f, z };
			b.box(-3.3f, 3.3f, std::min(m.y - 0.13f, m.y + 0.13f), m.y + 0.13f, z - h * 0.5f, z + h * 0.5f, 0.04f);
			b.tint = orange;
			for (int i = 0; i < 4; ++i)
			{
				const float x0 = -3.3f + 1.75f * static_cast<float>(i), lean = h * 0.45f;
				auto cut = [](float v) { return std::clamp(v, -3.25f, 3.25f); };
				b.plaque(m + kLeft * (s * 0.13f), right, kUp, { { cut(x0 - lean), -h * 0.5f }, { cut(x0 - lean + 0.95f), -h * 0.5f }, { cut(x0 + lean * 0.3f + 0.95f), h * 0.5f }, { cut(x0 + lean * 0.3f), h * 0.5f } }, 0.05f);
			}
		}
	}
	b.tint = kGalvanised;
	b.rod({ -3.2f, 0.0f, 8.75f }, { 3.2f, 0.0f, 8.75f }, 0.18f, 5);
	const V3 lamp = { 2.0f, 0.0f, 9.7f };
	b.tint = kInk;
	b.box(1.5f, 2.5f, -0.28f, 0.28f, 8.3f, 8.95f, 0.06f);
	b.turned(lamp - kLeft * 0.2f, lamp + kLeft * 0.2f, { { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 12);
	const Tint dull = { 0.46f, 0.12f, 0.07f, 0.14f };
	const Line lens = { { 0.0f, 0.86f }, { 0.55f, 0.7f }, { 1.0f, 0.0f } };
	for (float s : { -1.0f, 1.0f })
	{
		b.tint = dull;
		b.turned(lamp + kLeft * (s * 0.18f), lamp + kLeft * (s * 0.42f), lens, 10, false);
	}
	for (float s : { -1.0f, 1.0f })
	{
		b.on(s < 0.0f ? "LAMP1" : "LAMP2", s < 0.0f ? "YELLOWLIGHT" : "YELLOWLIGHT01", nullptr, Light);
		b.tint = { 1.0f, 0.42f, 0.14f, 0.9f, 0.0f, Glow };
		const bool was = b.hidden;
		b.hidden = was || broken;
		b.turned(lamp + kLeft * (s * 0.2f), lamp + kLeft * (s * 0.47f), { { 0.0f, 0.9f }, { 0.55f, 0.74f }, { 1.0f, 0.0f } }, 10, false);
		b.hidden = was;
	}
}
void slide(Builder &b)
{
	prop(b, 0.13f);
	const Tint pale = { 0.50f, 0.51f, 0.52f, 0.6f, 0.1f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, yellow = { 0.70f, 0.66f, 0.04f, 0.6f, 0.0f, Plaster };
	const V3 apex = { 1.7f, 0.0f, 13.5f };
	b.tint = pale;
	for (float y : { -1.75f, 1.75f })
	{
		strut(b, { 5.0f, y, 0.0f }, apex + kLeft * (y * 0.75f), 0.4f, 0.8f);
		strut(b, { -1.9f, y, 0.0f }, apex + kLeft * (y * 0.75f), 0.4f, 0.8f);
	}
	b.box(1.2f, 2.2f, -1.6f, 1.6f, 13.0f, 13.8f, 0.12f);
	for (int i = 0; i < 6; ++i) // rungs
	{
		const float t = 0.08f + 0.12f * static_cast<float>(i);
		const V3 p = V3{ 5.0f, 0.0f, 0.0f } + (apex - V3{ 5.0f, 0.0f, 0.0f }) * t;
		b.rod(p - kLeft * 1.6f, p + kLeft * 1.6f, 0.18f, 5);
	}
	b.tint = shade(pale, 1.15f);
	b.box(-1.9f, 4.4f, -1.7f, 1.7f, 4.1f, 4.6f, 0.08f);
	b.tint = pale;
	for (float y : { -1.6f, 1.6f })
		b.rod({ -1.2f, y, 7.2f }, { 3.3f, y, 7.2f }, 0.16f, 5);
	const V3 top = { -1.7f, 0.0f, 4.5f }, mid = { -8.9f, 0.0f, 0.75f }, foot = { -10.6f, 0.0f, 0.55f };
	auto ring = [&](V3 p, float z) { return Ring{ p + V3{ 0.0f, 1.7f, 0.9f + z }, p + V3{ 0.0f, 1.45f, 0.9f + z }, p + V3{ 0.0f, 1.45f, 0.2f + z }, p + V3{ 0.0f, -1.45f, 0.2f + z }, p + V3{ 0.0f, -1.45f, 0.9f + z }, p + V3{ 0.0f, -1.7f, 0.9f + z }, p + V3{ 0.0f, -1.7f, 0.0f + z }, p + V3{ 0.0f, 1.7f, 0.0f + z } }; };
	b.tint = yellow;
	b.block({ ring(top, 0.0f), ring(mid, 0.0f), ring(foot, 0.0f) });
	b.tint = pale;
	for (float y : { -1.3f, 1.3f })
		b.rod({ -8.6f, y, 0.0f }, { -8.6f, y, 1.0f }, 0.16f, 5);
}
void sprinkler(Builder &b)
{
	prop(b, 0.15f, "TRIPOD");
	const bool down = hit(b);
	const Tint steel = { 0.52f, 0.52f, 0.51f, 0.4f, 0.4f }, brass = { 0.40f, 0.29f, 0.17f, 0.45f, 0.4f };
	const Loose all(b, {});
	const V3 base = down ? V3{ 0.0f, 0.0f, -9.0f } : V3{};
	b.aim(down ? V3{ -0.9f, 1.8f, 0.45f } : V3{ -0.9f, 0.0f, 0.0f }, 0.0f, 0.0f, down ? -101.0f : 0.0f);
	b.tint = steel;
	b.rod(base + kUp * 1.2f, base + kUp * 9.0f, 0.26f, 6);
	for (int i = 0; i < 3; ++i)
	{
		const float a = 1.0471976f + 2.0943951f * static_cast<float>(i), far = down ? 1.9f : 2.95f;
		const V3 out = { std::cos(a), std::sin(a), 0.0f };
		b.rod(base + out * 0.35f + kUp * 6.6f, base + out * far + kUp * 0.15f, 0.2f, 5);
		bar(b, base + kUp * 2.6f, base + out * (far * 0.62f) + kUp * 2.6f, 0.1f);
		b.tint = kRubber;
		b.turned(base + out * far, base + out * far + kUp * 0.4f, { { 0.0f, 0.3f }, { 1.0f, 0.26f } }, 6);
		b.tint = steel;
	}
	b.tint = kGunmetal;
	b.turned(base + kUp * 6.3f, base + kUp * 7.0f, { { 0.0f, 0.5f }, { 1.0f, 0.5f } }, 8);
	b.on("HEAD", "SPRINKHEAD");
	b.aim(down ? V3{ -0.9f, 1.8f, 0.45f } : V3{ -0.9f, 0.0f, 0.0f }, 0.0f, 0.0f, down ? -101.0f : 0.0f);
	b.tint = brass;
	b.turned(base + kUp * 9.0f, base + kUp * 9.8f, { { 0.0f, 0.34f }, { 0.4f, 0.42f }, { 1.0f, 0.3f } }, 8);
	b.turned(base + V3{ 0.2f, 0.0f, 9.7f }, base + V3{ -1.0f, 0.0f, 10.6f }, { { 0.0f, 0.3f }, { 0.75f, 0.22f }, { 0.76f, 0.3f }, { 1.0f, 0.26f } }, 6);
	b.tint = shade(brass, 0.6f);
	b.box(-0.2f, 0.95f, -0.16f, 0.16f, base.z + 9.9f, base.z + 10.4f, 0.05f);
	b.rod(base + V3{ 0.0f, 0.0f, 9.7f }, base + V3{ 0.0f, 0.0f, 10.9f }, 0.13f, 5);
}
void bomb(Builder &b)
{
	prop(b, 0.16f, "BOX02");
	const Tint box_ = { 0.075f, 0.072f, 0.07f, 0.5f, 0.0f, Plaster }, red = { 0.55f, 0.015f, 0.015f, 0.6f, 0.0f, Plaster };
	b.tint = box_;
	b.box(-2.35f, 1.9f, -1.4f, 0.95f, 0.0f, 3.7f, 0.12f);
	b.tint = shade(box_, 1.9f);
	b.frame(-2.2f, 1.75f, -1.25f, 0.8f, 3.68f, 0.12f, 0.2f);
	b.box(-1.2f, 0.4f, -0.85f, 0.4f, 3.68f, 3.95f, 0.08f);
	b.tint = kGalvanised;
	b.box(-0.8f, 0.0f, -0.55f, 0.1f, 3.9f, 4.45f, 0.08f);
	b.tint = shade(box_, 1.7f);
	b.plaque({ 0.75f, -1.4f, 1.75f }, kFore, kUp, 2.2f, 2.0f, 0.1f);
	b.tint = kSignRed; // buttons beside the clock
	for (float z : { 1.2f, 1.9f, 2.6f })
		b.plaque({ -1.3f, -1.4f, z }, kFore, kUp, disc(0.2f, 6), 0.14f);
	for (int i = 0; i < 4; ++i) // four sticks, taped together, their wires
	{
		const float x = -1.75f + 1.07f * static_cast<float>(i);
		b.tint = red;
		b.turned({ x, 1.62f, 0.0f }, { x, 1.62f, 4.6f }, { { 0.0f, 0.53f }, { 0.98f, 0.53f }, { 1.0f, 0.45f } }, 8);
		b.tint = { 0.55f, 0.52f, 0.42f, 0.8f };
		b.rod({ x, 1.62f, 4.5f }, { x, 1.62f, 5.25f }, 0.14f, 5);
		b.tint = i & 1 ? plain(0.60f, 0.46f, 0.05f) : plain(0.07f, 0.20f, 0.52f);
		tube(b, { { x, 1.62f, 5.1f }, { x * 0.7f, 0.8f, 5.0f }, { x * 0.3f - 0.3f, 0.0f, 4.2f } }, 0.07f, 4);
	}
	b.tint = kInk;
	for (float z : { 1.2f, 3.2f })
		b.box(-2.32f, 2.0f * 0.99f - 0.08f, 1.02f, 2.18f, z, z + 0.45f);
	const V3 clock = { 0.75f, -1.5f, 1.75f };
	b.on("SCREEN", "PLANE02");
	b.tint = { 0.05f, 0.012f, 0.012f, 0.2f };
	b.plaque(clock, kFore, kUp, 1.85f, 1.0f, 0.02f);
	b.on("DIGITS", "PLANE02", nullptr, Light);
	b.tint = { 1.0f, 0.10f, 0.05f, 0.9f, 0.0f, Glow };
	letters(b, clock, kFore, kUp, 0.68f, "013", 0.2f);
}

// ---- rubbish and wrecks -------------------------------------------------------------------------

// A sheet of paper or card that lies about, a little curled.
void litter(Builder &b, float x, float y, float z, float w, float h, float turn, Tint t, bool printed)
{
	const float a = turn * 0.0174533f;
	const V3 r = { std::cos(a), std::sin(a), 0.0f }, u = { -std::sin(a), std::cos(a), 0.0f }, o = { x, y, z };
	const float lift = 0.10f * w;
	b.tint = t;
	const V3 p[6] = { o - r * (w * 0.5f) - u * (h * 0.5f) + kUp * lift, o - u * (h * 0.5f), o + r * (w * 0.5f) - u * (h * 0.5f) + kUp * (lift * 0.6f), o - r * (w * 0.5f) + u * (h * 0.5f) + kUp * (lift * 0.3f), o + u * (h * 0.5f), o + r * (w * 0.5f) + u * (h * 0.5f) + kUp * lift };
	film(b, { p[0], p[1], p[4], p[3] });
	film(b, { p[1], p[2], p[5], p[4] });
	if (!printed)
		return;
	b.tint = t.r + t.g + t.b > 1.2f ? plain(0.16f, 0.15f, 0.14f) : plain(0.62f, 0.55f, 0.42f);
	const V3 n = kUp * 0.05f;
	++b.shape;
	for (int i = 0; i < 3; ++i)
		for (int side = 0; side < 2; ++side)
		{
			const float v0 = -0.32f + 0.24f * static_cast<float>(i), v1 = v0 + 0.11f;
			auto at = [&](float s, float v) { const V3 lo = p[side] + (p[side + 1] - p[side]) * s, hi = p[side + 3] + (p[side + 4] - p[side + 3]) * s; return lo + (hi - lo) * (v + 0.5f) + n; };
			b.face({ at(0.14f, v0), at(0.86f, v0), at(0.86f, v1), at(0.14f, v1) });
		}
}
const Tint kCard = { 0.44f, 0.27f, 0.145f, 0.95f }, kPaper = { 0.68f, 0.66f, 0.60f, 0.95f }, kOldPaper = { 0.58f, 0.53f, 0.40f, 0.95f };
void litterMany(Builder &b)
{
	prop(b, 0.2f);
	static const float at[13][4] = { { -5.6f, -4.9f, 1.5f, 10.0f }, { 2.4f, -4.2f, 2.0f, 80.0f }, { -4.6f, 2.0f, 1.9f, 35.0f }, { 6.4f, -1.0f, 1.2f, 120.0f }, { 0.4f, 0.4f, 2.0f, 5.0f }, { 4.8f, 3.6f, 1.6f, 60.0f }, { -1.6f, 5.8f, 1.7f, 150.0f }, { -6.6f, 6.2f, 1.2f, 20.0f }, { 1.6f, 6.6f, 1.0f, 95.0f }, { -2.2f, -2.2f, 1.0f, 40.0f }, { 6.6f, 6.3f, 1.4f, 15.0f }, { 5.0f, -6.4f, 1.3f, 65.0f }, { -1.6f, -6.6f, 1.0f, 130.0f } };
	for (int i = 0; i < 13; ++i)
		litter(b, at[i][0], at[i][1], 0.25f + 0.4f * chance(5, i), at[i][2], at[i][2] * 0.75f, at[i][3], i % 4 == 1 ? kPaper : i % 4 == 3 ? shade(kCard, 0.5f) : i % 4 == 2 ? kOldPaper : kCard, at[i][2] > 1.45f);
}
void litterLarge(Builder &b)
{
	prop(b, 0.2f);
	litter(b, -5.3f, -5.4f, 0.4f, 2.7f, 2.9f, 12.0f, { 0.62f, 0.60f, 0.42f, 0.95f }, true);
	litter(b, -0.5f, 1.0f, 0.5f, 2.6f, 2.4f, 42.0f, kCard, false);
	litter(b, 1.3f, 1.6f, 0.3f, 1.5f, 0.7f, 100.0f, kOldPaper, false);
	litter(b, 2.6f, 0.2f, 0.3f, 1.3f, 0.7f, 60.0f, shade(kCard, 0.7f), false);
	litter(b, 5.6f, -3.6f, 0.4f, 3.2f, 1.9f, 128.0f, { 0.55f, 0.43f, 0.32f, 0.95f }, true);
	litter(b, 1.0f, 6.0f, 0.4f, 3.0f, 2.6f, 8.0f, shade(kCard, 0.72f), true);
	litter(b, -6.6f, 5.6f, 0.3f, 1.4f, 0.8f, 30.0f, kPaper, false);
}
void litterPackets(Builder &b)
{
	prop(b, 0.2f);
	litter(b, -5.8f, -5.6f, 0.4f, 2.2f, 2.3f, 15.0f, { 0.60f, 0.58f, 0.44f, 0.95f }, true);
	litter(b, 0.0f, 0.2f, 0.5f, 2.2f, 1.9f, 44.0f, kCard, false);
	litter(b, 1.0f, -5.2f, 0.3f, 2.4f, 1.2f, 95.0f, { 0.06f, 0.075f, 0.19f, 0.6f }, true);
	litter(b, -2.7f, 5.2f, 0.3f, 2.9f, 1.2f, 150.0f, { 0.42f, 0.06f, 0.10f, 0.6f }, true);
	litter(b, 5.0f, -2.4f, 0.4f, 2.6f, 1.6f, 130.0f, { 0.55f, 0.47f, 0.37f, 0.95f }, true);
	litter(b, 6.2f, 3.4f, 0.4f, 2.6f, 2.2f, 10.0f, shade(kCard, 0.7f), true);
	litter(b, -6.8f, 1.6f, 0.3f, 1.1f, 0.6f, 70.0f, kPaper, false);
	litter(b, 5.4f, 6.8f, 0.3f, 1.2f, 0.7f, 30.0f, kPaper, false);
}
void bag(Builder &b, V3 at, float r, Tint t)
{
	b.tint = t;
	b.turned(at, at + V3{ 0.1f * r, 0.0f, 1.45f * r }, { { 0.0f, r * 0.85f }, { 0.3f, r }, { 0.65f, r * 0.7f }, { 0.82f, r * 0.2f }, { 1.0f, r * 0.34f } }, 7, false);
}
void rubbishHeap(Builder &b, int seed)
{
	prop(b, 0.15f);
	const Tint dirt = { 0.27f, 0.26f, 0.27f, 0.95f, 0.0f, Scrap };
	auto ring = [&](float r, float z, int k) { Ring q; for (int i = 0; i < 12; ++i) { const float a = 0.5235988f * static_cast<float>(i), s = r * (0.78f + 0.3f * chance(seed + k, i)); q.push_back({ s * std::cos(a), s * std::sin(a), z + 0.3f * z * (chance(seed + k + 4, i) - 0.5f) }); } return q; };
	b.tint = dirt;
	b.loft({ ring(6.6f, 0.0f, 0), ring(4.6f, 1.15f, 1), ring(2.4f, 2.1f, 2), ring(0.8f, 2.5f, 3) }, false, true);
	static const Tint what[6] = { { 0.44f, 0.27f, 0.145f, 0.95f }, { 0.62f, 0.60f, 0.55f, 0.95f }, { 0.34f, 0.20f, 0.11f, 0.95f }, { 0.12f, 0.17f, 0.26f, 0.8f }, { 0.50f, 0.44f, 0.34f, 0.95f }, { 0.36f, 0.08f, 0.06f, 0.8f } };
	for (int i = 0; i < 44; ++i)
	{
		const float a = 2.4f * static_cast<float>(i) + static_cast<float>(seed), r = 0.98f * std::sqrt(static_cast<float>(i) + 0.4f), z = std::max(0.25f, 2.75f - 0.42f * r);
		const float w = 1.0f + 1.5f * chance(seed + 11, i), t = 6.28f * chance(seed + 12, i);
		const V3 out = unit(V3{ 0.42f * std::cos(a) + 0.3f * std::cos(t), 0.42f * std::sin(a) + 0.3f * std::sin(t), 1.0f }), x = unit(cross(V3{ -std::sin(t), std::cos(t), 0.0f }, out)), y = cross(out, x), o = V3{ r * std::cos(a), r * std::sin(a), z };
		b.tint = what[static_cast<size_t>(5.99f * chance(seed + 13, i))];
		leaf(b, o, x, y, oblong(w, w * 0.7f), i % 5 == 0 ? 0.5f : 0.1f);
	}
	const Tint black = { 0.045f, 0.045f, 0.055f, 0.35f };
	bag(b, { 2.9f, -2.4f, 0.4f }, 1.3f, black);
	bag(b, { -3.1f, 1.9f, 0.5f }, 1.45f, black);
	bag(b, { 0.4f, 3.7f, 0.2f }, 1.15f, { 0.40f, 0.42f, 0.44f, 0.4f });
	bag(b, { -1.6f, -3.9f, 0.1f }, 1.2f, black);
	b.tint = kGalvanised;
	b.rod({ 4.6f, 2.0f, 0.4f }, { 5.7f, 2.6f, 0.4f }, 0.42f, 7);
	b.tint = kSignRed;
	b.rod({ -5.0f, -2.6f, 0.35f }, { -5.9f, -1.9f, 0.35f }, 0.36f, 7);
}
void burningDumpster(Builder &b)
{
	prop(b, 0.13f, "DUMPSTER");
	const Tint paint = { 0.38f, 0.32f, 0.115f, 0.75f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.75f };
	b.on("LITTER", "OBJECT01");
	b.tint = { 0.29f, 0.28f, 0.33f, 0.95f, 0.0f, Scrap };
	b.plate({ { -16.6f, -9.0f }, { -8.0f, -11.8f }, { 3.0f, -10.4f }, { 12.4f, -12.0f }, { 17.2f, -6.0f }, { 15.4f, 4.0f }, { 17.0f, 11.0f }, { 6.0f, 12.4f }, { -5.0f, 10.8f }, { -13.6f, 13.0f }, { -17.2f, 3.0f } }, 0.0f, 0.18f, 0.05f);
	static const Tint what[6] = { { 0.40f, 0.37f, 0.42f, 0.95f }, { 0.56f, 0.55f, 0.56f, 0.95f }, { 0.12f, 0.15f, 0.30f, 0.9f }, { 0.30f, 0.20f, 0.13f, 0.95f }, { 0.07f, 0.07f, 0.09f, 0.8f }, { 0.24f, 0.24f, 0.33f, 0.9f } };
	for (int i = 0; i < 70; ++i)
	{
		const float x = -16.0f + 32.0f * chance(31, i), y = -11.0f + 22.5f * chance(32, i), w = 1.5f + 2.2f * chance(33, i);
		if (x > -6.0f && x < 8.0f && y > -4.4f && y < 6.4f)
			continue;
		const float a = 6.28f * chance(34, i);
		const V3 out = unit(V3{ 0.25f * std::cos(a), 0.25f * std::sin(a), 1.0f }), r = unit(cross(V3{ -std::sin(a), std::cos(a), 0.0f }, out));
		b.tint = what[static_cast<size_t>(5.99f * chance(35, i))];
		leaf(b, { x, y, 0.45f }, r, cross(out, r), oblong(w, w * 0.7f), 0.12f);
	}
	const float x0 = -6.6f, x1 = 8.5f, y0 = -4.9f, y1 = 6.1f, top = 11.6f;
	b.tint = paint;
	b.loft({ rectAt(x0 + 0.5f, x1 - 0.5f, y0 + 0.4f, y1 - 0.4f, 0.1f), rectAt(x0, x1, y0, y1, top) }, false, false);
	b.tint = shade(paint, 1.25f);
	b.frame(x0 - 0.35f, x1 + 0.35f, y0 - 0.35f, y1 + 0.35f, top - 0.7f, 1.2f, 0.65f);
	b.tint = { 0.05f, 0.04f, 0.045f, 1.0f, 0.0f, Scrap };
	b.loft({ rectAt(x0 + 0.2f, x1 - 0.2f, y0 + 0.2f, y1 - 0.2f, top - 0.75f), rectAt(x0 + 2.5f, x1 - 2.5f, y0 + 2.2f, y1 - 2.2f, top + 0.1f) }, false, true);
	b.tint = shade(paint, 0.8f);
	for (float x : { x0 + 2.6f, x0 + 7.5f, x1 - 2.6f })
	{
		b.box(x - 0.35f, x + 0.35f, y1 - 0.35f, y1 + 0.25f, 0.6f, top - 0.6f, 0.06f);
		b.box(x - 0.35f, x + 0.35f, y0 - 0.25f, y0 + 0.35f, 0.6f, top - 0.6f, 0.06f);
	}
	b.tint = shade(paint, 1.2f);
	for (float x : { x0 - 0.7f, x1 + 0.7f })
		b.box(x - 0.95f, x + 0.95f, -0.9f, 2.1f, 5.2f, 7.4f, 0.12f);
	const Loose lid(b, { -12.6f, -7.6f, 0.7f }, 5.0f, 30.0f, 0.0f); // its lid, blown off
	b.tint = { 0.13f, 0.175f, 0.20f, 0.6f, 0.0f, Plaster };
	b.box(-4.6f, 4.6f, -3.6f, 3.6f, 0.0f, 0.5f, 0.1f);
	b.tint = { 0.20f, 0.26f, 0.285f, 0.6f, 0.0f, Plaster };
	repeat(b, { 0.0f, 1.35f, 0.0f }, 5);
	b.box(-4.2f, 4.2f, -3.1f, -2.4f, 0.45f, 0.75f);
	b.use(paint);
}
// A burnt car on its wheels, or how one turns it: nose forward, standing on the ground at the middle.
struct Hulk
{
	float half, wide;      // half its length and width
	Line side;             // of its body, from the foot of the nose over the top to the foot of the tail
	Line cabin;            // four points: foot and head of the windscreen, head and foot of the rear window
	float front, rear;     // axles
	Tint paint, lower;
};
Tint burnt(float r, float g, float b, float rust = 0.5f) { return { r, g, b, 0.9f, 0.0f, Marking, 0.05f + r * 0.15f, 0.045f + g * 0.15f, 0.045f + b * 0.15f, 0.5f, rust }; }
void hulk(Builder &b, const Hulk &c, V3 at, float up, float left, float roll)
{
	const Loose lies(b, at, up, left, roll);
	const float w = c.wide, in = w * 0.80f, wheel = 1.5f;
	auto line = [&](const Line &l, float y) { Ring r; for (P2 p : l) r.push_back({ p.x, y, p.y }); return r; };
	const float belt = c.cabin.front().y;
	b.tint = c.paint;
	auto shrunk = [&](float k) { Line l = c.side; for (P2 &p : l) { p.x *= k; p.y = 1.0f + (p.y - 1.0f) * (0.6f + 0.4f * k); } return l; };
	b.block({ line(shrunk(0.955f), -w), line(c.side, -w * 0.88f), line(c.side, w * 0.88f), line(shrunk(0.955f), w) });
	b.tint = c.lower;
	b.box(-c.half * 0.93f, c.half * 0.93f, -w * 0.9f, w * 0.9f, 0.75f, 1.3f);
	const P2 f0 = c.cabin[0], f1 = c.cabin[1], r1 = c.cabin[2], r0 = c.cabin[3];
	auto level = [&](float x0, float x1, float y, float z) { return rectAt(x1, x0, -y, y, z); };
	b.tint = kBore;
	b.block({ level(f0.x - 0.12f, r0.x + 0.12f, w * 0.87f, belt - 0.05f), level(f1.x - 0.12f, r1.x + 0.12f, in * 0.96f, f1.y) }); // no glass left in it
	b.tint = c.paint;
	b.block({ level(f1.x + 0.15f, r1.x - 0.15f, in + 0.05f, f1.y - 0.12f), level(f1.x - 0.25f, r1.x + 0.25f, in * 0.92f, f1.y + 0.28f) });
	for (float s : { -1.0f, 1.0f })
	{
		const V3 foot = { 0.0f, s * w * 0.9f, belt - 0.05f }, head = { 0.0f, s * in, f1.y };
		auto pillar = [&](float x0, float x1, float t) { strut(b, foot + kFore * x0, head + kFore * x1, t, t); };
		pillar(f0.x, f1.x, 0.38f);
		pillar((f0.x * 0.42f + r0.x * 0.58f), (f1.x * 0.42f + r1.x * 0.58f), 0.5f);
		pillar(r0.x, r1.x, 0.55f);
		for (float x : { c.front, c.rear })
		{
			b.tint = kBore;
			b.turned({ x, s * (w - 0.5f), wheel + 0.1f }, { x, s * (w + 0.03f), wheel + 0.1f }, { { 0.0f, wheel * 1.25f }, { 1.0f, wheel * 1.25f } }, 10);
			b.tint = burnt(0.06f, 0.055f, 0.055f, 0.0f);
			b.turned({ x, s * (w - 0.9f), wheel }, { x, s * (w + 0.12f), wheel }, { { 0.0f, wheel }, { 1.0f, wheel }, { 1.0f, wheel * 0.62f }, { 0.75f, wheel * 0.58f } }, 10, false);
			b.tint = burnt(0.32f, 0.21f, 0.15f, 0.8f);
			b.turned({ x, s * (w - 0.35f), wheel }, { x, s * (w + 0.02f), wheel }, { { 0.0f, wheel * 0.62f }, { 1.0f, wheel * 0.4f } }, 8);
			b.tint = c.paint;
		}
		b.tint = shade(c.lower, 0.6f); // the gaps of its doors
		for (float x : { f0.x - 0.2f, f0.x * 0.42f + r0.x * 0.58f })
			b.plaque({ x, s * w, 2.6f }, s > 0.0f ? kOnLeft : kFore, kUp, 0.14f, belt - 1.6f, 0.03f);
		b.tint = kBore;
		for (float e : { 1.0f, -1.0f }) // sockets of its lamps
			b.plaque({ e * c.half * 0.985f, s * w * 0.62f, 2.7f }, e > 0.0f ? kOnFront : kOnBack, kUp, w * 0.36f, 0.75f, 0.14f);
		b.tint = c.paint;
	}
	b.tint = c.lower;
	for (float e : { 1.0f, -1.0f })
		b.box(e * c.half - 0.3f, e * c.half + 0.3f, -w * 0.95f, w * 0.95f, 1.35f, 2.05f, 0.1f);
	b.tint = shade(c.paint, 0.7f);
	b.plaque({ (f0.x + c.half) * 0.5f, 0.0f, belt - 0.02f }, kOnTop, kLeft, (c.half - f0.x) * 0.78f, w * 1.4f, 0.08f);
}
Hulk saloon(Tint paint)
{
	return { 9.6f, 3.7f, { { 9.6f, 1.2f }, { 9.6f, 3.1f }, { 9.0f, 3.7f }, { 3.6f, 4.15f }, { -5.0f, 4.2f }, { -9.2f, 3.9f }, { -9.6f, 3.3f }, { -9.6f, 1.2f } }, { { 3.9f, 4.1f }, { 1.4f, 6.2f }, { -3.2f, 6.2f }, { -5.6f, 4.1f } }, 6.0f, -5.8f, paint, shade(paint, 0.55f) };
}
void burntCars(Builder &b, bool four)
{
	prop(b, 0.12f, four ? "PMBARIJUNK1" : "PMBARIJUNK2_D");
	if (four)
	{
		hulk(b, saloon(burnt(0.33f, 0.32f, 0.30f, 0.55f)), { -14.6f, 1.6f, 0.0f }, 0.0f, 5.0f, 0.0f);
		hulk(b, saloon(burnt(0.34f, 0.33f, 0.13f, 0.6f)), { 4.6f, -1.2f, 0.0f }, 2.0f, 172.0f, 0.0f);
		hulk(b, saloon(burnt(0.055f, 0.045f, 0.10f, 0.25f)), { 16.2f, 1.2f, 2.0f }, -11.0f, -9.0f, 5.0f);
		hulk(b, saloon(burnt(0.12f, 0.075f, 0.07f, 0.5f)), { -7.4f, 0.4f, 11.3f }, 7.0f, 12.0f, 180.0f);
		return;
	}
	Hulk coupe = saloon(burnt(0.095f, 0.19f, 0.27f, 0.45f));
	coupe.cabin = { { 2.6f, 4.1f }, { 0.4f, 6.0f }, { -2.4f, 6.0f }, { -5.0f, 4.1f } };
	hulk(b, coupe, { 10.2f, 0.4f, 0.0f }, 0.0f, 3.0f, 0.0f);
	Hulk round = saloon(burnt(0.40f, 0.21f, 0.075f, 0.85f));
	round.side = { { 9.4f, 1.2f }, { 9.4f, 2.6f }, { 8.2f, 3.6f }, { 4.6f, 4.4f }, { -6.0f, 4.4f }, { -8.6f, 3.4f }, { -9.4f, 2.6f }, { -9.4f, 1.2f } };
	round.cabin = { { 4.4f, 4.3f }, { 1.8f, 6.9f }, { -3.2f, 6.9f }, { -6.4f, 4.3f } };
	hulk(b, round, { -10.4f, -0.5f, 0.0f }, 0.0f, 174.0f, 0.0f);
	hulk(b, saloon(burnt(0.06f, 0.062f, 0.075f, 0.3f)), { -0.6f, 1.4f, 10.2f }, 14.0f, 14.0f, 180.0f);
}
void burntPickup(Builder &b)
{
	prop(b, 0.12f);
	const Tint paint = { 0.58f, 0.55f, 0.50f, 0.9f, 0.0f, Marking, 0.10f, 0.10f, 0.13f, 0.62f, 0.4f }, dark = burnt(0.07f, 0.065f, 0.07f, 0.4f);
	const float w = 5.1f;
	b.tint = dark;
	b.box(-12.0f, 12.2f, -3.8f, 3.8f, 0.9f, 1.8f);
	b.tint = paint;
	b.slab({ { -12.6f, 1.4f }, { -6.2f, 1.4f }, { -6.2f, 5.3f }, { -12.2f, 4.9f }, { -12.6f, 4.4f } }, -w, w, 0.12f); // its wings; the engine's place is open
	b.tint = kBore;
	b.plaque({ -9.4f, 0.0f, 5.1f }, kOnTop, kLeft, 5.0f, 8.0f, 0.06f);
	b.tint = dark;
	b.box(-11.2f, -7.4f, -1.7f, 1.7f, 4.6f, 5.7f, 0.2f);
	b.tint = paint;
	b.box(-6.3f, 2.1f, -w, w, 1.4f, 5.4f, 0.12f);
	b.tint = kBore;
	b.block({ rectAt(-5.6f, 1.7f, -4.7f, 4.7f, 5.35f), rectAt(-3.0f, 1.3f, -3.9f, 3.9f, 8.3f) });
	b.tint = paint;
	b.block({ rectAt(-3.3f, 1.6f, -4.05f, 4.05f, 8.2f), rectAt(-3.0f, 1.4f, -3.8f, 3.8f, 8.65f) });
	for (float s : { -1.0f, 1.0f })
	{
		strut(b, { -5.9f, s * 4.75f, 5.3f }, { -3.2f, s * 3.95f, 8.35f }, 0.45f, 0.45f);
		strut(b, { 1.5f, s * 4.7f, 5.3f }, { 1.3f, s * 3.95f, 8.35f }, 0.6f, 0.6f);
		b.box(2.1f, 12.7f, s > 0.0f ? w - 0.7f : -w, s > 0.0f ? w : -w + 0.7f, 1.4f, 5.6f, 0.1f); // the sides of its bed
		for (float x : { -9.4f, 7.6f })
		{
			b.tint = kBore;
			b.turned({ x, s * (w - 0.8f), 1.9f }, { x, s * (w + 0.03f), 1.9f }, { { 0.0f, 2.2f }, { 1.0f, 2.2f } }, 10);
			b.tint = burnt(0.09f, 0.08f, 0.075f, 0.3f);
			b.turned({ x, s * (w - 1.3f), 1.6f }, { x, s * (w + 0.12f), 1.6f }, { { 0.0f, 1.6f }, { 1.0f, 1.6f }, { 1.0f, 1.0f }, { 0.7f, 0.9f } }, 10, false);
			b.tint = burnt(0.34f, 0.2f, 0.13f, 0.8f);
			b.turned({ x, s * (w - 0.6f), 1.6f }, { x, s * (w - 0.05f), 1.6f }, { { 0.0f, 1.0f }, { 1.0f, 0.6f } }, 8);
			b.tint = paint;
		}
		b.tint = burnt(0.33f, 0.10f, 0.07f, 0.8f); // rust in the doors
		b.plaque({ -1.8f, s * w, 3.4f }, s > 0.0f ? kOnLeft : kFore, kUp, { { -2.2f, -1.0f }, { 1.6f, -1.3f }, { 2.4f, 0.4f }, { 0.4f, 1.2f }, { -1.8f, 0.7f } }, 0.04f);
		b.tint = kBore;
		b.plaque({ -12.6f, s * 3.6f, 3.6f }, kOnBack, kUp, 1.8f, 1.1f, 0.06f);
		b.plaque({ -4.3f, s * w, 3.4f }, s > 0.0f ? kOnLeft : kFore, kUp, 0.16f, 3.6f, 0.05f);
		b.plaque({ 1.5f, s * w, 3.4f }, s > 0.0f ? kOnLeft : kFore, kUp, 0.16f, 3.6f, 0.05f);
		b.tint = paint;
	}
	b.box(12.1f, 12.8f, -w, w, 1.4f, 5.6f, 0.1f);
	b.box(2.1f, 2.7f, -w + 0.7f, w - 0.7f, 1.8f, 5.6f);
	b.tint = dark;
	b.box(2.6f, 12.2f, -w + 0.6f, w - 0.6f, 1.7f, 2.3f);
	b.box(-12.95f, -12.3f, -w, w, 1.5f, 2.5f, 0.12f);
	b.tint = kBore;
	b.plaque({ -12.6f, 0.0f, 3.5f }, kOnBack, kUp, 4.8f, 1.2f, 0.05f);
	const Loose bonnet(b, { -6.4f, 0.0f, 5.4f }, 0.0f);
	b.aim({ -6.4f, 0.0f, 5.4f }, -32.0f);
	b.tint = { 0.50f, 0.48f, 0.42f, 0.9f, 0.0f, Marking, 0.24f, 0.20f, 0.16f, 0.6f, 0.5f };
	b.box(-6.2f, 0.0f, -4.5f, 4.5f, -0.18f, 0.18f, 0.08f);
	bar(b, { -4.6f, 3.6f, -0.1f }, { -3.0f, 3.6f, -3.4f }, 0.12f);
}
// A bank of dry earth, a rail on posts along it. boards: how many are striped, none: all the rail is.
void roadBlock(Builder &b, float y0, float y1, float r0, float r1, int posts, int boards, const char *earth, const char *rail)
{
	prop(b, 0.13f, earth);
	const float m = (y0 + y1) * 0.5f, l = (y1 - y0) * 0.5f;
	auto ring = [&](float k, float z, int seed) {
		Ring q;
		const int n = 22;
		for (int i = 0; i < n; ++i)
		{
			const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(n), s = k * (0.90f + 0.2f * chance(seed, i)), c = std::cos(a), d = std::sin(a);
			q.push_back({ -0.6f + 6.6f * s * c, m + l * (0.25f + 0.75f * k) * d * (0.95f + 0.05f * s), z * (0.8f + 0.4f * chance(seed + 9, i)) });
		}
		return q;
	};
	b.tint = { 0.56f, 0.44f, 0.27f, 1.0f, 0.0f, Stone };
	b.loft({ ring(1.0f, 0.0f, 1), ring(0.80f, 0.75f, 2), ring(0.52f, 2.2f, 3), ring(0.22f, 3.0f, 4) }, false, true);
	b.tint = { 0.27f, 0.19f, 0.10f, 1.0f }; // it has cracked as it dried
	for (int i = 0; i < 26; ++i)
	{
		const float t = 6.28f * chance(21, i), k = 0.30f + 0.5f * chance(22, i), c = std::cos(t), d = std::sin(t);
		const float z = k > 0.52f ? 2.2f - (k - 0.52f) / 0.28f * 1.45f : 3.0f - (k - 0.22f) / 0.30f * 0.8f;
		const V3 o = { -0.6f + 6.6f * k * c, m + l * (0.25f + 0.75f * k) * d, z + 0.22f }, out = unit(V3{ 0.55f * c, 0.10f * d, 1.0f });
		const float a = 6.28f * chance(23, i);
		const V3 x = unit(cross(V3{ -std::sin(a), std::cos(a), 0.0f }, out)), y = cross(out, x);
		b.plaque(o, x, y, { { -1.9f, -0.08f }, { -0.2f, -0.26f }, { 1.8f, 0.14f }, { 0.0f, 0.12f } }, 0.03f);
	}
	const Tint clod = { 0.50f, 0.39f, 0.23f, 1.0f, 0.0f, Ground };
	for (int i = 0; i < 9; ++i)
	{
		const float t = 0.7f * static_cast<float>(i), x = -0.6f + 6.0f * std::cos(t), y = m + l * 0.93f * std::sin(t), s = 0.5f + 0.5f * chance(24, i);
		b.tint = clod;
		b.turned({ x, y, 0.0f }, { x, y, s * 1.2f }, { { 0.0f, s }, { 0.6f, s * 0.8f }, { 1.0f, s * 0.2f } }, 5, false);
	}
	b.on("RAIL", rail);
	const Tint dark = { 0.115f, 0.078f, 0.05f, 0.8f, 0.0f, Wood };
	b.tint = dark;
	b.box(2.55f, 3.2f, r0 + 0.1f, r1 - 0.1f, 3.6f, 4.55f, 0.08f);
	for (int i = 0; i < posts; ++i)
	{
		const float y = r0 + 1.0f + (r1 - r0 - 2.0f) * static_cast<float>(i) / static_cast<float>(posts - 1);
		b.box(2.3f, 3.0f, y - 0.65f, y + 0.65f, 0.0f, 4.7f, 0.08f);
	}
	b.on("BOARDS", "PLANE07");
	auto striped = [&](float y, float w, float z0, float z1) {
		b.tint = kInk;
		b.box(3.1f, 3.32f, y - w * 0.5f, y + w * 0.5f, z0, z1);
		b.tint = plain(0.74f, 0.64f, 0.035f, 0.6f);
		const float h = z1 - z0, step = w > 4.0f ? 5.6f : 2.5f; // stripes at half a right angle, cut off at its edges
		for (float at = step * 0.2f - h; at < w; at += step)
		{
			Line l = { { -w * 0.5f, 0.0f }, { w * 0.5f, 0.0f }, { w * 0.5f, h }, { -w * 0.5f, h } };
			for (int cut = 0; cut < 2; ++cut)
			{
				auto in = [&](P2 p) { const float d = p.x + w * 0.5f - p.y - at; return cut == 0 ? d : step * 0.55f - d; };
				Line kept;
				for (size_t i = 0; i < l.size(); ++i)
				{
					const P2 p = l[i], q = l[(i + 1) % l.size()];
					const float dp = in(p), dq = in(q);
					if (dp >= 0.0f)
						kept.push_back(p);
					if ((dp > 0.001f && dq < -0.001f) || (dp < -0.001f && dq > 0.001f))
						kept.push_back({ p.x + (q.x - p.x) * dp / (dp - dq), p.y + (q.y - p.y) * dp / (dp - dq) });
				}
				l = kept;
			}
			if (l.size() > 2)
				b.plaque({ 3.32f, y, z0 }, kOnFront, kUp, l, 0.05f);
		}
	};
	if (boards == 0)
		striped((r0 + r1) * 0.5f, r1 - r0, 2.8f, 4.9f);
	for (int i = 0; i < boards; ++i)
		striped(r0 + 1.6f + (r1 - r0 - 2.4f) * static_cast<float>(i) / static_cast<float>(boards - 1), 1.7f, 1.1f, 5.5f);
}
}

const std::vector<Design> &designsStreetProps()
{
	static const std::vector<Design> s_designs = {
		bright(1.49f, { "pestrtlamp", {}, {}, {}, lampVictorian, false, true, 512u }),
		bright(1.6f, { "pmlamp01", {}, {}, {}, lampFlame, false, true, 512u }),
		bright(1.0f, { "pastrtlamp", {}, {}, {}, lampAsian, false, true, 512u }),
		bright(1.11f, { "pmostrlmp", {}, {}, {}, lampOld, false, true, 512u }),
		bright(1.0f, { "pmstrtlamp", {}, {}, {}, lampTwoArms, false, true, 512u }),
		bright(1.14f, { "pmlitpol01", {}, {}, {}, [](Builder &b) { lampMotorway(b, false); }, false, true, 512u }),
		bright(1.17f, { "pmlitpol02", {}, {}, {}, [](Builder &b) { lampMotorway(b, true); }, false, true, 512u }),
		bright(1.04f, { "pattelpost", {}, {}, {}, telephonePole, false, true, 512u }),
		bright(1.98f, { "pastoplite", {}, {}, {}, [](Builder &b) { signalArm(b, { 0.78f, 0.48f, 0.15f, 0.5f }, { 0.70f, 0.48f, 0.13f, 0.5f }, true); }, false, true, 512u }),
		bright(1.23f, { "pestoplite", {}, {}, {}, [](Builder &b) { signalArm(b, { 0.60f, 0.58f, 0.56f, 0.6f, 0.2f }, kSignal, false); }, false, true, 512u }),
		bright(1.29f, { "pmstplit02", {}, {}, {}, signalPost, false, true, 512u }),
		bright(0.95f, { "pastrtsign", {}, {}, {}, signAsian, false, true, 512u }),
		bright(1.24f, { "pestrtsign", {}, {}, {}, signSpeed, false, true, 512u }),
		bright(1.35f, { "pmsign01", {}, {}, {}, [](Builder &b) { signOld(b, 29.7f, 0.55f, true, { { Yield, 17.8f }, { Barred, 9.6f } }); }, false, true, 512u }),
		bright(1.05f, { "pmsign02", {}, {}, {}, [](Builder &b) { signOld(b, 20.1f, 0.3f, false, { { Barred, 16.6f } }); }, false, true, 512u }),
		bright(1.33f, { "pmsign03", {}, {}, {}, [](Builder &b) { signOld(b, 30.8f, 0.55f, true, { { Panel, 17.4f }, { Panel, 12.6f } }); }, false, true, 512u }),
		bright(1.25f, { "pmsign04", {}, {}, {}, [](Builder &b) { signOld(b, 19.6f, 0.2f, false, { { Panel, 16.9f }, { Long, 12.2f } }); }, false, true, 512u }),
		bright(1.23f, { "pmrrcrarm", {}, {}, {}, railwayGate, false, true, 1024u }),
		bright(1.15f, { "pmrrsign", {}, {}, {}, railwaySign, false, true, 512u }),
		bright(1.09f, { "pechkpoint", {}, {}, {}, checkpointBar, false, true, 512u }),
		bright(1.21f, { "pmchkpnt", {}, {}, {}, tollbooth, false, true, 1024u }),
		bright(1.05f, { "pmhwysgn01", {}, {}, {}, motorwaySign, false, true, 1024u }),
		bright(1.41f, { "pmhwysgn02", {}, {}, {}, directionBoard, false, true, 1024u }),
		bright(0.94f, { "pmbillbrd03", {}, {}, {}, billboardCats, false, true, 1024u }),
		bright(0.91f, { "pmbillbrd04", {}, {}, {}, billboardJeans, false, true, 1024u }),
		bright(1.36f, { "paanwdgte02", {}, {}, {}, gateThree, false, true, 1024u }),
		bright(1.0f, { "pawdgate", {}, {}, {}, gateSmall, false, true, 1024u }),
		bright(1.26f, { "pabell", {}, {}, {}, giantBell, false, true, 1024u }),
		bright(1.04f, { "pachwell", {}, {}, {}, gardenWell, false, true, 512u }),
		bright(1.30f, { "pacnsgzbo", {}, {}, {}, gazeboAncient, false, true, 1024u }),
		bright(1.0f, { "padecbnnr", {}, {}, {}, bannerRed, false, true, 512u }),
		bright(1.86f, { "pachnlntn01", {}, {}, {}, lanternRound, false, true, 512u }),
		bright(1.24f, { "pachnlntn02", {}, {}, {}, lanternPalace, false, true, 512u }),
		bright(1.15f, { "pmjpnlntn", {}, {}, {}, lanternStone, false, true, 512u }),
		bright(1.18f, { "pawddock", {}, {}, {}, pondDock, false, true, 512u }),
		bright(1.0f, { "pattomb", {}, {}, {}, tomb, false, true, 512u }),
		bright(1.54f, { "pattombstn", {}, {}, {}, tombstone, false, true, 512u }),
		bright(0.96f, { "patlongtbl", {}, {}, {}, picnicTable, false, true, 512u }),
		bright(1.67f, { "pmbanner", {}, {}, {}, bannerBlack, false, true, 512u }),
		bright(1.47f, { "pabusstop", {}, {}, {}, busStopAsian, false, true, 512u }),
		bright(1.80f, { "pebusstop", {}, {}, {}, busStopTown, false, true, 1024u }),
		bright(1.83f, { "pavending", {}, {}, {}, [](Builder &b) { vending(b, true); }, false, true, 512u }),
		bright(0.63f, { "pevending", {}, {}, {}, [](Builder &b) { vending(b, false); }, false, true, 512u }),
		bright(1.83f, { "paphonboot", {}, {}, {}, phoneAsian, false, true, 512u }),
		bright(1.64f, { "pephonboot", {}, {}, {}, phoneTown, false, true, 512u }),
		bright(1.41f, { "pmpboothr", {}, {}, {}, [](Builder &b) { phoneOld(b, { 0.40f, 0.05f, 0.10f, 0.45f }, { 0.60f, 0.53f, 0.30f, 0.6f }, kSignWhite); }, false, true, 512u }),
		bright(0.94f, { "pmpboothy", {}, {}, {}, [](Builder &b) { phoneOld(b, { 0.58f, 0.56f, 0.03f, 0.45f }, { 0.60f, 0.61f, 0.50f, 0.6f }, kSignWhite); }, false, true, 512u }),
		bright(1.17f, { "pamailbox03", {}, {}, {}, [](Builder &b) { pillarBox(b, { 0.35f, 0.0f, 0.0f }, 1.4f, 8, 10.3f, 0.55f, { 0.46f, 0.13f, 0.045f, 0.65f, 0.0f, Plaster }, kAft, true); }, false, true, 256u }),
		bright(1.46f, { "pemailbox", {}, {}, {}, [](Builder &b) { pillarBox(b, {}, 2.2f, 6, 9.0f, 0.3f, { 0.48f, 0.085f, 0.065f, 0.5f, 0.0f, Plaster }, kFore, false); }, false, true, 256u }),
		bright(1.64f, { "pedumpst", {}, {}, {}, [](Builder &b) { dumpster(b, { 0.12f, 0.26f, 0.19f, 0.65f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, { 0.70f, 0.70f, 0.07f, 0.55f }, { 0.52f, 0.09f, 0.08f, 0.55f }); }, false, true, 512u }),
		bright(1.63f, { "pmdumpst04", {}, {}, {}, [](Builder &b) { dumpster(b, { 0.34f, 0.27f, 0.235f, 0.7f, 0.0f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, { 0.52f, 0.10f, 0.68f, 0.55f }, { 0.13f, 0.17f, 0.50f, 0.55f }); }, false, true, 512u }),
		bright(1.0f, { "pmbikerck", {}, {}, {}, bicycleRack, false, true, 512u }),
		bright(1.45f, { "pmprkbnch02", {}, {}, {}, parkBench, false, true, 512u }),
		bright(1.16f, { "pmprkmtr02", {}, {}, {}, parkingMeter, false, true, 256u }),
		bright(0.85f, { "pmpolbar", {}, {}, {}, policeFence, false, true, 512u }),
		bright(1.31f, { "pafoodcart", {}, {}, {}, cartWooden, false, true, 512u }),
		bright(1.33f, { "pefoodcart", {}, {}, {}, cartWhite, false, true, 512u }),
		bright(1.23f, { "pafrtstnd01", {}, {}, {}, standYellow, false, true, 512u }),
		bright(0.95f, { "pafrtstnd02", {}, {}, {}, standGrey, false, true, 512u }),
		bright(1.45f, { "pafrtstnd03", {}, {}, {}, standMat, false, true, 512u }),
		bright(1.62f, { "pajunkdlr", {}, {}, {}, junkDealerRed, false, true, 1024u }),
		bright(1.72f, { "pmjunkdlr", {}, {}, {}, junkDealerBlue, false, true, 512u }),
		bright(1.26f, { "pmopmarkv1", {}, {}, {}, marketTent, false, true, 512u }),
		bright(1.51f, { "pmopmarkv2", {}, {}, {}, marketBoxes, false, true, 512u }),
		bright(1.41f, { "pmopmarkv3", {}, {}, {}, marketSlope, false, true, 512u }),
		bright(1.10f, { "pmnewstnd1", {}, {}, {}, newsstand, false, true, 1024u }),
		bright(1.40f, { "pmcnvsshd", {}, {}, {}, sunCanvas, false, true, 512u }),
		bright(1.76f, { "pmcafeset", {}, {}, {}, cafeTable, false, true, 512u }),
		bright(1.37f, { "pmfountain3", {}, { "pmfountn03_d" }, {}, fountainRound, false, true, 512u }),
		bright(1.47f, { "pmfountain4", {}, { "pmfountn04_d" }, {}, fountainTiers, false, true, 1024u }),
		bright(1.43f, { "pmgazebo", {}, {}, {}, gazeboWhite, false, true, 512u }),
		bright(1.74f, { "pmpvilion", {}, {}, {}, pavilionLattice, false, true, 1024u }),
		bright(1.66f, { "pmfirepit", {}, {}, {}, firePit, false, true, 256u }),
		bright(1.50f, { "pmhedge01", {}, {}, {}, hedge, false, true, 256u }),
		bright(1.17f, { "pmlumber", {}, {}, {}, lumber, false, true, 512u }),
		bright(1.53f, { "pmmanhole", {}, {}, {}, manhole, false, true, 256u }),
		bright(1.40f, { "pmplanter02", {}, {}, {}, planterRound, false, true, 512u }),
		bright(1.47f, { "pmsmkstak", {}, {}, {}, smokestack, false, true, 1024u }),
		bright(1.73f, { "pmtrnfrmr02", {}, {}, {}, transformer, false, true, 512u }),
		bright(2.08f, { "pmtire01", {}, {}, {}, oldTyres, false, true, 256u }),
		bright(1.78f, { "pmtrshcn", {}, {}, {}, [](Builder &b) { prop(b, 0.14f); dustbin(b, 3.2f, 9.4f, false, { 0.50f, 0.48f, 0.47f, 0.55f, 0.1f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, false); }, false, true, 256u }),
		bright(1.81f, { "pmtrshcn02", {}, {}, {}, [](Builder &b) { prop(b, 0.16f); dustbin(b, 2.05f, 6.0f, false, { 0.47f, 0.46f, 0.46f, 0.55f, 0.1f, Plaster, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, false); }, false, true, 256u }),
		bright(1.40f, { "pmtrshcn02a", {}, {}, {}, [](Builder &b) { prop(b, 0.17f); dustbin(b, 1.13f, 3.2f, true, { 0.45f, 0.42f, 0.38f, 0.55f, 0.1f, Plaster }, false); }, false, true, 256u }),
		bright(1.18f, { "pmtrshcn02b", {}, {}, {}, [](Builder &b) { prop(b, 0.17f); dustbin(b, 1.02f, 3.4f, false, { 0.40f, 0.37f, 0.34f, 0.55f, 0.1f, Plaster }, true); }, false, true, 256u }),
		bright(1.59f, { "pmtrshpl01", {}, {}, {}, [](Builder &b) { rubbishHeap(b, 2); }, false, true, 512u }),
		bright(1.59f, { "pmtrshpl02", {}, {}, {}, [](Builder &b) { rubbishHeap(b, 9); }, false, true, 512u }),
		bright(1.0f, { "pmtrshpp01", {}, {}, {}, litterMany, false, true, 256u }),
		bright(1.14f, { "pmtrshpp02", {}, {}, {}, litterLarge, false, true, 256u }),
		bright(1.09f, { "pmtrshpp03", {}, {}, {}, litterPackets, false, true, 256u }),
		bright(1.29f, { "pmcone", {}, {}, {}, trafficCone, false, true, 256u }),
		bright(1.39f, { "pmfirehydrt", {}, {}, {}, [](Builder &b) { hydrant(b, { 0.60f, 0.54f, 0.05f, 0.55f, 0.0f, Plaster }, { 0.42f, 0.38f, 0.07f, 0.55f, 0.0f, Plaster }); }, false, true, 256u }),
		bright(2.09f, { "pmfirehydrt2", {}, {}, {}, [](Builder &b) { hydrant(b, { 0.52f, 0.06f, 0.05f, 0.55f, 0.0f, Plaster }, { 0.72f, 0.24f, 0.07f, 0.55f, 0.0f, Plaster }); }, false, true, 256u }),
		bright(1.51f, { "pmbarrcde", {}, {}, {}, trestle, false, true, 512u }),
		bright(1.12f, { "pmslide", {}, {}, {}, slide, false, true, 512u }),
		bright(1.36f, { "pmsprinklr", {}, {}, {}, sprinkler, false, true, 256u }),
		bright(0.83f, { "pmbomb", {}, {}, {}, bomb, false, true, 256u }),
		bright(1.49f, { "pmbrntrshpl", {}, {}, {}, burningDumpster, false, true, 512u }),
		bright(1.89f, { "pmbrnttrk", {}, {}, {}, burntPickup, false, true, 512u }),
		bright(1.13f, { "pmbarijunk1_d", {}, {}, {}, [](Builder &b) { burntCars(b, true); }, false, true, 1024u }),
		bright(1.30f, { "pmbarijunk2_d", {}, {}, {}, [](Builder &b) { burntCars(b, false); }, false, true, 1024u }),
		bright(1.38f, { "pmbarroad01", {}, {}, {}, [](Builder &b) { roadBlock(b, -20.4f, 23.6f, -14.5f, 14.1f, 3, 3, "PMBERM04", "BOX07"); }, false, true, 512u }),
		bright(1.36f, { "pmbarroad02", {}, {}, {}, [](Builder &b) { roadBlock(b, -29.7f, 33.2f, -21.4f, 23.5f, 5, 5, "PMBERM04", "BOX07"); }, false, true, 512u }),
		bright(1.39f, { "pmbarroad03", {}, {}, {}, [](Builder &b) { roadBlock(b, -29.7f, 33.2f, -21.4f, 23.5f, 2, 0, "PMBERM04", "BOX07"); }, false, true, 512u }),
	};
	return s_designs;
}

}
}
}
