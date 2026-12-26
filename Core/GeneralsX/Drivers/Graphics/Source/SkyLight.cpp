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

////////////////////////////////////////////////////////////////////////////////
// SkyLight.cpp: natural light (see SkyLight.h)
////////////////////////////////////////////////////////////////////////////////

#include "GraphicsDriver/SkyLight.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace GeneralsX
{
namespace Graphics
{

namespace
{

// The air: how much light it scatters or takes per metre at sea level (red, green, blue),
// and how fast it thins with height.
constexpr float kEarth = 6371000.0f;
constexpr float kRayleigh[3] = { 5.8e-6f, 13.5e-6f, 33.1e-6f };
constexpr float kRayleighHeight = 8000.0f;
constexpr float kDust = 6.0e-6f;
constexpr float kDustTaken = 7.0e-6f;
constexpr float kDustHeight = 1200.0f;
constexpr float kOzone[3] = { 0.65e-6f, 1.88e-6f, 0.085e-6f }; // what keeps dusk blue
constexpr float kOzoneDepth = 21000.0f;
constexpr float kPi = 3.14159265f;

float luma(const float c[3]) { return 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]; }
float sat(float x) { return std::clamp(x, 0.0f, 1.0f); }
float smooth(float a, float b, float x) { const float t = sat((x - a) / (b - a)); return t * t * (3.0f - 2.0f * t); }
float linear(float x) { return std::pow(std::max(x, 0.0f), 2.2f); }

// Air passed through on the way to the sun, as a multiple of the air straight above at sea
// level. x: earth radius and h: height, both in scale heights; c: cosine from straight up.
// (Schueler's approximation of the Chapman function; huge where the earth is in the way.)
float airTowards(float x, float h, float c)
{
	const float k = std::sqrt(x + h);
	if (c >= 0.0f)
		return k / (k * c + 1.0f) * std::exp(-h);
	const float x0 = std::sqrt(std::max(1.0f - c * c, 0.0f)) * (x + h);
	return 2.0f * std::sqrt(x0) * std::exp(std::min(x - x0, 40.0f)) - k / (1.0f - k * c) * std::exp(-h);
}

void sunThrough(float height, float c, float out[3])
{
	const float air = airTowards(kEarth / kRayleighHeight, height / kRayleighHeight, c);
	const float dust = airTowards(kEarth / kDustHeight, height / kDustHeight, c);
	const float ozone = std::min(airTowards(kEarth / kRayleighHeight, height / kRayleighHeight, std::max(c, 0.0f)) * std::exp(height / kRayleighHeight), 38.0f);
	for (int i = 0; i < 3; ++i)
		out[i] = std::exp(-std::min(kRayleigh[i] * kRayleighHeight * air + kDustTaken * kDustHeight * dust + kOzone[i] * kOzoneDepth * ozone, 80.0f));
}

void setLuma(float c[3], float wanted)
{
	const float l = std::max(luma(c), 1e-6f);
	for (int i = 0; i < 3; ++i)
		c[i] *= wanted / l;
}

// More or less colour, same brightness.
void colourful(float c[3], float amount)
{
	const float l = luma(c);
	for (int i = 0; i < 3; ++i)
		c[i] = std::max(l + (c[i] - l) * amount, l * 0.05f);
	setLuma(c, l);
}

// Leans a colour towards the map's own light, whose artists chose it.
void leanTowards(float c[3], const float map[3], float share)
{
	const float l = luma(c), m = std::max(luma(map), 1e-5f);
	for (int i = 0; i < 3; ++i)
		c[i] *= 1.0f + (map[i] / m - 1.0f) * share;
	setLuma(c, l);
}

} // namespace

void sunTransmittance(float sunHeight, float out[3])
{
	sunThrough(0.0f, sunHeight, out);
}

void skyRadiance(const float dir[3], float sunHeight, float out[3])
{
	const float sun[3] = { std::sqrt(std::max(1.0f - sunHeight * sunHeight, 0.0f)), 0.0f, sunHeight };
	const float up = std::max(dir[2], 0.0f);
	const float cosSun = std::clamp(dir[0] * sun[0] + dir[1] * sun[1] + dir[2] * sun[2], -1.0f, 1.0f);
	const float phaseAir = 3.0f / (16.0f * kPi) * (1.0f + cosSun * cosSun);
	constexpr float g = 0.72f;
	const float phaseDust = (1.0f - g * g) / (4.0f * kPi * std::pow(1.0f + g * g - 2.0f * g * cosSun, 1.5f));
	constexpr float phaseAll = 1.0f / (4.0f * kPi);
	// From the ground to the top of the air, in steps that grow with distance.
	const float top = kEarth + 60000.0f;
	const float far = -kEarth * up + std::sqrt(kEarth * kEarth * up * up + top * top - kEarth * kEarth);
	constexpr int kSteps = 14;
	float seen[3] = {}, depth[3] = {}, before = 0.0f;
	for (int s = 0; s < kSteps; ++s)
	{
		const float e = static_cast<float>(s + 1) / kSteps;
		const float end = far * e * e * e;
		const float t = 0.5f * (before + end), dt = end - before;
		before = end;
		const float r = std::sqrt(kEarth * kEarth + 2.0f * kEarth * t * up + t * t);
		const float height = r - kEarth;
		// The sun's height as seen from there: the ground curves away under the ray.
		const float along = std::sqrt(std::max(1.0f - up * up, 0.0f));
		const float flat = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1]);
		const float fx = (flat > 1e-5f) ? dir[0] / flat : 0.0f;
		const float c = std::clamp((sun[0] * fx * along * t + sun[2] * (kEarth + up * t)) / r, -1.0f, 1.0f);
		float light[3];
		sunThrough(height, c, light);
		const float air = std::exp(-height / kRayleighHeight), dust = std::exp(-height / kDustHeight);
		for (int i = 0; i < 3; ++i)
		{
			const float takes = kRayleigh[i] * air + kDustTaken * dust;
			depth[i] += 0.5f * takes * dt;
			const float through = std::exp(-depth[i]);
			depth[i] += 0.5f * takes * dt;
			// Light scattered more than once arrives from all around, less reddened.
			const float again = 0.45f * phaseAll * std::sqrt(light[i]);
			seen[i] += through * dt * (kRayleigh[i] * air * (phaseAir * light[i] + again) + kDust * dust * (phaseDust * light[i] + again));
		}
	}
	for (int i = 0; i < 3; ++i)
		out[i] = seen[i];
}

void makeSkyPicture(float sunHeight, std::vector<float> &rgba)
{
	rgba.resize(static_cast<size_t>(kSkyPictureWidth) * kSkyPictureHeight * 4u);
	float mean = 0.0f;
	size_t at = 0u;
	for (int y = 0; y < kSkyPictureHeight; ++y)
	{
		const float v = static_cast<float>(y) / (kSkyPictureHeight - 1);
		const float z = v * v;
		for (int x = 0; x < kSkyPictureWidth; ++x, at += 4u)
		{
			const float a = kPi * static_cast<float>(x) / (kSkyPictureWidth - 1);
			const float h = std::sqrt(std::max(1.0f - z * z, 0.0f));
			const float dir[3] = { h * std::cos(a), h * std::sin(a), z };
			skyRadiance(dir, sunHeight, &rgba[at]);
			rgba[at + 3u] = sunHeight;
			mean += luma(&rgba[at]);
		}
	}
	mean /= static_cast<float>(kSkyPictureWidth * kSkyPictureHeight);
	// The eye opens up as the sky fades: most of the change in brightness is evened out.
	const float scale = 0.36f / std::max(std::pow(mean, 0.82f) * std::pow(0.07f, 0.18f), 1e-6f);
	const float dusk = 1.0f - smooth(-0.02f, 0.12f, sunHeight);
	const float afterglow[3] = { 0.045f, 0.065f, 0.15f };
	for (size_t i = 0u; i < rgba.size(); i += 4u)
	{
		float pixel[3] = { rgba[i], rgba[i + 1u], rgba[i + 2u] };
		colourful(pixel, 1.3f);
		for (int c = 0; c < 3; ++c)
		{
			// Opposite a set sun the sky still glows blue from the air high above.
			const float b = pixel[c] * scale + dusk * afterglow[c];
			rgba[i + c] = b / (1.0f + 0.25f * b); // the glow round the sun stays short of glaring
		}
	}
}

void mapLight(const MapLights &map, const float n[3], float out[3])
{
	for (int c = 0; c < 3; ++c)
	{
		float sum = map.ambient[c];
		for (int i = 0; i < std::min(map.count, kMaxMapLights); ++i)
			sum += map.diffuse[i][c] * std::max(n[0] * map.toward[i][0] + n[1] * map.toward[i][1] + n[2] * map.toward[i][2], 0.0f);
		out[c] = linear(std::min(sum, 1.0f));
	}
}

void skyFill(const NaturalLight &light, const float n[3], float out[3])
{
	const float h = n[0] * light.azimuth[0] + n[1] * light.azimuth[1];
	const float s = -n[0] * light.azimuth[1] + n[1] * light.azimuth[0];
	const float *vertical = (n[2] >= 0.0f) ? light.fill.up : light.fill.down;
	const float *facing = (h >= 0.0f) ? light.fill.toward : light.fill.away;
	for (int c = 0; c < 3; ++c)
		out[c] = n[2] * n[2] * vertical[c] + h * h * facing[c] + s * s * light.fill.side[c];
}

NaturalLight makeNaturalLight(const MapLights &map, float sunHeight, float overcast, float colour)
{
	NaturalLight o;
	overcast = sat(overcast);
	colour = (colour > 1.0f) ? 1.0f + 0.6f * (colour - 1.0f) : colour;
	const int lights = std::clamp(map.count, 1, kMaxMapLights);
	for (int i = 0; i < 3; ++i)
		o.toward[i] = map.toward[0][i];
	const float flatLen = std::sqrt(o.toward[0] * o.toward[0] + o.toward[1] * o.toward[1]);
	o.azimuth[0] = (flatLen > 1e-4f) ? o.toward[0] / flatLen : 1.0f;
	o.azimuth[1] = (flatLen > 1e-4f) ? o.toward[1] / flatLen : 0.0f;

	// How far into the night: from sunset the moon takes over.
	const float night = 1.0f - smooth(-0.16f, 0.02f, sunHeight);
	const float twilight = std::exp(-std::pow((sunHeight + 0.05f) / 0.075f, 2.0f));

	// The sky's light on surfaces facing each way, with the ground lit by sun and sky below.
	float sunAir[3], noon[3];
	sunTransmittance(std::max(sunHeight, 0.09f), sunAir); // (the last red minutes would drown every other colour)
	sunTransmittance(0.9f, noon);
	std::array<std::array<float, 3>, 5> faces = {};
	const float facing[5][3] = { { 0, 0, 1 }, { 0, 0, -1 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 } };
	float horizon[3] = {};
	constexpr int kRings = 6, kRound = 12;
	float weight[5] = {};
	std::array<std::array<float, 3>, kRings * kRound> sky;
	std::array<std::array<float, 3>, kRings * kRound> where;
	for (int r = 0; r < kRings; ++r)
		for (int a = 0; a < kRound; ++a)
		{
			const int k = r * kRound + a;
			const float z = (static_cast<float>(r) + 0.5f) / kRings, h = std::sqrt(1.0f - z * z);
			const float turn = 2.0f * kPi * (static_cast<float>(a) + 0.5f) / kRound;
			where[k] = { h * std::cos(turn), h * std::sin(turn), z };
			skyRadiance(where[k].data(), std::max(sunHeight, -0.12f), sky[k].data()); // (no light left to measure below that)
			if (r == 0)
				for (int c = 0; c < 3; ++c)
					horizon[c] += sky[k][c];
			for (int c = 0; c < 3; ++c)
				faces[0][c] += sky[k][c] * z;
			weight[0] += z;
		}
	for (int c = 0; c < 3; ++c)
		faces[0][c] *= kPi / weight[0];
	const float earth[3] = { 0.26f, 0.21f, 0.15f };
	float ground[3];
	for (int c = 0; c < 3; ++c)
		ground[c] = earth[c] * (sunAir[c] * std::max(sunHeight, 0.0f) + faces[0][c]) / kPi;
	for (int f = 1; f < 5; ++f)
	{
		for (int k = 0; k < kRings * kRound; ++k)
		{
			const float up = where[k][0] * facing[f][0] + where[k][1] * facing[f][1] + where[k][2] * facing[f][2];
			const float below = where[k][0] * facing[f][0] + where[k][1] * facing[f][1] - where[k][2] * facing[f][2];
			for (int c = 0; c < 3; ++c)
				faces[f][c] += sky[k][c] * std::max(up, 0.0f) + ground[c] * std::max(below, 0.0f);
			weight[f] += std::max(up, 0.0f) + std::max(below, 0.0f);
		}
		for (int c = 0; c < 3; ++c)
			faces[f][c] *= kPi / weight[f];
	}

	// White is what the sun gives high in the sky, a little short of it so noon stays warm.
	const float moonlight[3] = { 0.52f, 0.8f, 1.22f };
	const float nightSky[3] = { 0.36f, 0.72f, 1.5f };
	const float duskSky[3] = { 0.72f, 0.78f, 1.45f }; // the high air is still lit when the ground is not
	const float clouded[3] = { 0.95f, 1.0f, 1.09f };
	const float blue = std::max(0.75f * twilight, 0.45f * (1.0f - smooth(0.12f, 0.4f, sunHeight)));
	float sun[3];
	for (int c = 0; c < 3; ++c)
		sun[c] = sunAir[c] / std::pow(noon[c], 0.7f);
	setLuma(sun, 1.0f);
	const float upLuma = std::max(luma(faces[0].data()), 1e-7f);
	for (int f = 0; f < 5; ++f)
	{
		for (int c = 0; c < 3; ++c)
			faces[f][c] /= upLuma;
		// By night, and under cloud, the sky's light is more even.
		const float l = luma(faces[f].data());
		const float even = (f == 0) ? 1.0f : ((f == 1) ? 0.3f : 0.62f);
		for (int c = 0; c < 3; ++c)
		{
			faces[f][c] += (duskSky[c] / luma(duskSky) * l - faces[f][c]) * blue * ((f == 2) ? 0.45f : 1.0f);
			faces[f][c] += (nightSky[c] / luma(nightSky) * even - faces[f][c]) * night;
			faces[f][c] += (clouded[c] / luma(clouded) * (l + (even - l) * 0.6f) - faces[f][c]) * overcast * 0.75f;
		}
	}
	for (int c = 0; c < 3; ++c)
	{
		sun[c] += (moonlight[c] / luma(moonlight) - sun[c]) * night;
		sun[c] += (clouded[c] - sun[c]) * overcast * 0.6f;
	}

	// The map's own colours lean it their way.
	float mapSun[3], mapAmbient[3];
	for (int c = 0; c < 3; ++c)
	{
		mapSun[c] = linear(map.diffuse[0][c]);
		mapAmbient[c] = linear(map.ambient[c]);
	}
	leanTowards(sun, mapSun, 0.25f); // (an evening map is orange already: gold, not red)
	colourful(sun, 0.85f * colour);
	for (auto &f : faces)
	{
		leanTowards(f.data(), mapAmbient, 0.3f);
		colourful(f.data(), 0.85f * colour);
	}

	// Brightness: open ground in the sun stays as the map has it, whatever share is the sky's.
	const float upward[3] = { 0.0f, 0.0f, 1.0f };
	const float sunUp = std::max(o.toward[2], 0.15f);
	float open[3], shaded[3];
	mapLight(map, upward, open);
	MapLights noSun = map;
	noSun.diffuse[0][0] = noSun.diffuse[0][1] = noSun.diffuse[0][2] = 0.0f;
	noSun.count = lights;
	mapLight(noSun, upward, shaded);
	const float openLuma = std::max(luma(open), 1e-4f);
	float share = std::clamp(luma(shaded) / openLuma * 1.12f, 0.2f, 0.75f);
	share = std::max(share, 0.72f * twilight);
	share += (0.82f - share) * overcast * 0.8f;
	const float skyLuma = share * openLuma;
	for (int c = 0; c < 3; ++c)
		o.sun[c] = sun[c] * (1.0f - share) * openLuma / sunUp;
	// Walls in shade never fall below what the map's ambient light gave them.
	const float walls[4][3] = { { 0, 0, -1 }, { o.azimuth[0], o.azimuth[1], 0 }, { -o.azimuth[0], -o.azimuth[1], 0 }, { -o.azimuth[1], o.azimuth[0], 0 } };
	float lift = 1.0f;
	for (int w = 1; w < 4; ++w)
	{
		float was[3];
		mapLight(noSun, walls[w], was);
		lift = std::max(lift, luma(was) / std::max(skyLuma * luma(faces[w + 1].data()), 1e-5f));
	}
	lift = std::min(lift, 2.5f);
	float *slots[5] = { o.fill.up, o.fill.down, o.fill.toward, o.fill.away, o.fill.side };
	for (int f = 0; f < 5; ++f)
		for (int c = 0; c < 3; ++c)
			slots[f][c] = faces[f][c] * skyLuma * ((f == 0) ? 1.0f : lift);

	const float nightAir[3] = { 0.36f, 0.52f, 1.0f };
	const float most = std::max({ horizon[0], horizon[1], horizon[2], 1e-7f });
	for (int c = 0; c < 3; ++c)
	{
		o.horizon[c] = horizon[c] / most;
		o.horizon[c] += (duskSky[c] / duskSky[2] - o.horizon[c]) * 0.55f * twilight; // all round, not only where the sun set
		o.horizon[c] += (nightAir[c] - o.horizon[c]) * night;
	}
	return o;
}

} // namespace Graphics
} // namespace GeneralsX
