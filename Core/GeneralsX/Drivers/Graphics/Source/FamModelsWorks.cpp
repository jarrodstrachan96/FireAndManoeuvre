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

// FILE: FamModelsWorks.cpp /////////////////////////////////////////////////////////
// Fire & Manoeuvre: building sites, cranes and scaffolds of every side, and what weapons throw; see FamModel.h.
/////////////////////////////////////////////////////////////////////////////////

// GeneralsX @feature Jarrod Strachan 23/12/2026 New models: building sites, cranes and scaffolds of every side, and what weapons throw.
#include "FamModelKitBuildings.h"
#include "FamModelKitChina.h"
#include "FamModelKitGLA.h"
#include "FamModelKitVehicles.h"

namespace GeneralsX
{
namespace Graphics
{
namespace FamModel
{
namespace
{
// What stands about on a building site, by a letter: P concrete pipes, T timber, L logs, G girders,
// S planks, K bricks, C crate, N container, M cabin, E generator, W fuel trailer, B boxes, H stones,
// F a fire pit, O oil tank, D tent, J drum of cable, R the crane's foot, Y its engine house, Z its
// post, A lamps on the corners, Q posters on the fence, X trodden ground. at: x, y, height above the
// fence's foot; turned to the left, in degrees.
struct Thing { const char *joint; char what; short x, y, z, turn; };
struct Site
{
	char side;    // a USA, n China, u GLA
	char open;    // which front corner is open: L left, R right
	const char *joint; // the fence's
	float x0, x1, y0, y1, z, across, along; // the fence: along the front as far as y = across, down the open side as far as x = along
	std::vector<Thing> things;
};
struct Crane { V3 foot, turn, mast, pivot, stay, rope, hook, rear, weight, way, up; }; // where its joints rest; the jib's way and which way up it is
struct Cage { const char *joint; char what; float x0, x1, y0, y1, z0, z1; }; // c: scaffolding, f: floor, o: round floor
struct Frame { char side; std::vector<Cage> cages; };

const Site s_arfrccmdUSA = { 'a', 'R', "LINE03", -133.1f, 130.3f, -88.1f, 94.4f, 0.0f, 3.0f, -19.0f, {
	{ "PMCONSUP08", 'P', -118, 40, 0, 87 }, { "PMCONSUP07", 'T', 113, 74, 0, 72 }, { "PMCONSUP06", 'L', 51, -61, 0, 6 }, { "PMCONSUP05", 'K', -5, 84, 0, 24 }, { "PMCONSUP04", 'G', -125, 3, 0, 87 },
	{ "PMCONSUP03", 'L', -58, 83, 0, 60 }, { "PMCONSUP02", 'P', 96, 42, 0, 51 }, { "PMCONSUP01", 'T', -118, 77, 0, 6 }, { "BOX01", 'M', -123, -58, 0, 90 }, { "BOX02", 'N', 76, 78, 0, 0 },
	{ "BOX02", 'W', 28, 85, 0, 0 }, { "BOX02", 'E', 117, 21, 0, 0 }, { "BOX02", 'A', 0, 0, 0, 0 }, { "BOX00", 'C', 76, 57, 0, 36 }, { "BOX71", 'Z', -21, -87, 1, 0 }, { "BOX70", 'Y', -20, -86, 4, 90 },
	{ "BOX09", 'R', -27, -86, 0, 90 } } };
const Site s_barracksUSA = { 'a', 'L', "LINE03", -69.2f, 81.8f, -70.7f, 59.2f, -40.0f, 7.0f, 17.0f, {
	{ "FLOOD LIGHTS", 'A', 0, 0, 0, 0 }, { "PMCONSUP10", 'G', 75, -42, 0, 84 }, { "PMCONSUP08", 'C', 31, 49, 0, 35 }, { "PMCONSUP08", 'N', -8, 51, 0, 0 }, { "PMCONSUP08", 'G', 44, 50, 0, 80 },
	{ "PMCONSUP08", 'G', 30, 61, 0, -12 }, { "PMCONSUP08", 'W', 62, -63, 0, 0 }, { "PMCONSUP08", 'E', 32, -65, 0, 0 }, { "PMCONSUP08", 'M', 2, -62, 0, 0 }, { "PMCONSUP08", 'P', -20, -62, 0, -14 },
	{ "PMCONSUP08", 'P', -61, 20, 0, 90 }, { "PMCONSUP08", 'L', -48, -66, 0, 35 }, { "PMCONSUP08", 'T', -58, -35, 0, 80 }, { "PMCONSUP05", 'K', 72, -12, 0, 66 }, { "BOX70", 'Y', 83, 33, 4, 0 },
	{ "BOX09", 'R', 82, 26, 0, 0 } } };
const Site s_btcmdhqUSA = { 'a', 'L', "LINE03", -74.4f, 75.9f, -85.8f, 87.3f, -44.1f, 6.5f, 16.0f, {
	{ "PMCONSUP09", 'G', 8, -78, 0, 12 }, { "PMCONSUP08", 'P', -21, -76, 0, 0 }, { "PMCONSUP07", 'T', -63, 74, 0, 90 }, { "PMCONSUP07", 'W', 12, 76, 0, 0 }, { "PMCONSUP07", 'E', -19, 74, 0, 0 },
	{ "PMCONSUP06", 'L', -69, 4, 0, 90 }, { "PMCONSUP05", 'K', 67, -13, 0, 66 }, { "PMCONSUP03", 'L', -49, -77, 0, 30 }, { "PMCONSUP02", 'P', -64, 31, 0, 90 }, { "BOX01", 'C', 64, -62, 0, 0 },
	{ "BOX01", 'M', 57, -75, 0, 0 }, { "BOX02", 'N', -68, -45, 0, 90 }, { "BOX00", 'C', 37, -78, 0, 0 }, { "BOX70", 'Y', 59, 36, 4, 0 }, { "BOX09", 'R', 59, 29, 0, 0 } } };
const Site s_patriotUSA = { 'a', 'R', "LINE03", -11.7f, 23.5f, -18.9f, 13.7f, -21.5f, -10.0f, 8.0f, { } };
const Site s_pwrplantUSA = { 'a', 'L', "LINE03", -44.2f, 44.3f, -51.3f, 52.7f, -41.1f, 5.0f, 16.0f, {
	{ "PMCONSUP10", 'G', 35, -9, 0, 84 }, { "PMCONSUP06", 'L', -33, 39, 0, 3 }, { "PMCONSUP03", 'L', -37, -43, 0, 51 }, { "PMCONSUP02", 'P', -36, 20, 0, 90 }, { "PMCONSUP02", 'A', 0, 0, 0, 0 },
	{ "BOX01", 'M', 19, -42, 0, 0 }, { "BOX00", 'W', 4, 42, 0, 0 }, { "BOX00", 'C', -18, 43, 0, 0 }, { "BOX00", 'E', -11, -41, 0, 0 }, { "BOX70", 'Y', 39, 25, 4, 0 }, { "BOX09", 'R', 38, 18, 0, 0 } } };
const Site s_sdilinkUSA = { 'a', 'L', "LINE03", -66.2f, 85.3f, -46.2f, 54.9f, -41.0f, 3.0f, 17.0f, {
	{ "PMCONSUP12", 'W', -23, 41, 0, 0 }, { "PMCONSUP12", 'E', -54, 41, 0, 0 }, { "PMCONSUP09", 'G', 74, -17, 0, 90 }, { "PMCONSUP08", 'P', -21, -39, 0, 0 }, { "PMCONSUP06", 'L', -59, -16, 0, 69 },
	{ "PMCONSUP04", 'G', 7, 44, 0, 9 }, { "PMCONSUP03", 'L', 4, -23, 0, 63 }, { "BOX01", 'M', 47, -38, 0, 0 }, { "BOX01", 'A', 0, 0, 0, 0 }, { "BOX00", 'C', 30, 43, 0, 36 },
	{ "BOX70", 'Y', 77, 33, 4, 0 }, { "BOX09", 'R', 77, 26, 0, 0 } } };
const Site s_strategyUSA = { 'a', 'L', "LINE03", -83.2f, 84.3f, -69.5f, 61.5f, -34.6f, 6.0f, 17.0f, {
	{ "FLOOD LIGHTS", 'A', 0, 0, 0, 0 }, { "PMCONSUP10", 'G', -78, -21, 0, 84 }, { "PMCONSUP09", 'G', 48, 52, 0, 30 }, { "PMCONSUP07", 'T', -69, 49, 0, 90 }, { "PMCONSUP07", 'W', -7, 52, 0, 0 },
	{ "PMCONSUP07", 'E', -37, 51, 0, 0 }, { "PMCONSUP05", 'K', 79, -13, 0, 90 }, { "PMCONSUP03", 'L', -74, -52, 0, 12 }, { "PMCONSUP02", 'P', -77, 25, 0, 90 }, { "BOX01", 'M', 62, -59, 0, 0 },
	{ "BOX02", 'N', -1, -61, 0, 0 }, { "BOX00", 'C', 27, 53, 0, 36 }, { "BOX09", 'R', 84, 21, 0, 0 } } };
const Site s_supdropUSA = { 'a', 'R', "LINE03", -32.8f, 31.6f, -32.9f, 32.6f, -21.5f, -11.0f, 9.0f, {
	{ "FLOOD LIGHTS", 'A', 0, 0, 0, 0 } } };
const Site s_supplyctUSA = { 'a', 'L', "LINE03", -68.6f, 73.8f, -63.1f, 65.0f, -41.0f, 6.0f, 17.0f, {
	{ "PMCONSUP12", 'W', -23, 55, 0, 0 }, { "PMCONSUP12", 'E', -54, 55, 0, 0 }, { "PMCONSUP10", 'G', 17, -55, 0, 0 }, { "PMCONSUP09", 'G', 65, -17, 0, 90 }, { "PMCONSUP08", 'P', -53, -54, 0, 0 },
	{ "PMCONSUP06", 'L', -59, -16, 0, 69 }, { "PMCONSUP03", 'L', -22, -56, 0, 63 }, { "PMCONSUP02", 'P', -58, 21, 0, 90 }, { "BOX01", 'M', 57, -53, 0, 0 }, { "BOX00", 'C', 30, 55, 0, 36 },
	{ "BOX70", 'Y', 66, 33, 4, 0 }, { "BOX09", 'R', 66, 26, 0, 0 } } };
const Site s_warfactUSA = { 'a', 'L', "LINE03", -67.5f, 74.5f, -85.3f, 79.5f, -40.5f, 8.0f, 18.0f, {
	{ "PMCONSUP07", 'W', 65, -40, 0, 90 }, { "PMCONSUP07", 'E', 65, -71, 0, 90 }, { "PMCONSUP05", 'K', 65, -13, 0, 66 }, { "PMCONSUP04", 'G', 1, 73, 0, 18 }, { "PMCONSUP03", 'L', -49, -75, 0, 30 },
	{ "PMCONSUP02", 'P', -58, 31, 0, 90 }, { "PMCONSUP01", 'T', -58, -33, 0, 84 }, { "BOX01", 'M', 19, -76, 0, 0 }, { "BOX02", 'N', -45, 69, 0, 0 }, { "BOX02", 'A', 0, 0, 0, 0 },
	{ "BOX00", 'C', 30, 71, 0, 36 }, { "BOX71", 'Z', 70, 51, 1, 0 }, { "BOX70", 'Y', 70, 52, 4, 0 }, { "CYLINDER01", 'U', 70, 44, 0, 90 }, { "BOX09", 'R', 70, 44, 0, 0 } } };
const Site s_airfieldChina = { 'n', 'L', "LINE03", -104.3f, 95.8f, -91.5f, 95.8f, -20.9f, 11.0f, 16.0f, {
	{ "OBJECT08", 'Q', 0, 0, 0, 0 }, { "BOX710", 'C', -91, 80, 0, 0 }, { "BOX02", 'N', -9, 86, 0, 0 }, { "BOX00", 'C', -76, 81, 0, 6 }, { "PMCONSUP08", 'P', 24, -82, 0, 90 },
	{ "PMCONSUP06", 'L', -52, 64, 0, 51 }, { "PMCONSUP05", 'K', -91, 35, 0, 66 }, { "PMCONSUP02", 'P', -63, 49, 0, 3 }, { "PMCONSUP21", 'G', -53, 80, 0, 0 }, { "CARGOBOXES01", 'B', -88, 60, 0, 78 },
	{ "PMCONSUP12", 'S', -51, -82, 0, 12 }, { "PMCONSUP11", 'T', -92, -77, 0, 15 }, { "BOX09", 'R', 78, 45, 0, 0 }, { "BOX70", 'Y', 78, 53, 4, 0 }, { "CARGOBOXES", 'B', 52, 87, 0, 6 },
	{ "PMCONSUP10", 'I', 28, 81, 0, 0 }, { "PMCONSUP07", 'T', 79, -80, 0, 18 }, { "PMCONSUP22", 'S', 50, -83, 0, 12 }, { "PMCONSUP03", 'L', -26, -81, 0, 84 } } };
const Site s_barracksChina = { 'n', 'R', "LINE03", -45.8f, 60.4f, -55.7f, 62.7f, -21.3f, -6.0f, 25.0f, {
	{ "SPHERE01", 'H', 46, 51, 0, 0 }, { "POSTERS", 'Q', 0, 0, 0, 0 }, { "PMCONSUP06", 'L', -34, -51, 0, 0 }, { "PMCONSUP02", 'P', -29, 55, 0, 3 }, { "PMCONSUP21", 'G', 18, 55, 0, 0 },
	{ "CARGOBOXES01", 'B', 46, 27, 0, 78 }, { "BOX09", 'R', 52, -48, 0, 0 }, { "BOX70", 'Y', 53, -41, 4, 0 }, { "CARGOBOXES", 'B', 51, 37, 0, 6 }, { "PMCONSUP10", 'I', -9, -52, 0, 0 },
	{ "PMCONSUP07", 'T', 50, 9, 0, 87 }, { "PMCONSUP22", 'S', -5, 55, 0, 12 }, { "PMCONSUP03", 'L', -42, 25, 0, 87 } } };
const Site s_bunkerChina = { 'n', 'L', "LINE03", -27.9f, 30.4f, -28.9f, 28.8f, -21.5f, 5.0f, 7.0f, {
	{ "POSTERS", 'Q', 0, 0, 0, 0 }, { "BOX09", 'R', 9, 48, 0, 90 }, { "BOX70", 'Y', 1, 48, 4, 90 }, { "BOX71", 'Z', 2, 49, 1, 0 } } };
const Site s_conyardChina = { 'n', 'L', "LINE03", -81.2f, 82.6f, -85.8f, 84.2f, -20.9f, 10.0f, 20.0f, {
	{ "CRATE", 'C', 74, -34, 0, 0 }, { "PIT01", 'F', 74, 16, 0, 0 }, { "PIT", 'F', -12, -78, 0, 0 }, { "ROCK", 'H', -69, 71, 0, 0 }, { "OBJECT08", 'Q', 0, 0, 0, 0 }, { "BOX710", 'C', -46, 72, 0, 36 },
	{ "BOX00", 'C', -73, -22, 0, 27 }, { "PMCONSUP08", 'P', -71, -72, 0, 87 }, { "PMCONSUP06", 'L', -3, 70, 0, 51 }, { "PMCONSUP05", 'K', -70, -47, 0, 66 }, { "PMCONSUP02", 'P', -72, 6, 0, 90 },
	{ "PMCONSUP21", 'G', 13, 78, 0, 0 }, { "CARGOBOXES01", 'B', 44, 74, 0, 78 }, { "PMCONSUP12", 'S', -41, -77, 0, 15 }, { "PMCONSUP11", 'T', -70, 30, 0, 81 }, { "BOX09", 'R', 71, 55, 0, 0 },
	{ "BOX70", 'Y', 72, 62, 4, 0 }, { "BOX71", 'Z', 72, 62, 1, 0 }, { "CARGOBOXES", 'B', 51, -77, 0, 6 }, { "PMCONSUP10", 'I', 28, -76, 0, 0 }, { "PMCONSUP07", 'T', 70, -73, 0, 18 },
	{ "PMCONSUP22", 'S', -21, 70, 0, 12 }, { "PMCONSUP03", 'L', 8, -79, 0, 30 } } };
const Site s_gattlingChina = { 'n', 'R', "LINE03", -11.7f, 23.5f, -18.9f, 13.7f, -21.5f, -10.0f, 8.0f, {
	{ "POSTERS", 'Q', 0, 0, 0, 0 } } };
const Site s_nmissleChina = { 'n', 'L', "LINE03", -60.3f, 60.7f, -68.9f, 60.7f, -21.3f, 1.0f, 12.0f, {
	{ "SPHERE01", 'H', 23, 18, 0, 0 }, { "POSTERS", 'Q', 0, 0, 0, 0 }, { "PMCONSUP24", 'L', -54, 34, 0, 90 }, { "PMCONSUP23", 'I', 3, -63, 0, 0 }, { "BOX710", 'C', 58, 31, 0, 36 },
	{ "BOX02", 'N', -54, -39, 0, 90 }, { "BOX00", 'C', -53, 51, 0, 6 }, { "PMCONSUP08", 'P', 31, -63, 0, 0 }, { "PMCONSUP06", 'L', 56, -57, 0, 90 }, { "PMCONSUP02", 'P', 16, 48, 0, 87 },
	{ "PMCONSUP21", 'G', -55, 3, 0, 90 }, { "CARGOBOXES01", 'B', 48, 21, 0, 9 }, { "BOX09", 'R', 56, 51, 0, 90 }, { "BOX70", 'Y', 49, 52, 4, 90 }, { "CARGOBOXES", 'B', 64, 14, 0, 84 },
	{ "PMCONSUP10", 'I', 57, -32, 0, 90 }, { "PMCONSUP07", 'T', 52, 9, 0, 87 }, { "PMCONSUP22", 'S', 40, 27, 0, 66 }, { "PMCONSUP03", 'L', -20, -65, 0, 3 } } };
const Site s_pcenterChina = { 'n', 'R', "LINE03", -40.3f, 68.9f, -63.9f, 71.4f, -21.3f, 15.0f, 23.0f, {
	{ "SPHERE01", 'H', 51, 57, 0, 0 }, { "POSTERS", 'Q', 0, 0, 0, 0 }, { "CARGOBOXES02", 'B', 41, -54, 0, 15 }, { "BOX710", 'C', 45, -4, 0, 3 }, { "BOX02", 'N', 61, 9, 0, 90 },
	{ "BOX00", 'C', 45, 17, 0, 30 }, { "PMCONSUP08", 'P', 58, 38, 0, 0 }, { "CARGOBOXES01", 'B', 42, 38, 0, 78 }, { "BOX09", 'R', 58, -48, 0, 0 }, { "BOX70", 'Y', 58, -41, 4, 0 } } };
const Site s_ptowerChina = { 'n', 'R', "LINE03", -11.3f, 39.5f, -27.0f, 20.1f, -20.9f, 99.0f, 27.0f, {
	{ "POSTERS", 'Q', 0, 0, 0, 0 }, { "PMCONSUP21", 'G', 1, 15, 0, 0 }, { "BOX09", 'R', 26, -16, 0, 0 }, { "BOX70", 'Y', 27, -9, 4, 0 }, { "CARGOBOXES", 'B', 11, -15, 0, 6 },
	{ "PMCONSUP10", 'I', 1, -22, 0, 0 }, { "PMCONSUP03", 'L', -2, -15, 0, 3 } } };
const Site s_pwrplantChina = { 'n', 'L', "LINE03", -34.8f, 52.6f, -54.9f, 42.5f, 0.0f, 3.5f, 7.0f, {
	{ "POSTERS", 'Q', 0, 0, 0, 0 }, { "BOX02", 'N', -5, -46, 0, 0 }, { "PMCONSUP08", 'P', 7, 34, 0, 0 }, { "PMCONSUP06", 'L', 10, -38, 0, 0 }, { "PMCONSUP02", 'P', -20, 34, 0, 3 },
	{ "PMCONSUP21", 'G', 39, 16, 0, 0 }, { "CARGOBOXES01", 'B', 24, 32, 0, 78 }, { "BOX09", 'R', 41, -40, 0, 0 }, { "BOX70", 'Y', 41, -33, 4, 0 }, { "CARGOBOXES", 'B', -26, -37, 0, 78 },
	{ "PMCONSUP10", 'I', 40, 2, 0, 27 }, { "PMCONSUP07", 'T', 39, 30, 0, 78 }, { "PMCONSUP03", 'L', -28, -22, 0, 87 } } };
const Site s_supcentChina = { 'n', 'R', "LINE03", -68.7f, 64.3f, -67.0f, 60.3f, -20.9f, -10.0f, 18.0f, {
	{ "BOX1059", 'C', -61, -59, 0, 0 }, { "PMCONSUP24", 'I', -61, 3, 0, 84 }, { "SPHERE01", 'H', 29, -58, 0, 0 }, { "POSTERS", 'Q', 0, 0, 0, 0 }, { "PMCONSUP23", 'S', -16, 50, 0, 27 },
	{ "BOX710", 'C', 55, 27, 0, 0 }, { "BOX02", 'n', -5, -59, 0, 0 }, { "BOX00", 'C', 54, 42, 0, 6 }, { "PMCONSUP08", 'P', -44, -57, 0, 90 }, { "PMCONSUP06", 'L', 60, -17, 0, 51 },
	{ "PMCONSUP02", 'P', 10, 54, 0, 0 }, { "PMCONSUP21", 'G', 36, 52, 0, 0 }, { "BOX09", 'R', 57, -58, 0, 0 }, { "BOX70", 'Y', 58, -51, 4, 0 }, { "CARGOBOXES", 'B', 54, 12, 0, 6 },
	{ "PMCONSUP10", 'I', -39, 52, 0, 0 }, { "PMCONSUP07", 'T', -59, -28, 0, 87 }, { "PMCONSUP22", 'S', -61, 30, 0, 78 }, { "PMCONSUP03", 'L', 58, -66, 0, 84 } } };
const Site s_warfactChina = { 'n', 'R', "LINE03", -70.1f, 77.3f, -83.2f, 87.0f, -21.5f, -9.0f, 13.0f, {
	{ "PMCONSUP25", 'I', -5, -76, 0, 3 }, { "PMCONSUP24", 'I', -2, -68, 0, 0 }, { "CARGOBOXES02", 'B', 32, 77, 0, 9 }, { "PMCONSUP23", 'P', -60, -4, 0, 87 }, { "SPHERE01", 'H', -56, 69, 0, 0 },
	{ "POSTERS", 'Q', 0, 0, 0, 0 }, { "BOX02", 'n', 72, 29, 0, 90 }, { "BOX710", 'C', 17, 76, 0, 36 }, { "BOX00", 'C', -43, -73, 0, 27 }, { "PMCONSUP08", 'P', -60, -57, 0, 87 },
	{ "PMCONSUP06", 'L', 60, 68, 0, 51 }, { "PMCONSUP02", 'P', 65, 75, 0, 48 }, { "PMCONSUP21", 'G', 63, -18, 0, 66 }, { "BOX09", 'R', 47, -74, 0, 90 }, { "BOX70", 'Y', 54, -74, 4, 90 },
	{ "BOX71", 'Z', 54, -75, 1, 0 }, { "CARGOBOXES", 'B', 24, -73, 0, 6 }, { "PMCONSUP07", 'T', -60, 36, 0, 87 }, { "PMCONSUP22", 'S', -13, 74, 0, 12 }, { "PMCONSUP03", 'L', -62, -34, 0, 30 } } };
const Site s_armdealGLA = { 'u', 'L', "LINE03", -61.0f, 59.5f, -76.4f, 78.3f, -21.1f, 3.5f, 9.0f, {
	{ "PMCONSUP05", 'K', 0, 70, 0, 12 }, { "PMCONSUP06", 'L', 6, -70, 0, 0 }, { "PMCONSUP04", 'G', -49, 5, 0, 78 }, { "BOX01", 'M', 51, -11, 0, 90 }, { "BOX00", 'C', 43, -64, 0, 36 },
	{ "CARGOBOXES", 'B', 49, 9, 0, 45 }, { "PMCONSUP10", 'I', -53, -26, 0, 69 }, { "PMCONSUP07", 'T', -44, 67, 0, 3 }, { "WOOD", 'S', -49, -54, 0, 51 } } };
const Site s_barracksGLA = { 'u', 'L', "LINE03", -59.5f, 59.1f, -64.5f, 65.9f, -21.5f, 3.0f, 10.0f, {
	{ "PMCONSUP05", 'K', -24, -57, 0, 9 }, { "BOX00", 'C', 6, 57, 0, 36 }, { "PMCONSUP06", 'L', -34, 59, 0, 51 }, { "BOX01", 'M', 51, -11, 0, 90 }, { "PMCONSUP04", 'G', -46, -54, 0, 57 },
	{ "PMCONSUP11", 'T', 49, 33, 0, 72 }, { "CARGOBOXES", 'B', 48, 9, 0, 45 }, { "PMCONSUP10", 'I', -50, 47, 0, 87 } } };
const Site s_blackmktGLA = { 'u', 'L', "LINE03", -56.7f, 57.2f, -55.8f, 56.9f, -21.5f, 8.0f, 17.0f, {
	{ "PMCONSUP03", 'L', 4, 32, 0, 30 }, { "PMCONSUP05", 'S', 46, -44, 0, 63 }, { "PMCONSUP07", 'T', 45, -26, 0, 3 }, { "PMCONSUP10", 'I', -10, 44, 0, 0 }, { "CARGOBOXES", 'B', -44, -46, 0, 45 },
	{ "PMCONSUP11", 'T', 19, -42, 0, 72 }, { "BOX00", 'C', -46, -1, 0, 36 }, { "BOX01", 'M', 41, 45, 0, 57 }, { "PMCONSUP04", 'G', -40, 43, 0, 12 }, { "PMCONSUP06", 'L', -25, -43, 0, 3 },
	{ "CYLINDER01", 'J', -8, -47, 0, 0 } } };
const Site s_cmdhqGLA = { 'u', 'L', "LINE03", -69.0f, 76.3f, -75.8f, 77.5f, -21.0f, 3.5f, 28.0f, {
	{ "PMCONSUP05", 'K', -59, -40, 0, 81 }, { "CYLINDER01", 'J', -58, 70, 0, 12 }, { "OILTANK01", 'O', 37, -68, 0, 3 }, { "PMCONSUP06", 'L', -47, -69, 0, 15 }, { "PMCONSUP04", 'G', -10, 68, 0, 12 },
	{ "BOX01", 'M', 67, -51, 0, 90 }, { "CARGOBOXES", 'B', 4, -66, 0, 45 }, { "PMCONSUP10", 'I', -60, 24, 0, 84 }, { "PMCONSUP08", 'S', 66, -23, 0, 63 }, { "PMCONSUP03", 'L', -35, 69, 0, 30 } } };
const Site s_palaceGLA = { 'u', 'L', "LINE03", -62.0f, 61.4f, -77.3f, 79.0f, -21.0f, 3.5f, 26.0f, {
	{ "PMCONSUP05", 'K', -54, 69, 0, 81 }, { "PMTENT01", 'D', -53, -63, 0, 90 }, { "OILTANK01", 'O', 23, -68, 0, 3 }, { "PMCONSUP06", 'L', -48, -68, 0, 15 }, { "PMCONSUP04", 'G', -11, 65, 0, 0 },
	{ "BOX01", 'M', 46, -66, 0, 6 }, { "BOX00", 'C', 48, 16, 0, 36 }, { "PMCONSUP11", 'T', -49, -17, 0, 78 }, { "CARGOBOXES", 'B', 13, 66, 0, 24 }, { "PMCONSUP10", 'I', -1, -65, 0, 0 },
	{ "PMCONSUP07", 'T', 50, -26, 0, 12 }, { "GRAY BRICKS", 'S', -50, 17, 0, 60 }, { "PMCONSUP03", 'L', 48, -65, 13, 30 } } };
const Site s_stingersGLA = { 'u', 'R', "LINE03", -40.3f, 41.6f, -41.0f, 40.2f, 0.0f, 1.0f, 6.0f, { } };
const Site s_supplyGLA = { 'u', 'L', "LINE03", -43.9f, 44.9f, -67.0f, 65.4f, -0.6f, -5.0f, 32.0f, {
	{ "PMCONSUP03", 'L', 40, -32, 0, 90 }, { "PMCONSUP05", 'S', -33, 53, 0, 51 }, { "PMCONSUP10", 'I', -17, -61, 0, 0 }, { "CARGOBOXES", 'B', 41, 47, 0, 24 }, { "BOX00", 'C', 33, -56, 0, 36 },
	{ "PMCONSUP04", 'G', 10, -58, 0, 0 }, { "PMCONSUP06", 'L', -31, -55, 0, 15 }, { "BOX03", 'C', 33, -56, 11, 3 }, { "OILTANK01", 'O', 20, 57, 0, 3 }, { "BOX01D", 'B', -9, 59, 0, 15 } } };
const Site s_undtunnGLA = { 'u', 'L', "LINE03", -21.7f, 36.7f, -27.3f, 27.2f, 0.0f, 4.5f, 5.6f, { } };
const Site s_scudstrmGLA = { 'u', 'L', "LINE03", -83.2f, 81.9f, -85.2f, 79.0f, -21.5f, 5.0f, 24.0f, {
	{ "PMCONSUP12", 'L', -75, -26, 0, 84 }, { "OILTANK02", 'O', -65, -76, 0, 3 }, { "OILTANK01", 'O', -7, -74, 0, 3 }, { "PMCONSUP06", 'L', -37, -77, 0, 15 }, { "PMCONSUP04", 'G', -23, 65, 0, 0 },
	{ "BOX01", 'M', 46, -74, 0, 6 }, { "BOX00", 'C', 56, 65, 0, 36 }, { "CARGOBOXES", 'B', 31, 66, 0, 24 }, { "CYLINDER01", 'X', 0, 0, 0, 0 }, { "PMCONSUP10", 'I', 5, 71, 0, 0 },
	{ "PMCONSUP07", 'T', -74, 67, 0, 12 }, { "PMCONSUP03", 'L', 48, -72, 13, 30 } } };
const Crane s_crane1 = { { -29.97f, -84.20f, -17.02f }, { -29.92f, -84.01f, -11.04f }, { -30.11f, -84.37f, -21.46f }, { -30.13f, -84.38f, 36.41f }, { -10.79f, -42.22f, 38.97f }, { -10.70f, -42.04f, 34.21f }, { -11.16f, -41.95f, 9.11f }, { -40.71f, -107.59f, 38.82f }, { -38.67f, -103.54f, 30.83f }, { 0.42f, 0.91f, 0.0f }, { -0.02f, -0.04f, 1.00f } };
const Crane s_crane2 = { { -29.97f, -84.20f, -39.87f }, { -29.92f, -84.01f, -49.84f }, { -30.11f, -84.37f, -123.60f }, { -30.13f, -84.38f, -172.81f }, { -31.16f, -86.73f, -126.41f }, { -29.18f, -82.39f, -126.22f }, { -29.02f, -82.06f, -151.32f }, { -31.10f, -86.59f, -198.31f }, { -27.62f, -79.40f, -193.78f }, { 0.0f, 0.0f, 1.00f }, { -0.41f, -0.91f, -0.04f } };
const Crane s_crane3 = { { 82.51f, 23.21f, 0.67f }, { 82.31f, 23.24f, -9.30f }, { 82.68f, 23.08f, -83.07f }, { 82.70f, 23.06f, -132.27f }, { 85.13f, 22.27f, -85.88f }, { 80.63f, 23.82f, -85.68f }, { 80.29f, 23.96f, -110.78f }, { 84.99f, 22.31f, -157.77f }, { 77.50f, 25.09f, -153.24f }, { 0.0f, 0.0f, 1.00f }, { 0.94f, -0.33f, -0.04f } };
const Crane s_crane4 = { { 60.17f, 28.81f, 0.67f }, { 59.98f, 28.84f, -9.30f }, { 60.35f, 28.68f, -83.07f }, { 60.37f, 28.66f, -132.27f }, { 62.80f, 27.86f, -85.88f }, { 58.30f, 29.42f, -85.68f }, { 57.95f, 29.55f, -110.78f }, { 62.66f, 27.91f, -157.77f }, { 55.17f, 30.69f, -153.24f }, { 0.0f, 0.0f, 1.00f }, { 0.94f, -0.33f, -0.04f } };
const Crane s_crane5 = { { 39.49f, 17.35f, 0.67f }, { 39.30f, 17.39f, -9.30f }, { 39.67f, 17.23f, -83.07f }, { 39.69f, 17.21f, -132.27f }, { 42.12f, 16.41f, -85.88f }, { 37.61f, 17.97f, -85.68f }, { 37.27f, 18.10f, -110.78f }, { 41.98f, 16.46f, -157.77f }, { 34.48f, 19.24f, -153.24f }, { 0.0f, 0.0f, 1.00f }, { 0.94f, -0.33f, -0.04f } };
const Crane s_crane6 = { { 72.77f, 25.60f, 4.51f }, { 72.54f, 25.56f, 10.48f }, { 72.95f, 25.58f, 0.07f }, { 72.97f, 25.57f, 57.94f }, { 26.94f, 19.78f, 60.50f }, { 26.75f, 19.76f, 55.73f }, { 26.42f, 23.09f, 30.85f }, { 98.27f, 28.81f, 60.35f }, { 93.75f, 28.42f, 52.36f }, { -0.99f, -0.12f, 0.0f }, { 0.04f, 0.00f, 1.00f } };
const Crane s_crane7 = { { 84.85f, 20.47f, 0.67f }, { 84.65f, 20.50f, -9.30f }, { 85.02f, 20.34f, -83.07f }, { 85.04f, 20.32f, -132.27f }, { 87.47f, 19.52f, -85.88f }, { 82.97f, 21.08f, -85.68f }, { 82.62f, 21.21f, -110.78f }, { 87.33f, 19.57f, -157.77f }, { 79.84f, 22.35f, -153.24f }, { 0.0f, 0.0f, 1.00f }, { 0.94f, -0.33f, -0.04f } };
const Crane s_crane8 = { { 66.30f, 23.11f, 4.51f }, { 66.10f, 23.11f, 10.48f }, { 66.50f, 23.03f, 0.07f }, { 66.52f, 23.01f, 57.94f }, { 20.49f, 28.83f, 60.50f }, { 20.30f, 28.86f, 55.73f }, { 17.11f, 26.29f, 30.96f }, { 91.83f, 19.87f, 60.35f }, { 87.35f, 20.61f, 52.36f }, { -0.99f, 0.13f, 0.0f }, { 0.04f, -0.01f, 1.00f } };
const Crane s_crane9 = { { 70.00f, 41.78f, 4.51f }, { 69.84f, 41.89f, 10.48f }, { 70.10f, 41.59f, 0.07f }, { 70.11f, 41.57f, 57.94f }, { 36.98f, 74.04f, 60.50f }, { 36.85f, 74.18f, 55.73f }, { 38.32f, 75.37f, 30.70f }, { 88.37f, 23.76f, 60.35f }, { 85.25f, 27.05f, 52.36f }, { -0.71f, 0.70f, 0.0f }, { 0.03f, -0.03f, 1.00f } };
const Crane s_crane10 = { { 77.24f, 44.61f, 0.17f }, { 77.13f, 44.44f, -9.80f }, { 77.42f, 44.72f, -83.56f }, { 77.45f, 44.73f, -132.77f }, { 79.10f, 46.69f, -86.38f }, { 75.97f, 43.10f, -86.18f }, { 75.71f, 42.83f, -111.28f }, { 79.00f, 46.58f, -158.27f }, { 73.62f, 40.67f, -153.74f }, { 0.0f, 0.0f, 1.00f }, { 0.66f, 0.75f, -0.04f } };
const Crane s_crane11 = { { 52.31f, -50.07f, 4.01f }, { 52.12f, -50.00f, 9.98f }, { 52.46f, -50.23f, -0.43f }, { 52.48f, -50.25f, 57.44f }, { 12.15f, -27.30f, 60.00f }, { 11.99f, -27.20f, 55.23f }, { 11.85f, -27.65f, 30.13f }, { 74.67f, -62.81f, 59.85f }, { 70.82f, -60.42f, 51.86f }, { -0.87f, 0.49f, 0.0f }, { 0.03f, -0.02f, 1.00f } };
const Crane s_crane12 = { { 10.52f, 48.13f, 4.01f }, { 10.55f, 47.94f, 9.98f }, { 10.58f, 48.34f, -0.43f }, { 10.59f, 48.37f, 57.44f }, { 10.47f, 1.97f, 60.00f }, { 10.47f, 1.78f, 55.23f }, { 10.92f, 1.88f, 30.13f }, { 10.60f, 73.87f, 59.85f }, { 10.41f, 69.34f, 51.86f }, { 0.0f, -1.00f, 0.0f }, { 0.0f, 0.04f, 1.00f } };
const Crane s_crane13 = { { 71.34f, 52.85f, -20.77f }, { 71.20f, 52.72f, -30.74f }, { 71.55f, 52.91f, -104.50f }, { 71.58f, 52.91f, -153.71f }, { 73.70f, 54.34f, -107.31f }, { 69.70f, 51.75f, -107.12f }, { 69.39f, 51.56f, -132.22f }, { 73.58f, 54.26f, -179.21f }, { 66.78f, 50.06f, -174.68f }, { 0.0f, 0.0f, 1.00f }, { 0.84f, 0.54f, -0.04f } };
const Crane s_crane14 = { { 58.92f, 50.92f, 0.17f }, { 58.81f, 50.75f, -9.80f }, { 59.10f, 51.03f, -83.56f }, { 59.13f, 51.04f, -132.77f }, { 60.85f, 52.93f, -86.38f }, { 57.59f, 49.45f, -86.18f }, { 57.33f, 49.19f, -111.28f }, { 60.75f, 52.83f, -158.27f }, { 55.16f, 47.11f, -153.74f }, { 0.0f, 0.0f, 1.00f }, { 0.68f, 0.73f, -0.04f } };
const Crane s_crane15 = { { 60.39f, -51.03f, 4.01f }, { 60.23f, -50.91f, 9.98f }, { 60.48f, -51.23f, -0.43f }, { 60.48f, -51.26f, 57.44f }, { 29.83f, -16.43f, 60.00f }, { 29.70f, -16.28f, 55.23f }, { 29.43f, -16.66f, 30.13f }, { 77.38f, -70.36f, 59.85f }, { 74.52f, -66.84f, 51.86f }, { -0.66f, 0.75f, 0.0f }, { 0.03f, -0.03f, 1.00f } };
const Crane s_crane16 = { { 60.39f, -51.03f, 0.17f }, { 60.23f, -50.91f, -9.80f }, { 60.48f, -51.23f, -83.56f }, { 60.48f, -51.26f, -132.77f }, { 62.21f, -53.15f, -86.38f }, { 59.05f, -49.57f, -86.18f }, { 58.82f, -49.29f, -111.28f }, { 62.11f, -53.04f, -158.27f }, { 56.96f, -46.93f, -153.74f }, { 0.0f, 0.0f, 1.00f }, { 0.66f, -0.75f, -0.04f } };
const Crane s_crane17 = { { 25.40f, -17.09f, 4.01f }, { 25.38f, -16.89f, 9.98f }, { 25.34f, -17.29f, -0.43f }, { 25.32f, -17.32f, 57.44f }, { 26.66f, 29.06f, 60.00f }, { 26.66f, 29.25f, 55.23f }, { 26.21f, 29.16f, 30.13f }, { 24.65f, -42.81f, 59.85f }, { 24.95f, -38.29f, 51.86f }, { 0.03f, 1.00f, 0.0f }, { 0.0f, -0.04f, 1.00f } };
const Crane s_crane18 = { { 25.40f, -17.09f, 0.17f }, { 25.38f, -16.89f, -9.80f }, { 25.34f, -17.29f, -83.56f }, { 25.32f, -17.32f, -132.77f }, { 25.29f, -19.88f, -86.38f }, { 25.42f, -15.11f, -86.18f }, { 25.45f, -14.75f, -111.28f }, { 25.30f, -19.73f, -158.27f }, { 25.69f, -11.75f, -153.74f }, { 0.0f, 0.0f, 1.00f }, { -0.03f, -1.00f, -0.04f } };
const Crane s_crane19 = { { 41.44f, -42.47f, 4.00f }, { 41.28f, -42.36f, 9.98f }, { 41.54f, -42.66f, -23.96f }, { 41.55f, -42.69f, -44.41f }, { 43.40f, -44.46f, 1.99f }, { 40.01f, -41.11f, 2.18f }, { 39.76f, -40.84f, -22.92f }, { 43.30f, -44.35f, -69.91f }, { 37.73f, -38.62f, -65.38f }, { 0.0f, 0.0f, 1.00f }, { 0.71f, -0.70f, -0.04f } };
const Crane s_crane20 = { { 57.39f, -60.83f, -20.77f }, { 57.24f, -60.70f, -30.74f }, { 57.48f, -61.02f, -104.50f }, { 57.49f, -61.05f, -153.71f }, { 59.23f, -62.93f, -107.31f }, { 56.05f, -59.38f, -107.12f }, { 55.81f, -59.10f, -132.22f }, { 59.13f, -62.82f, -179.21f }, { 53.93f, -56.75f, -174.68f }, { 0.0f, 0.0f, 1.00f }, { 0.67f, -0.74f, -0.04f } };
const Crane s_crane21 = { { 44.44f, -73.97f, 4.01f }, { 44.39f, -73.77f, 9.98f }, { 44.40f, -74.18f, -0.43f }, { 44.39f, -74.20f, 57.44f }, { 39.24f, -28.10f, 60.00f }, { 39.22f, -27.90f, 55.23f }, { 38.56f, -28.06f, 30.14f }, { 47.28f, -99.54f, 59.85f }, { 46.95f, -95.02f, 51.86f }, { -0.11f, 0.99f, 0.0f }, { 0.00f, -0.04f, 1.00f } };
const Frame s_arfrccmdFrameUSA = { 'a', {
	{ "BOX02", 'c', -41.0f, 41.1f, 8.7f, 76.8f, -53.7f, -23.2f }, { "BOX04", 'c', -75.2f, -0.7f, 18.9f, 43.1f, -66.6f, -40.9f },
	{ "MESH02", 'f', -77.0f, 110.6f, -66.9f, 61.8f, -53.4f, -53.4f }, { "BOX72", 'c', -113.3f, -42.7f, -75.9f, 8.5f, -53.7f, -23.2f },
	{ "MESH04", 'c', -2.6f, 74.4f, 8.3f, 24.4f, -81.4f, -1.5f }, { "BOX68", 'c', -4.4f, 76.7f, 8.3f, 24.3f, -84.5f, -3.8f } } };
const Frame s_barracksFrameUSA = { 'a', {
	{ "BOX07", 'f', -48.5f, 61.8f, -50.1f, 38.0f, 0.0f, 0.3f }, { "BOX11", 'c', -49.8f, 63.4f, -51.2f, 39.2f, 0.0f, 14.8f },
	{ "BOX10", 'c', 12.0f, 53.7f, 0.2f, 32.1f, 14.8f, 24.3f }, { "BOX05", 'c', -37.9f, 4.0f, 0.8f, 31.9f, 14.8f, 23.1f },
	{ "BOX04", 'c', -38.9f, 4.7f, -43.0f, -10.7f, 14.8f, 23.9f } } };
const Frame s_btcmdhqFrameUSA = { 'a', {
	{ "BOX04", 'c', 4.2f, 42.4f, -67.0f, -28.8f, -92.1f, 0.0f }, { "BUILDING", 'f', -53.7f, 54.4f, -65.0f, 64.8f, -54.1f, -53.1f },
	{ "BOX71", 'c', -56.8f, 44.6f, -40.4f, 13.8f, -54.0f, -22.8f }, { "BOX68", 'c', -56.8f, 44.6f, -33.9f, 20.4f, -54.0f, -22.8f },
	{ "BOX02", 'c', -63.9f, 56.6f, -41.1f, 18.0f, -54.0f, -3.6f } } };
const Frame s_patriotFrameUSA = { 'a', {
	{ "BOX01", 'c', -10.2f, 21.7f, -17.9f, 12.4f, -29.4f, -4.7f } } };
const Frame s_pwrplantFrameUSA = { 'a', {
	{ "BOX11", 'c', -21.4f, 6.4f, -30.8f, -16.3f, -21.2f, -1.8f }, { "BOX10", 'c', 9.3f, 22.7f, 15.3f, 30.7f, -8.5f, -1.6f },
	{ "BOX06", 'c', -20.9f, 7.2f, -11.3f, 32.8f, -21.3f, -1.8f }, { "BOX05", 'c', -20.2f, -12.5f, 20.9f, 29.3f, -36.8f, -1.9f },
	{ "MESH03", 'f', -22.9f, 22.8f, -30.3f, 31.1f, -10.1f, -9.2f }, { "BOX04", 'c', -25.8f, 25.0f, -31.9f, 33.0f, -10.1f, -1.3f } } };
const Frame s_sdilinkFrameUSA = { 'a', {
	{ "BOX72", 'c', -0.6f, 68.5f, -31.8f, 35.0f, 0.4f, 27.4f }, { "BOX71", 'c', -56.8f, -1.0f, -18.6f, 8.2f, -13.1f, 26.1f },
	{ "ABSDILINK2", 'f', -56.7f, 56.7f, -32.0f, 32.0f, 1.4f, 3.1f }, { "BOX02", 'c', -56.8f, -0.9f, -31.8f, 8.9f, 1.0f, 51.3f } } };
const Frame s_strategyFrameUSA = { 'a', {
	{ "MESH01", 'f', -62.8f, 64.2f, -48.3f, 41.1f, 0.0f, 1.2f }, { "OBJECT02", 'c', 0.0f, 64.4f, -3.5f, 19.2f, 0.0f, 25.1f },
	{ "OBJECT07", 'c', 0.0f, 64.5f, -26.3f, -3.6f, 0.0f, 25.1f }, { "OBJECT08", 'c', 0.0f, 64.5f, -48.5f, -25.8f, 0.0f, 25.1f },
	{ "OBJECT01", 'c', 0.0f, 64.5f, 19.2f, 41.6f, 0.0f, 25.1f }, { "OBJECT10", 'c', -64.4f, 0.0f, -26.2f, -3.5f, 0.0f, 25.1f },
	{ "OBJECT11", 'c', -64.4f, 0.0f, -3.5f, 19.2f, 0.0f, 25.1f }, { "OBJECT12", 'c', -64.2f, 0.0f, 19.2f, 41.9f, 0.0f, 25.1f },
	{ "OBJECT09", 'c', -64.4f, 0.0f, -49.0f, -25.8f, 0.0f, 25.1f } } };
const Frame s_supdropFrameUSA = { 'a', {
	{ "BOX01", 'c', -30.2f, 29.7f, -30.8f, 30.7f, -29.2f, -4.4f } } };
const Frame s_supplyctFrameUSA = { 'a', {
	{ "BOX04", 'c', 5.5f, 24.4f, -56.9f, -35.5f, -36.2f, 0.0f }, { "BOX27", 'f', -0.3f, 40.2f, -38.0f, 9.9f, -54.0f, -53.3f },
	{ "BOX68", 'c', -39.0f, 43.8f, -0.5f, 63.4f, -54.0f, -33.6f }, { "BOX02", 'c', -50.0f, 54.6f, -0.8f, 45.4f, -54.0f, -12.9f } } };
const Frame s_warfactFrameUSA = { 'a', {
	{ "BOX10", 'c', -28.7f, 3.2f, -15.1f, 4.9f, -27.7f, -12.6f }, { "BOX06", 'c', -38.4f, 10.9f, 25.0f, 51.6f, -50.7f, -16.0f },
	{ "BOX05", 'c', -48.9f, 55.3f, -50.0f, 4.6f, -43.7f, -27.7f }, { "MESH02", 'f', -47.1f, 53.5f, -63.8f, 58.2f, -43.7f, -43.0f },
	{ "BOX04", 'c', -48.8f, 55.5f, -65.0f, 5.3f, -43.7f, -0.8f } } };
const Frame s_airfieldFrameChina = { 'n', {
	{ "BOX713", 'c', -62.1f, -33.1f, -72.4f, 33.8f, -34.5f, -16.9f }, { "BOX712", 'c', -83.5f, -33.6f, -72.4f, 33.8f, -34.5f, -16.8f },
	{ "BOX711", 'c', -72.8f, -31.7f, -72.3f, 33.9f, -34.7f, -1.9f }, { "BOX03", 'c', -62.4f, -31.8f, 0.4f, 29.9f, -53.3f, -9.0f },
	{ "BOX04", 'c', -73.7f, -31.7f, -11.7f, 33.1f, -31.5f, 1.0f }, { "OBJECT56", 'f', -34.5f, 6.7f, 28.6f, 76.6f, -30.8f, -30.8f },
	{ "OBJECT03", 'f', -40.5f, 82.6f, -8.3f, 26.4f, -31.6f, -29.9f }, { "OBJECT02", 'f', -40.5f, 82.6f, -66.3f, -31.5f, -31.6f, -29.9f },
	{ "GROUND SLAB", 'f', -82.3f, 21.4f, -69.8f, 29.0f, -31.1f, -30.3f }, { "BOX05", 'c', -85.9f, -31.4f, -72.3f, 33.9f, -31.0f, 17.4f } } };
const Frame s_barracksFrameChina = { 'n', {
	{ "OBJECT10", 'c', 12.4f, 25.8f, -6.2f, 6.5f, -13.9f, -1.8f }, { "OBJECT09", 'c', -0.4f, 38.7f, 5.9f, 47.0f, -13.9f, -1.6f },
	{ "OBJECT07", 'c', -0.4f, 38.7f, 6.6f, 47.0f, -13.9f, -1.7f }, { "OBJECT08", 'c', -35.5f, -2.4f, -44.1f, -8.8f, -14.6f, -2.2f },
	{ "MAIN BUILDING", 'f', -38.7f, 38.7f, -46.5f, 46.5f, -13.1f, -12.2f }, { "OBJECT01", 'c', -38.9f, 38.8f, -47.0f, 47.0f, -13.6f, -1.7f } } };
const Frame s_bunkerFrameChina = { 'n', {
	{ "CYLINDER01", 'o', -21.5f, 17.7f, -20.6f, 20.6f, 0.0f, 2.9f }, { "BOX03", 'c', -7.1f, 23.5f, -7.3f, 22.1f, 0.0f, 21.9f },
	{ "BOX02", 'c', -22.5f, 8.1f, -7.3f, 22.1f, 0.0f, 21.9f }, { "BOX04", 'c', -22.5f, 8.1f, -21.9f, 7.5f, 0.0f, 21.9f },
	{ "BOX05", 'c', -7.0f, 23.6f, -22.1f, 7.4f, 0.0f, 21.9f } } };
const Frame s_conyardFrameChina = { 'n', {
	{ "BOX712", 'c', -30.1f, 11.8f, -46.8f, 9.0f, -81.4f, -66.2f }, { "BOX1027", 'c', -26.9f, 13.1f, -64.3f, 9.6f, -81.4f, -51.2f },
	{ "OBJECT02", 'f', -58.9f, 60.0f, -63.1f, 62.0f, -81.4f, -80.4f }, { "BOX04", 'c', -60.6f, 21.5f, -64.4f, 9.9f, -81.4f, -35.8f },
	{ "BOX711", 'c', -60.2f, 20.5f, -46.7f, 8.4f, -81.4f, -51.0f } } };
const Frame s_gattlingFrameChina = { 'n', {
	{ "BOX01", 'c', -10.2f, 21.7f, -17.9f, 12.4f, -0.2f, 24.5f } } };
const Frame s_nmissleFrameChina = { 'n', {
	{ "LINE12", 'f', -47.7f, 46.4f, -57.6f, 57.6f, 0.0f, 1.0f }, { "OBJECT01", 'c', -48.1f, 46.9f, -58.5f, 58.5f, 0.0f, 16.5f },
	{ "OBJECT07", 'c', -47.6f, 7.9f, -58.4f, -0.1f, 15.8f, 31.1f }, { "OBJECT02", 'c', -47.8f, 8.0f, -0.2f, 58.4f, 15.8f, 31.2f },
	{ "OBJECT09", 'c', 7.9f, 46.8f, -58.2f, -0.2f, 15.8f, 31.1f }, { "OBJECT08", 'c', 21.1f, 33.9f, -39.6f, -19.8f, 31.1f, 47.5f } } };
const Frame s_pcenterFrameChina = { 'n', {
	{ "OBJECT96", 'c', -20.4f, 21.7f, -27.2f, 5.2f, 23.8f, 36.5f }, { "OBJECT94", 'c', -38.8f, -8.0f, -60.3f, -43.4f, 12.5f, 62.0f },
	{ "OBJECT92", 'c', -8.0f, 9.0f, -26.9f, 5.0f, 36.1f, 49.6f }, { "OBJECT09", 'c', -24.3f, 25.3f, -44.3f, 69.4f, 11.8f, 23.7f },
	{ "BOX27", 'f', -36.4f, 37.4f, -59.5f, 68.8f, -0.1f, 1.0f }, { "OBJECT01", 'c', -38.9f, 38.8f, -60.6f, 70.2f, -0.4f, 12.2f } } };
const Frame s_ptowerFrameChina = { 'n', {
	{ "NBPTOWER", 'c', -6.4f, 6.5f, -8.4f, 6.4f, -67.7f, -16.6f }, { "BOX05", 'c', -9.5f, 10.1f, -10.1f, 9.6f, -69.0f, 0.3f } } };
const Frame s_pwrplantFrameChina = { 'n', {
	{ "OBJECT10", 'c', -25.9f, 0.8f, 4.7f, 26.9f, -15.2f, -4.5f }, { "OBJECT09", 'c', -26.1f, 1.1f, -8.4f, 27.2f, -15.3f, -4.6f },
	{ "OBJECT08", 'c', -25.9f, 1.0f, 0.2f, 27.1f, -25.2f, -4.2f }, { "BOX05", 'c', -24.6f, 1.6f, -23.0f, -9.4f, -7.4f, -2.5f },
	{ "OBJECT07", 'c', -23.5f, 2.5f, -35.2f, -8.5f, -14.2f, -4.5f }, { "OBJECT02", 'c', -26.1f, 1.4f, -35.0f, -8.0f, -23.4f, -4.3f },
	{ "CYLINDER261", 'o', -26.0f, 27.2f, -35.1f, 27.1f, -8.8f, -8.3f }, { "OBJECT01", 'c', -26.1f, 27.4f, -35.3f, 27.3f, -9.3f, -0.4f } } };
const Frame s_supcentFrameChina = { 'n', {
	{ "BOX1064", 'c', 17.8f, 43.2f, 19.6f, 60.0f, -0.3f, 15.4f }, { "BOX1063", 'c', 17.8f, 43.2f, -61.2f, -20.7f, -0.3f, 15.4f },
	{ "BOX1062", 'c', -52.0f, -11.3f, 19.0f, 59.8f, 0.0f, 30.4f }, { "BOX1061", 'c', -11.8f, 18.8f, 19.3f, 59.7f, -0.4f, 26.7f },
	{ "BOX1060", 'c', -11.8f, 18.8f, -61.4f, -20.9f, -0.4f, 26.7f }, { "LINE01", 'f', -51.3f, 52.0f, -46.6f, 47.9f, 0.0f, 0.5f },
	{ "BOX1059", 'c', -52.0f, -11.3f, -61.6f, -20.8f, 0.0f, 30.4f }, { "BOX712", 'c', 18.0f, 55.2f, -20.4f, 20.0f, -0.3f, 15.4f },
	{ "BOX711", 'c', -11.6f, 19.0f, -20.4f, 20.0f, -0.4f, 26.7f }, { "BOX05", 'c', -52.0f, -11.3f, -20.7f, 20.1f, 0.0f, 30.4f } } };
const Frame s_warfactFrameChina = { 'n', {
	{ "OBJECT10", 'c', 20.6f, 56.0f, 0.4f, 66.4f, 18.0f, 38.5f }, { "OBJECT09", 'c', -49.5f, 20.8f, 1.2f, 66.4f, 18.0f, 37.5f },
	{ "OBJECT08", 'c', -49.2f, 20.3f, 1.4f, 66.2f, 37.1f, 58.9f }, { "OBJECT07", 'c', 19.7f, 55.9f, -65.1f, 0.4f, 18.0f, 38.5f },
	{ "SLAB", 'f', -49.3f, 56.0f, -62.0f, 58.6f, 0.4f, 1.4f }, { "OBJECT01", 'c', -49.7f, 56.1f, -65.3f, 66.6f, -0.1f, 18.0f },
	{ "OBJECT02", 'c', -49.6f, 21.3f, -65.5f, 1.4f, 17.9f, 58.9f } } };
const Frame s_armdealFrameGLA = { 'u', {
	{ "BOX68", 'c', 9.7f, 40.5f, 8.1f, 59.5f, 8.8f, 30.6f }, { "MESH06", 'f', -38.5f, 37.9f, -52.6f, 54.2f, 0.0f, 0.6f },
	{ "BOX684", 'c', -44.8f, 40.6f, -55.1f, 59.5f, -0.4f, 8.9f }, { "BOX683", 'c', 13.7f, 40.6f, -55.2f, -29.3f, 8.8f, 30.6f },
	{ "BOX02", 'c', -44.7f, 11.5f, -42.6f, 59.4f, 8.9f, 41.4f } } };
const Frame s_barracksFrameGLA = { 'u', {
	{ "UBBARRACKS", 'f', -35.0f, 34.9f, -41.0f, 42.4f, 0.0f, 0.6f }, { "BOX68", 'c', 11.6f, 37.0f, -47.5f, 46.0f, 0.1f, 23.9f },
	{ "BOX02", 'c', -38.0f, 11.9f, -47.6f, 46.1f, -0.4f, 34.7f } } };
const Frame s_blackmktFrameGLA = { 'u', {
	{ "BOX02", 'c', -35.0f, -3.7f, -39.6f, 37.2f, -42.5f, -2.9f }, { "BOX68", 'c', -3.7f, 18.5f, -39.2f, 37.2f, -76.2f, -47.3f },
	{ "LINE05", 'f', -33.9f, 33.7f, -36.5f, 32.9f, -76.6f, -75.6f }, { "BOX730", 'c', 18.3f, 35.8f, -10.6f, 36.9f, -77.2f, -48.0f },
	{ "BOX731", 'c', -4.0f, 17.9f, -9.3f, 9.8f, -44.1f, -23.0f } } };
const Frame s_cmdhqFrameGLA = { 'u', {
	{ "BOX734", 'c', -51.0f, -32.8f, -57.7f, -34.0f, -52.4f, -8.8f }, { "BOX733", 'c', 38.6f, 56.7f, -57.7f, -34.0f, -52.4f, -8.8f },
	{ "BOX732", 'c', -50.2f, -32.5f, 36.3f, 60.0f, -52.4f, -8.8f }, { "BOX731", 'c', 38.6f, 56.7f, 36.3f, 60.0f, -52.4f, -8.8f },
	{ "BOX730", 'c', -32.9f, 38.0f, -33.7f, 35.5f, -66.8f, -24.3f }, { "OBJECT05", 'f', -48.8f, 54.4f, -55.1f, 55.2f, -53.9f, -53.9f },
	{ "BOX02", 'c', -50.7f, 57.0f, -58.7f, 60.5f, -54.5f, -36.1f } } };
const Frame s_scudStormFrameGLA = { 'u', { { "BOX730", 'c', -44.9f, 46.5f, -40.3f, 30.3f, -66.8f, -23.7f }, { "BOX02", 'c', -67.5f, 68.6f, -63.2f, 54.8f, -54.5f, -36.1f }, { "BOX06", 'c', -67.5f, -44.9f, 30.9f, 54.7f, -52.4f, -8.8f }, { "BOX731", 'c', 45.1f, 67.7f, 30.9f, 54.7f, -52.4f, -8.8f } } };
const Frame s_palaceFrameGLA = { 'u', {
	{ "BOX740", 'c', -29.0f, 12.2f, 13.4f, 42.4f, 16.3f, 33.7f }, { "BOX739", 'c', 12.6f, 41.1f, 29.0f, 55.7f, 16.1f, 32.1f },
	{ "BOX737", 'c', 13.5f, 41.2f, -56.5f, -27.9f, 16.1f, 32.1f }, { "BOX735", 'c', -29.0f, 12.2f, -42.8f, -13.9f, 16.3f, 33.7f },
	{ "BOX734", 'c', -42.5f, 13.8f, -15.2f, 13.8f, 17.3f, 50.6f }, { "OBJECT05", 'f', -38.4f, 37.4f, -53.2f, 52.2f, 0.1f, 0.1f },
	{ "BOX02", 'c', -42.6f, 41.2f, -56.5f, 55.9f, -0.4f, 17.3f } } };
const Frame s_stingersFrameGLA = { 'u', {
	{ "OILTANK01", 'o', -36.6f, 36.5f, -37.1f, 36.5f, 1.3f, 5.3f }, { "BOX03", 'c', -0.3f, 36.4f, 0.3f, 35.6f, 0.0f, 27.7f },
	{ "BOX02", 'c', -37.3f, -0.6f, 0.3f, 35.6f, 0.0f, 27.7f }, { "BOX04", 'c', -37.4f, -0.7f, -35.5f, -0.1f, 0.0f, 27.7f },
	{ "BOX05", 'c', -0.1f, 36.6f, -35.5f, -0.2f, 0.0f, 27.7f } } };
const Frame s_supplyFrameGLA = { 'u', {
	{ "BOX02", 'c', -38.1f, 38.9f, 9.7f, 44.1f, -54.5f, -11.2f }, { "OBJECT05", 'f', -21.5f, 27.0f, -22.5f, 39.0f, -42.6f, -42.6f },
	{ "BOX683", 'c', -38.7f, 38.9f, -22.3f, 10.5f, -43.2f, -10.9f }, { "OBJECT12", 'f', -33.0f, -0.3f, -43.5f, -24.8f, -36.5f, -35.3f },
	{ "BOX684", 'c', -38.8f, 38.9f, -44.8f, -21.3f, -37.3f, -15.3f } } };
const Frame s_undtunnFrameGLA = { 'u', {
	{ "BOX03", 'c', 7.4f, 35.0f, 0.1f, 26.7f, 3.4f, 24.3f }, { "BOX02", 'c', -20.4f, 7.2f, 0.1f, 26.7f, 3.4f, 24.3f },
	{ "BOX04", 'c', -20.5f, 7.1f, -26.8f, -0.2f, 3.4f, 24.3f }, { "BOX05", 'c', 7.5f, 35.1f, -26.8f, -0.2f, 3.4f, 24.3f } } };

const Tint kPipeGrey = { 0.62f, 0.61f, 0.59f, 0.88f, 0.0f, Concrete }, kPine = { 0.74f, 0.62f, 0.38f, 0.85f, 0.0f, Wood }, kYellowWood = { 0.58f, 0.44f, 0.20f, 0.85f, 0.0f, Wood }, kGreyWood = { 0.38f, 0.38f, 0.37f, 0.9f, 0.0f, Wood },
	kBark = { 0.40f, 0.29f, 0.20f, 0.92f, 0.0f, Wood }, kRedLead = { 0.52f, 0.20f, 0.12f, 0.7f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f }, kPitch = { 0.13f, 0.125f, 0.12f, 0.6f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f },
	kStainedCrate = { 0.38f, 0.23f, 0.20f, 0.88f, 0.0f, Wood }, kPaleBrick = { 0.70f, 0.71f, 0.62f, 0.85f, 0.0f, Brick, 0.42f, 0.44f, 0.30f }, kMixedStone = { 0.46f, 0.36f, 0.32f, 0.88f, 0.0f, Stone, 0.62f, 0.63f, 0.62f },
	kBlueBox = { 0.10f, 0.36f, 0.47f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.22f }, kRedBox = { 0.55f, 0.24f, 0.19f, 0.55f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, kCabin = { 0.80f, 0.77f, 0.68f, 0.7f, 0.0f, Smooth, 0.50f, 0.33f, 0.13f, 1.1f, 0.15f },
	kOlive = { 0.27f, 0.32f, 0.17f, 0.6f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f }, kTankWhite = { 0.82f, 0.82f, 0.84f, 0.45f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f }, kEngine = { 0.22f, 0.22f, 0.23f, 0.5f, 0.5f, Smooth },
	kNavyTin = { 0.09f, 0.22f, 0.32f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f }, kGreyTin = { 0.34f, 0.36f, 0.38f, 0.55f, 0.3f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f }, kReed = { 0.66f, 0.50f, 0.24f, 0.92f, 0.0f, Wood }, kBamboo = { 0.60f, 0.56f, 0.30f, 0.7f, 0.0f, Smooth, 0.44f, 0.36f, 0.16f, 0.5f },
	kPostIron = { 0.16f, 0.11f, 0.10f, 0.7f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f }, kLattice = { 0.47f, 0.35f, 0.18f, 0.88f, 0.0f, Wood }, kCraneTeal = { 0.22f, 0.44f, 0.46f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f },
	kCraneOrange = { 0.66f, 0.29f, 0.11f, 0.55f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.35f }, kCable = { 0.10f, 0.10f, 0.10f, 0.6f, 0.5f };

// The same shape again at each of these places, as things are turned now.
void at(Builder &b, const std::vector<V3> &places)
{
	b.stamps.clear();
	for (V3 p : places)
		b.stamps.push_back({ b.part, b.turnedTo(p) });
}
void once(Builder &b) { b.stamps = { { b.part } }; }

void pipes(Builder &b, Tint tint)
{
	const float r = 2.85f, l = 9.3f;
	b.tint = tint;
	at(b, { { 0.0f, -r * 1.03f, r }, { 0.5f, r * 1.03f, r }, { -0.4f, 0.0f, r * 2.76f } });
	b.turned({ -l, 0.0f, 0.0f }, { l, 0.0f, 0.0f }, { { 0.0f, r * 0.78f }, { 0.0f, r }, { 0.10f, r }, { 0.10f, r * 0.94f }, { 1.0f, r * 0.94f }, { 1.0f, r * 0.76f }, { 0.55f, r * 0.74f }, { 0.0f, r * 0.78f } }, 14, false);
	b.tint = kBore; // so dark inside that one cannot see through
	b.turned({ -l * 0.12f, 0.0f, 0.0f }, { l * 0.12f, 0.0f, 0.0f }, { { 0.0f, r * 0.8f }, { 1.0f, r * 0.8f } }, 14);
	once(b);
}
void timber(Builder &b, Tint wood)
{
	const float w = 1.9f, h = 1.7f;
	for (int kind = 0; kind < 3; ++kind)
	{
		std::vector<V3> all;
		int n = 0;
		for (int row = 0; row < 5; ++row)
			for (int i = 0; i < 7 - row; ++i, ++n)
				if ((n * 5 + row) % 3 == kind)
					all.push_back({ 0.7f * static_cast<float>((n * 7) % 3 - 1), (static_cast<float>(i) - (6.0f - static_cast<float>(row)) * 0.5f) * (w + 0.12f), h * static_cast<float>(row) });
		at(b, all);
		b.tint = wood;
		const float shade = 0.86f + 0.12f * static_cast<float>(kind);
		b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
		b.box(-9.6f, 9.6f, -w * 0.5f, w * 0.5f, 0.0f, h - 0.1f, 0.12f);
	}
	once(b);
	b.block({ { { -8.0f, -9.6f, 0.0f }, { -7.6f, -8.0f, 0.0f }, { -7.6f, -8.0f, 0.9f }, { -8.0f, -9.6f, 0.9f } }, { { 9.6f, -11.8f, 0.0f }, { 10.0f, -10.2f, 0.0f }, { 10.0f, -10.2f, 0.9f }, { 9.6f, -11.8f, 0.9f } } });
	bar(b, { -2.0f, 9.4f, 0.3f }, { -0.4f, 1.6f, 8.9f }, 0.55f);
	bar(b, { 3.4f, 9.0f, 0.3f }, { 0.6f, 2.4f, 7.6f }, 0.5f);
}
void logs(Builder &b)
{
	const float r = 1.12f;
	at(b, { { 0.0f, -r, r }, { 0.6f, r, r }, { -0.3f, 0.0f, r * 2.74f } });
	b.tint = kBark;
	b.turned({ -6.3f, 0.0f, 0.0f }, { 6.3f, 0.0f, 0.0f }, { { 0.0f, r }, { 0.5f, r * 0.95f }, { 1.0f, r * 0.9f } }, 9);
	b.tint = kPine;
	b.turned({ -6.42f, 0.0f, 0.0f }, { 6.42f, 0.0f, 0.0f }, { { 0.0f, r * 0.76f }, { 1.0f, r * 0.7f } }, 9);
	once(b);
}
void girders(Builder &b, Tint paint)
{
	const V3 from = b.origin, ax = b.ax, ay = b.ay;
	const float turn = std::atan2(ax.y, ax.x) * 57.29578f;
	const float put[3][4] = { { 0.0f, -2.2f, 0.0f, 5.0f }, { 0.3f, 2.1f, 0.0f, -4.0f }, { -0.6f, 0.0f, 3.0f, 9.0f } };
	b.tint = paint;
	for (const float *p : put)
	{
		b.aim(from + ax * p[0] + ay * p[1] + kUp * p[2], 0.0f, turn + p[3]);
		b.beam({ { -1.35f, 0.0f }, { 1.35f, 0.0f }, { 1.35f, 0.5f }, { 0.28f, 0.65f }, { 0.28f, 2.35f }, { 1.35f, 2.5f }, { 1.35f, 3.0f }, { -1.35f, 3.0f }, { -1.35f, 2.5f }, { -0.28f, 2.35f }, { -0.28f, 0.65f }, { -1.35f, 0.5f } }, -10.0f, 10.0f);
	}
}
void planks(Builder &b, Tint wood)
{
	for (int kind = 0; kind < 2; ++kind)
	{
		std::vector<V3> all;
		for (int row = 0; row < 5; ++row)
			for (int i = 0; i < 4; ++i)
				if (((row * 3 + i) & 1) == kind)
					all.push_back({ 0.5f * static_cast<float>((row * 5 + i * 2) % 3 - 1), (static_cast<float>(i) - 1.5f) * 2.2f, 1.3f * static_cast<float>(row) });
		at(b, all);
		b.tint = wood;
		const float shade = 0.88f + 0.2f * static_cast<float>(kind);
		b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
		b.box(-8.7f, 8.7f, -1.03f, 1.03f, 0.0f, 1.15f, 0.12f);
	}
	once(b);
	bar(b, { -3.0f, 7.4f, 0.35f }, { 0.6f, 8.6f, 0.35f }, 0.6f); // offcuts
	bar(b, { 2.4f, 6.4f, 0.35f }, { 5.0f, 8.4f, 0.35f }, 0.6f);
}
void bricks(Builder &b, Tint brick)
{
	b.tint = kGreyWood;
	b.box(-8.0f, 8.0f, -4.6f, 4.6f, 0.0f, 0.8f, 0.1f);
	b.tint = brick;
	b.box(-7.6f, 7.6f, -4.2f, 4.2f, 0.8f, 5.0f, 0.08f);
	b.box(-7.6f, 4.4f, -4.2f, 4.2f, 5.0f, 6.6f, 0.08f); // some have been taken
	b.box(-7.6f, 1.0f, -4.2f, 0.4f, 6.6f, 7.6f, 0.08f);
	at(b, { { 5.6f, 6.6f, 0.0f }, { 2.8f, 7.8f, 0.0f }, { -1.0f, 6.3f, 0.0f }, { 5.9f, -1.5f, 5.0f } });
	b.box(-1.0f, 1.0f, -0.55f, 0.55f, 0.0f, 0.8f, 0.1f);
	once(b);
}
void container(Builder &b, Tint paint)
{
	const float l = 19.2f, w = 5.4f, h = 11.0f;
	b.tint = paint;
	b.box(-l + 0.3f, l - 0.3f, -w + 0.3f, w - 0.3f, 0.4f, h - 0.3f);
	for (float x : { -l + 0.45f, l - 0.45f }) // corner posts
		for (float y : { -w + 0.45f, w - 0.45f })
			b.box(x - 0.45f, x + 0.45f, y - 0.45f, y + 0.45f, 0.0f, h, 0.08f);
	for (float z : { 0.0f, h - 0.7f })
	{
		for (float y : { -w + 0.3f, w - 0.3f })
			b.box(-l + 0.9f, l - 0.9f, y - 0.3f, y + 0.3f, z, z + 0.7f, 0.08f);
		for (float x : { -l + 0.3f, l - 0.3f })
			b.box(x - 0.3f, x + 0.3f, -w + 0.9f, w - 0.9f, z, z + 0.7f, 0.08f);
	}
	std::vector<V3> ribs;
	for (int i = 0; i < 17; ++i)
		ribs.push_back({ -16.8f + 2.1f * static_cast<float>(i), 0.0f, 0.0f });
	at(b, ribs);
	b.plaque({ 0.0f, w - 0.3f, h * 0.5f }, kAft, kUp, 1.15f, h - 1.6f, 0.3f, 0.14f);
	b.plaque({ 0.0f, -w + 0.3f, h * 0.5f }, kFore, kUp, 1.15f, h - 1.6f, 0.3f, 0.14f);
	b.plaque({ 0.0f, 0.0f, h - 0.3f }, kFore, kLeft, 1.15f, w * 2.0f - 1.4f, 0.22f, 0.1f);
	once(b);
	b.plaque({ -l + 0.3f, w * 0.48f, h * 0.5f }, kRight, kUp, w * 0.84f, h - 1.8f, 0.2f, 0.08f); // doors
	b.plaque({ -l + 0.3f, -w * 0.48f, h * 0.5f }, kRight, kUp, w * 0.84f, h - 1.8f, 0.2f, 0.08f);
	b.tint = kSteel;
	at(b, { { 0.0f, 3.6f, 0.0f }, { 0.0f, 1.3f, 0.0f }, { 0.0f, -1.3f, 0.0f }, { 0.0f, -3.6f, 0.0f } });
	bar(b, { -l - 0.1f, 0.0f, 0.9f }, { -l - 0.1f, 0.0f, h - 0.9f }, 0.2f);
	once(b);
}
void cabin(Builder &b)
{
	b.tint = kCabin;
	b.box(-10.0f, 10.0f, -5.6f, 5.6f, 0.9f, 10.3f, 0.2f);
	Tint roof = kCabin;
	roof.r *= 0.92f; roof.g *= 0.92f; roof.b *= 0.92f;
	b.tint = roof;
	b.box(-10.5f, 10.5f, -6.0f, 6.0f, 10.2f, 11.1f, 0.3f);
	b.tint = kEngine;
	for (float x : { -8.0f, 8.0f })
		b.box(x - 1.0f, x + 1.0f, -5.0f, 5.0f, 0.0f, 0.95f);
	const Tint pane = { 0.07f, 0.22f, 0.27f, 0.08f };
	for (float side : { -1.0f, 1.0f })
	{
		const V3 right = side > 0.0f ? kAft : kFore;
		at(b, { { -5.4f, 0.0f, 0.0f }, { 0.6f, 0.0f, 0.0f } });
		b.tint = kWhiteTin;
		b.plaque({ 0.0f, side * 5.6f, 6.4f }, right, kUp, 3.6f, 3.4f, 0.25f, 0.08f);
		b.tint = pane;
		b.plaque({ 0.0f, side * 5.85f, 6.4f }, right, kUp, 2.8f, 2.6f, 0.06f);
		once(b);
	}
	b.tint = kDoor;
	b.plaque({ 6.6f, 5.6f, 5.0f }, kAft, kUp, 3.2f, 7.2f, 0.3f, 0.08f);
	b.plaque({ 6.6f, -5.6f, 5.0f }, kFore, kUp, 3.2f, 7.2f, 0.3f, 0.08f);
	b.tint = kWhiteTin;
	b.box(-7.0f, -3.4f, -2.0f, 2.0f, 11.0f, 12.2f, 0.2f);
}
void generator(Builder &b)
{
	b.tint = kOlive;
	b.box(-8.8f, 1.8f, -6.8f, 6.8f, 2.2f, 12.6f, 0.45f);
	b.tint = kDark;
	b.louvre({ -3.5f, 6.8f, 7.6f }, kAft, kUp, 7.6f, 5.6f, 6, 0.25f);
	b.louvre({ -3.5f, -6.8f, 7.6f }, kFore, kUp, 7.6f, 5.6f, 6, 0.25f);
	b.tint = kEngine;
	b.box(-8.4f, 8.6f, -5.4f, 5.4f, 1.3f, 2.4f, 0.15f);
	b.box(1.8f, 8.0f, -3.4f, 3.4f, 2.4f, 7.4f, 0.4f);
	at(b, { { 0.0f, -2.2f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 2.2f, 0.0f } });
	b.tint = kSteel;
	pipe(b, { { 1.6f, 0.0f, 9.2f }, { 4.6f, 0.0f, 9.4f }, { 5.6f, 0.0f, 7.2f } }, 0.55f, 7);
	once(b);
	b.turned({ -6.6f, 4.0f, 12.4f }, { -6.6f, 4.0f, 15.0f }, { { 0.0f, 0.7f }, { 0.9f, 0.7f }, { 1.0f, 0.45f } }, 8);
	for (float x : { -5.6f, 4.8f })
		for (float y : { 6.6f, -5.0f })
			b.tyre({ x, y, 1.9f }, 1.9f, 1.6f, 8, kHub);
}
void fuelTrailer(Builder &b)
{
	std::vector<Ring> rings;
	const float put[6][2] = { { -12.0f, 0.55f }, { -11.4f, 0.9f }, { -10.2f, 1.0f }, { 3.2f, 1.0f }, { 4.4f, 0.9f }, { 5.0f, 0.55f } };
	for (const float *p : put)
		rings.push_back(Builder::oval(p[0], 0.0f, 7.4f, 5.6f * p[1], 5.0f * p[1], 4.6f * p[1], 3.0f, 18));
	b.tint = kTankWhite;
	b.skin(rings, true, true, 0.5f);
	b.tint = kPipeGrey; b.tint.kind = Smooth;
	at(b, { { -9.0f, 0.0f, 0.0f }, { -3.6f, 0.0f, 0.0f }, { 1.8f, 0.0f, 0.0f } });
	b.skin({ Builder::oval(-0.35f, 0.0f, 7.4f, 5.75f, 5.15f, 4.75f, 3.0f, 18), Builder::oval(0.35f, 0.0f, 7.4f, 5.75f, 5.15f, 4.75f, 3.0f, 18) }, true, true, 0.5f);
	once(b);
	b.turned({ -3.6f, 0.0f, 12.2f }, { -3.6f, 0.0f, 13.6f }, { { 0.0f, 1.7f }, { 0.8f, 1.7f }, { 1.0f, 1.3f } }, 10);
	b.tint = kEngine;
	b.box(-12.4f, 12.4f, -5.0f, 5.0f, 1.6f, 2.9f, 0.15f);
	b.tint = kOlive;
	b.box(5.8f, 11.8f, -4.6f, 0.4f, 2.8f, 9.2f, 0.4f); // its pump
	b.tint = kSteel;
	b.turned({ 9.0f, 2.8f, 2.8f }, { 9.0f, 2.8f, 7.6f }, { { 0.0f, 1.5f }, { 0.8f, 1.5f }, { 1.0f, 0.8f } }, 9);
	pipe(b, { { 9.0f, 2.8f, 7.2f }, { 8.4f, 2.8f, 9.6f }, { 4.4f, 1.0f, 9.4f } }, 0.5f, 7);
	b.tint = kGrille;
	b.louvre({ 11.8f, -2.1f, 6.0f }, kLeft, kUp, 4.0f, 4.6f, 5, 0.2f);
	for (float x : { -8.6f, -4.2f, 8.4f })
		for (float y : { 6.2f, -4.6f })
			b.tyre({ x, y, 2.0f }, 2.0f, 1.6f, 8, kHub);
}
void boxes(Builder &b, Tint wood)
{
	const V3 from = b.origin, ax = b.ax, ay = b.ay;
	const float turn = std::atan2(ax.y, ax.x) * 57.29578f;
	const float put[5][4] = { { -3.6f, 1.6f, 0.0f, 10.0f }, { -3.4f, -2.2f, 0.0f, 36.0f }, { -3.2f, 0.0f, 2.8f, 60.0f }, { 0.6f, 1.2f, 0.0f, -14.0f }, { 4.4f, -1.0f, 0.0f, 28.0f } };
	for (const float *p : put)
	{
		b.aim(from + ax * p[0] + ay * p[1] + kUp * p[2], 0.0f, turn + p[3]);
		b.tint = wood;
		b.box(-1.5f, 1.5f, -1.5f, 1.5f, 0.0f, 2.7f, 0.1f);
		b.tint.r *= 0.7f; b.tint.g *= 0.7f; b.tint.b *= 0.7f;
		for (float z : { 0.2f, 2.0f })
			b.box(-1.62f, 1.62f, -1.62f, 1.62f, z, z + 0.45f);
	}
}
// One stone, not quite round.
void stone(Builder &b, V3 c, float r, int seed)
{
	auto k = [&](int i) { return 0.80f + 0.28f * static_cast<float>(((seed + 3) * (i * 7 + 5)) % 11) / 10.0f; };
	std::vector<Ring> rings;
	const float up[4] = { -0.5f, 0.0f, 0.5f, 0.78f }, wide[4] = { 0.75f, 1.0f, 0.78f, 0.35f };
	for (int j = 0; j < 4; ++j)
	{
		Ring ring;
		for (int i = 0; i < 6; ++i)
		{
			const float a = 1.0471976f * (static_cast<float>(i) + 0.17f * static_cast<float>(seed % 5));
			ring.push_back(c + V3{ std::cos(a) * r * wide[j] * k(i), std::sin(a) * r * wide[j] * k(i + 2), r * up[j] * 0.85f });
		}
		rings.push_back(ring);
	}
	b.block(rings);
}
void stones(Builder &b, Tint rock)
{
	rock.kind = Concrete;
	for (int i = 0; i < 15; ++i)
	{
		const float a = 2.4f * static_cast<float>(i), q = 10.0f * std::sqrt((static_cast<float>(i) + 0.3f) / 15.0f), shade = 0.8f + 0.06f * static_cast<float>((i * 5) % 7);
		b.tint = rock;
		b.tint.r *= shade; b.tint.g *= shade; b.tint.b *= shade;
		stone(b, { q * std::cos(a) * 1.15f, q * std::sin(a) * 0.9f, 1.2f + 4.2f * (1.0f - q / 10.0f) }, 3.6f - 0.12f * static_cast<float>(i), i);
	}
}
void firePit(Builder &b)
{
	b.tint = { 0.10f, 0.09f, 0.085f, 0.95f, 0.0f, Earth };
	b.plate(around(0.0f, 0.0f, 3.6f, 9), 0.0f, 0.35f, 0.1f);
	Tint rock = kPipeGrey;
	for (int i = 0; i < 9; ++i)
	{
		const float a = 0.6981317f * static_cast<float>(i);
		rock.r = rock.g = rock.b = 0.36f + 0.05f * static_cast<float>((i * 4) % 5);
		b.tint = rock;
		stone(b, { 4.1f * std::cos(a), 4.1f * std::sin(a), 0.5f }, 1.25f, i + 4);
	}
	b.tint = { 0.12f, 0.09f, 0.07f, 0.95f, 0.0f, Wood };
	for (int i = 0; i < 4; ++i)
	{
		const float a = 1.5707963f * static_cast<float>(i) + 0.4f;
		bar(b, { 2.8f * std::cos(a), 2.8f * std::sin(a), 0.4f }, { -0.5f * std::cos(a), -0.5f * std::sin(a), 2.4f }, 0.45f);
	}
}
void oilTank(Builder &b)
{
	const Tint old = { 0.36f, 0.30f, 0.27f, 0.7f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.75f };
	b.tint = old;
	b.turned({ 0.0f, 0.0f, 6.2f }, { 0.0f, 0.0f, 16.4f }, { { 0.0f, 2.0f }, { 0.06f, 5.1f }, { 0.10f, 5.3f }, { 0.13f, 5.0f }, { 0.48f, 5.0f }, { 0.50f, 5.25f }, { 0.52f, 5.0f }, { 0.86f, 5.0f }, { 0.89f, 5.3f }, { 0.92f, 5.0f }, { 1.0f, 1.4f } }, 14);
	b.tint = kOldIron;
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
		{
			bar(b, { x * 4.0f, y * 4.0f, 0.0f }, { x * 3.3f, y * 3.3f, 7.0f }, 0.38f);
			b.box(x * 4.0f - 0.8f, x * 4.0f + 0.8f, y * 4.0f - 0.8f, y * 4.0f + 0.8f, 0.0f, 0.3f);
		}
	for (float s : { -1.0f, 1.0f })
	{
		bar(b, { -3.9f, s * 3.9f, 2.0f }, { 3.7f, s * 3.7f, 4.8f }, 0.22f);
		bar(b, { s * 3.9f, 3.9f, 2.0f }, { s * 3.7f, -3.7f, 4.8f }, 0.22f);
	}
	b.tint = kSteel;
	pipe(b, { { 0.0f, 0.0f, 15.8f }, { 0.0f, 0.0f, 17.0f }, { 5.9f, 0.0f, 17.0f }, { 5.9f, 0.0f, 4.4f } }, 0.5f, 8);
}
// Rags on poles, over what must stay dry.
void tent(Builder &b)
{
	const float l = 13.4f, w = 8.2f;
	b.tint = kPole;
	for (float x : { -l + 0.4f, 0.0f, l - 0.4f })
	{
		bar(b, { x, -w + 0.4f, 0.0f }, { x, -w + 0.4f, 9.2f }, 0.32f);
		bar(b, { x, w - 0.4f, 0.0f }, { x, w - 0.4f, 11.6f }, 0.32f);
	}
	const Tint rags[4] = { { 0.36f, 0.24f, 0.11f, 0.95f, 0.0f, Cloth, 0.30f, 0.20f, 0.09f, 0.6f }, { 0.13f, 0.24f, 0.13f, 0.95f, 0.0f, Cloth, 0.10f, 0.19f, 0.10f, 0.6f }, { 0.20f, 0.29f, 0.21f, 0.95f, 0.0f, Cloth, 0.15f, 0.23f, 0.16f, 0.6f }, { 0.34f, 0.13f, 0.09f, 0.95f, 0.0f, Cloth, 0.27f, 0.10f, 0.07f, 0.6f } };
	for (int i = 0; i < 4; ++i)
	{
		const float y0 = -w + w * 0.5f * static_cast<float>(i), y1 = y0 + w * 0.5f + 0.3f;
		auto edge = [&](float x) {
			const float sag = 0.9f * (1.0f - (x / l) * (x / l));
			auto z = [&](float y) { return 10.6f + y * 0.15f - sag * (1.0f - (y / w) * (y / w)) + 0.12f * static_cast<float>(i & 1); };
			return Ring{ { x, y0, z(y0) }, { x, y1, z(y1) }, { x, y1, z(y1) + 0.3f }, { x, y0, z(y0) + 0.3f } };
		};
		b.tint = rags[i];
		b.block({ edge(-l), edge(-l * 0.55f), edge(0.0f), edge(l * 0.55f), edge(l) });
	}
}
void cableDrum(Builder &b)
{
	b.tint = kOldWood;
	b.turned({ 0.0f, -5.6f, 6.6f }, { 0.0f, 5.6f, 6.6f }, { { 0.0f, 6.5f }, { 0.13f, 6.5f }, { 0.13f, 3.4f }, { 0.87f, 3.4f }, { 0.87f, 6.5f }, { 1.0f, 6.5f } }, 16);
	b.tint = kCable;
	b.turned({ 0.0f, -4.0f, 6.6f }, { 0.0f, 4.0f, 6.6f }, { { 0.0f, 5.2f }, { 0.12f, 5.35f }, { 0.25f, 5.2f }, { 0.38f, 5.35f }, { 0.5f, 5.2f }, { 0.62f, 5.35f }, { 0.75f, 5.2f }, { 0.88f, 5.35f }, { 1.0f, 5.2f } }, 16);
	b.tint = kOldIron;
	for (float s : { -1.0f, 1.0f })
		b.turned({ 0.0f, s * 5.4f, 6.6f }, { 0.0f, s * 5.9f, 6.6f }, { { 0.0f, 1.5f }, { 1.0f, 1.4f } }, 10);
}
// A low shed of ribbed tin that the crane stands on.
void craneFoot(Builder &b, Tint tin)
{
	b.tint = tin;
	b.box(-7.9f, 7.9f, -9.6f, 9.6f, 0.0f, 4.0f, 0.25f);
	std::vector<V3> ribs;
	for (int i = 0; i < 11; ++i)
		ribs.push_back({ 0.0f, -8.5f + 1.7f * static_cast<float>(i), 0.0f });
	at(b, ribs);
	b.plaque({ 0.0f, 0.0f, 4.0f }, kFore, kLeft, 15.2f, 0.9f, 0.3f, 0.12f);
	b.plaque({ 7.9f, 0.0f, 2.0f }, kLeft, kUp, 0.9f, 3.4f, 0.28f, 0.12f);
	b.plaque({ -7.9f, 0.0f, 2.0f }, kRight, kUp, 0.9f, 3.4f, 0.28f, 0.12f);
	once(b);
	b.tint = kHazard;
	b.plaque({ 0.0f, 9.6f, 2.0f }, kAft, kUp, 15.0f, 1.3f, 0.12f);
	b.plaque({ 0.0f, -9.6f, 2.0f }, kFore, kUp, 15.0f, 1.3f, 0.12f);
}
void engineHouse(Builder &b)
{
	b.tint = kWhiteTin;
	b.box(-3.2f, 3.2f, -2.8f, 2.8f, 0.0f, 6.2f, 0.25f);
	b.tint = kTrim;
	b.louvre({ 0.0f, 2.8f, 3.0f }, kAft, kUp, 5.0f, 4.4f, 6, 0.18f);
	b.louvre({ 0.0f, -2.8f, 3.0f }, kFore, kUp, 5.0f, 4.4f, 6, 0.18f);
	b.louvre({ 3.2f, 0.0f, 3.0f }, kLeft, kUp, 4.4f, 4.4f, 6, 0.18f);
	b.louvre({ -3.2f, 0.0f, 3.0f }, kRight, kUp, 4.4f, 4.4f, 6, 0.18f);
	b.tint = kWhiteTin;
	b.box(-1.8f, 1.8f, -1.6f, 1.6f, 6.2f, 9.0f, 0.2f);
	b.tint = kGlass;
	b.plaque({ 1.8f, 0.0f, 7.7f }, kLeft, kUp, 2.4f, 1.6f, 0.08f);
	b.plaque({ 0.0f, 1.6f, 7.7f }, kAft, kUp, 2.6f, 1.6f, 0.08f);
	b.plaque({ 0.0f, -1.6f, 7.7f }, kFore, kUp, 2.6f, 1.6f, 0.08f);
}
// A tall post with two lamps, leaning in over the site.
void lampPost(Builder &b, V3 foot, V3 in)
{
	b.tint = kSteel;
	const V3 top = foot + kUp * 37.5f + in * 1.6f;
	b.turned(foot, top, { { 0.0f, 1.3f }, { 0.02f, 1.3f }, { 0.03f, 0.85f }, { 1.0f, 0.42f } }, 8);
	const V3 side = unit(cross(kUp, in));
	b.tint = kBlack;
	b.block({ { top - side * 2.3f - in * 0.4f, top + side * 2.3f - in * 0.4f, top + side * 2.3f - in * 0.4f + kUp * 0.7f, top - side * 2.3f - in * 0.4f + kUp * 0.7f }, { top - side * 2.3f + in * 0.4f, top + side * 2.3f + in * 0.4f, top + side * 2.3f + in * 0.4f + kUp * 0.7f, top - side * 2.3f + in * 0.4f + kUp * 0.7f } });
	for (float s : { -1.4f, 1.4f })
	{
		const V3 c = top + side * s + in * 0.5f + kUp * 0.6f, way = unit(in - kUp * 0.7f);
		b.tint = kBlack;
		b.turned(c - way * 0.8f, c + way * 0.9f, { { 0.0f, 0.6f }, { 0.5f, 1.25f }, { 1.0f, 1.3f } }, 9);
		b.tint = kLamp;
		b.turned(c + way * 0.85f, c + way * 1.0f, { { 0.0f, 1.12f }, { 1.0f, 1.0f } }, 9);
	}
}
// Where the fence runs, from the open corner round: front, far side, back, open side.
Line fenceWay(const Site &s)
{
	const bool left = s.open == 'L';
	const float near = left ? s.y1 : s.y0, far = left ? s.y0 : s.y1;
	Line way = { { s.x1, s.across }, { s.x1, far }, { s.x0, far }, { s.x0, near }, { s.along, near } };
	if (s.across > s.y1) // nothing along the front
		way.erase(way.begin());
	return way;
}
// Panels of reed on a foot of field stones, iron posts between.
void reedFence(Builder &b, const Line &way, float z)
{
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 from = { way[i].x, way[i].y, z }, d = V3{ way[i + 1].x, way[i + 1].y, z } - from;
		const float length = std::sqrt(dot(d, d));
		const int n = std::max(static_cast<int>(std::lround(length / 22.0f)), 1);
		const float l = length / static_cast<float>(n);
		b.aim(from, 0.0f, std::atan2(d.y, d.x) * 57.29578f);
		std::vector<V3> panels;
		for (int k = 0; k < n; ++k)
			panels.push_back({ l * static_cast<float>(k), 0.0f, 0.0f });
		at(b, panels);
		b.tint = kFieldStone;
		b.box(0.0f, l, -0.75f, 0.75f, -0.2f, 2.7f, 0.3f);
		Line plan;
		const int ridges = 9;
		for (int side = 0; side < 2; ++side)
			for (int k = 0; k <= ridges * 2; ++k)
			{
				const float t = static_cast<float>(side ? ridges * 2 - k : k) / static_cast<float>(ridges * 2), out = (k & 1) ? 0.62f : 0.34f;
				plan.push_back({ 0.3f + (l - 0.6f) * t, side ? out : -out });
			}
		b.tint = kReed;
		b.plate(plan, 2.6f, 15.7f);
		for (int k = 0; k < 5; ++k) // some stand higher
			b.box(l * (0.08f + 0.19f * static_cast<float>(k)), l * (0.17f + 0.19f * static_cast<float>(k)), -0.3f, 0.3f, 15.6f, 16.1f + 0.22f * static_cast<float>((k * 3) % 4));
		b.tint = kBamboo;
		for (float h : { 5.4f, 9.4f, 13.4f })
			for (float side : { -0.72f, 0.72f })
				bar(b, { 0.0f, side, h }, { l, side, h }, 0.26f);
		panels.push_back({ length, 0.0f, 0.0f });
		at(b, panels);
		b.tint = kPostIron;
		b.box(-0.55f, 0.55f, -0.95f, 0.95f, -0.2f, 16.9f, 0.15f);
		once(b);
	}
	b.level();
}
// What was pasted on the outside of it: red and green sheets, a star, big signs.
void posters(Builder &b, V3 from, V3 to, float outside)
{
	const V3 d = to - from, way = unit(d) * outside, out = unit(cross(way, kUp)); // way: to the right, seen from outside
	const float length = std::sqrt(dot(d, d));
	const int n = std::max(static_cast<int>(length / 21.0f), 1);
	const V3 start = outside > 0.0f ? from : to;
	const Tint green = { 0.10f, 0.33f, 0.20f, 0.8f, 0.0f, Smooth }, paper = { 0.80f, 0.77f, 0.68f, 0.85f, 0.0f, Smooth }, blue = { 0.13f, 0.24f, 0.46f, 0.8f, 0.0f, Smooth }, yellow = { 0.80f, 0.56f, 0.12f, 0.8f, 0.0f, Smooth }, plum = { 0.62f, 0.10f, 0.26f, 0.8f, 0.0f, Smooth };
	for (int i = 0; i < n; ++i)
	{
		const V3 o = start + way * (length * (static_cast<float>(i) + 0.5f) / static_cast<float>(n)) + out * 0.98f;
		auto p = [&](float x, float z) { return o + way * x + kUp * z; };
		slogan(b, p(-0.5f, 12.6f), way, kUp, 15.0f, 3.4f, (i & 1) ? "gpsm" : "wpko");
		b.tint = (i & 1) ? green : blue;
		b.plaque(p(-6.4f, 6.9f), way, kUp, 5.0f, 6.6f, 0.16f);
		b.tint = kGold;
		b.starOn(p(-6.4f, 7.5f) + out * 0.16f, way, kUp, 1.7f, 0.1f);
		b.tint = paper;
		b.plaque(p(-0.6f, 7.1f), way, kUp, 5.4f, 5.6f, 0.2f);
		b.tint = kSealRed;
		b.plaque(p(-0.6f, 8.2f) + out * 0.2f, way, kUp, 4.2f, 1.8f, 0.06f);
		sign(b, p(-0.6f, 5.9f) + out * 0.2f, way, kUp, 2.2f, (i & 1) ? 'w' : 'g');
		b.tint = (i & 1) ? yellow : plum;
		b.plaque(p(5.6f, 6.4f), way, kUp, 5.6f, 7.0f, 0.14f);
		b.tint = (i & 1) ? kSealRed : kGold;
		sign(b, p(5.6f, 6.6f) + out * 0.14f, way, kUp, 4.4f, (i & 1) ? 's' : 'm');
		b.tint = kSealRed;
		b.plaque(p(-1.8f, 3.4f), way, kUp, 9.0f, 1.5f, 0.24f);
	}
}
// Boards of every sort nailed side by side, no two alike.
void boardFence(Builder &b, const Line &way, float z, float inside)
{
	const Tint sorts[6] = { { 0.40f, 0.28f, 0.18f, 0.92f, 0.0f, Wood }, { 0.56f, 0.44f, 0.31f, 0.92f, 0.0f, Wood }, { 0.30f, 0.23f, 0.18f, 0.92f, 0.0f, Wood }, { 0.46f, 0.42f, 0.37f, 0.92f, 0.0f, Wood }, { 0.50f, 0.32f, 0.17f, 0.92f, 0.0f, Wood }, { 0.35f, 0.33f, 0.31f, 0.92f, 0.0f, Wood } };
	for (size_t i = 0; i + 1 < way.size(); ++i)
	{
		const V3 from = { way[i].x, way[i].y, z }, d = V3{ way[i + 1].x, way[i + 1].y, z } - from;
		const float length = std::sqrt(dot(d, d));
		const int n = std::max(static_cast<int>(std::lround(length / 1.75f)), 1);
		const float w = length / static_cast<float>(n);
		b.aim(from, 0.0f, std::atan2(d.y, d.x) * 57.29578f);
		for (int kind = 0; kind < 6; ++kind)
		{
			std::vector<V3> all;
			for (int k = 0; k < n; ++k)
				if ((k * 5 + k / 6 + k / 11) % 6 == kind)
					all.push_back({ w * static_cast<float>(k), 0.0f, 0.0f });
			if (all.empty())
				continue;
			at(b, all);
			b.tint = sorts[kind];
			const float h = 14.6f + 0.42f * static_cast<float>((kind * 5) % 6), y = 0.10f * static_cast<float>(kind % 3), cut = 0.7f * static_cast<float>(kind % 3 - 1);
			b.block({ { { 0.05f, y - 0.3f, -0.2f }, { w - 0.05f, y - 0.3f, -0.2f }, { w - 0.05f, y + 0.3f, -0.2f }, { 0.05f, y + 0.3f, -0.2f } }, { { 0.05f, y - 0.3f, h }, { w - 0.05f, y - 0.3f, h + cut }, { w - 0.05f, y + 0.3f, h + cut }, { 0.05f, y + 0.3f, h } } }, false);
		}
		once(b);
		b.tint = kOldWood;
		for (float h : { 3.6f, 11.2f }) // rails and posts within
			b.box(0.0f, length, std::min(inside * 0.35f, inside * 1.0f), std::max(inside * 0.35f, inside * 1.0f), h, h + 1.0f);
		const int posts = std::max(static_cast<int>(length / 18.0f), 1);
		std::vector<V3> all;
		for (int k = 0; k <= posts; ++k)
			all.push_back({ (length - 1.2f) * static_cast<float>(k) / static_cast<float>(posts) + 0.6f, 0.0f, 0.0f });
		at(b, all);
		b.box(-0.6f, 0.6f, std::min(inside * 0.9f, inside * 2.0f), std::max(inside * 0.9f, inside * 2.0f), -0.2f, 14.0f);
		once(b);
	}
	b.level();
}
void site(Builder &b, const Site &s)
{
	b.metre = 0.11f;
	b.plates = 1.25f;
	const Line way = fenceWay(s);
	const float outside = s.open == 'L' ? 1.0f : -1.0f; // to the left of the way, or to its right
	b.on(s.joint, s.joint);
	if (s.side == 'a')
		fence(b, way, s.z, 14.0f);
	else if (s.side == 'n')
		reedFence(b, way, s.z);
	else
		boardFence(b, way, s.z, -outside);
	b.use(kSteel);
	const Tint wood = s.side == 'a' ? kPine : s.side == 'n' ? kYellowWood : kOldWood;
	for (const Thing &t : s.things)
	{
		b.on(t.joint, t.joint);
		b.use(kPlain);
		b.aim({ static_cast<float>(t.x), static_cast<float>(t.y), s.z + static_cast<float>(t.z) }, 0.0f, static_cast<float>(t.turn));
		switch (t.what)
		{
		case 'P': pipes(b, kPipeGrey); break;
		case 'T': timber(b, wood); break;
		case 'L': logs(b); break;
		case 'G': girders(b, kRedLead); break;
		case 'I': girders(b, kPitch); break;
		case 'S': planks(b, kGreyWood); break;
		case 'K': bricks(b, s.side == 'u' ? kMixedStone : kPaleBrick); break;
		case 'C': crate(b, b.origin, 11.6f, 11.8f, 10.6f, static_cast<float>(t.turn), kStainedCrate); break;
		case 'N': container(b, kBlueBox); break;
		case 'n': container(b, kRedBox); break;
		case 'M': cabin(b); break;
		case 'E': generator(b); break;
		case 'W': fuelTrailer(b); break;
		case 'B': boxes(b, kPlank); break;
		case 'H': stones(b, { 0.42f, 0.35f, 0.31f, 0.9f, 0.0f, Concrete }); break;
		case 'F': firePit(b); break;
		case 'O': oilTank(b); break;
		case 'D': tent(b); break;
		case 'J': cableDrum(b); break;
		case 'U': logs(b); break;
		case 'R': craneFoot(b, s.side == 'a' ? kNavyTin : kGreyTin); break;
		case 'Y': engineHouse(b); break;
		case 'Z':
			b.tint = kSteel;
			b.turned({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 17.0f }, { { 0.0f, 0.45f }, { 0.9f, 0.4f }, { 0.9f, 0.9f }, { 1.0f, 0.7f } }, 7);
			break;
		case 'A':
			b.level();
			for (int i = 0; i < 4; ++i)
			{
				const float x = (i & 1) ? s.x1 : s.x0, y = (i & 2) ? s.y1 : s.y0;
				if ((i & 1) && ((i & 2) != 0) == (s.open == 'L'))
					continue; // where one drives in
				if (s.x1 - s.x0 < 70.0f && i != 2)
					continue; // a small site has one
				const V3 in = { (i & 1) ? -0.7071f : 0.7071f, (i & 2) ? -0.7071f : 0.7071f, 0.0f };
				lampPost(b, V3{ x, y, s.z } + in * 1.9f, in);
			}
			break;
		case 'Q':
			b.level();
			posters(b, { way[0].x, way[0].y, s.z }, { way[1].x, way[1].y, s.z }, -outside);
			{
				const size_t left = s.open == 'L' ? way.size() - 2 : 1;
				posters(b, { way[left].x, way[left].y, s.z }, { way[left + 1].x, way[left + 1].y, s.z }, -outside);
			}
			break;
		case 'X':
			b.level();
			b.tint = kBeaten;
			b.box(s.x0 + 2.0f, s.x1 - 2.0f, s.y0 + 2.0f, s.y1 - 2.0f, s.z - 0.2f, s.z + 0.35f);
			break;
		default: break;
		}
		b.use(b.tint);
	}
}

// Four chords and what braces them: from one end to the other, so wide, that way up.
void lattice(Builder &b, V3 from, V3 to, V3 up, float w, float h, int bays, float r)
{
	const V3 way = unit(to - from), side = unit(cross(up, way)) * (w * 0.5f), rise = unit(up) * (h * 0.5f), step = (to - from) * (1.0f / static_cast<float>(bays));
	const V3 c[4] = { rise * -1.0f - side, rise * -1.0f + side, rise + side, rise - side };
	for (V3 k : c)
		bar(b, from + k, to + k, r * 1.35f);
	for (int half = 0; half < 2; ++half)
	{
		std::vector<Stamp> all;
		for (int i = half; i < bays; i += 2)
			all.push_back({ b.part, step * static_cast<float>(i) });
		b.stamps = all;
		for (int k = 0; k < 4; ++k)
		{
			const V3 p = c[k], q = c[(k + 1) % 4];
			bar(b, from + (half ? p : q), from + step + (half ? q : p), r * 0.8f);
			bar(b, from + p, from + q, r * 0.8f);
		}
	}
	b.stamps = { { b.part } };
}
void crane(Builder &b, const Crane &c, bool ours)
{
	b.metre = 0.11f;
	const Tint steel = ours ? kCraneTeal : kCraneOrange, weight = ours ? kBlueBox : Tint{ 0.72f, 0.66f, 0.08f, 0.5f, 0.0f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f };
	const bool down = std::fabs(c.way.z) > 0.7f; // folded
	const V3 level = down ? c.up : c.way, across = unit(cross(kUp, level)), side = cross(c.up, c.way);
	b.on("CYLINDER01", "CYLINDER01");
	b.tint = kCast;
	b.turned(c.foot - kUp * 0.1f, c.foot + kUp * 2.5f, { { 0.0f, 6.6f }, { 0.75f, 6.6f }, { 1.0f, 6.0f } }, 8);
	b.tint = kHazard;
	b.turned(c.foot + kUp * 2.4f, c.foot + kUp * 2.9f, { { 0.0f, 5.2f }, { 1.0f, 5.2f } }, 16);
	b.on("BOX07", "BOX07");
	b.tint = steel;
	const V3 base = { c.turn.x, c.turn.y, c.turn.z - 10.2f };
	lattice(b, base, base + kUp * 20.6f, level, 7.2f, 7.2f, 4, 0.34f);
	b.on("BOX03", "BOX03");
	b.tint = steel;
	const V3 mast = c.mast + kUp * 0.4f;
	lattice(b, mast, mast + kUp * 66.0f, level, 5.0f, 5.0f, 14, 0.30f);
	const V3 apex = c.mast + kUp * 72.6f;
	for (float x : { -1.0f, 1.0f })
		for (float y : { -1.0f, 1.0f })
			bar(b, mast + kUp * 66.0f + level * (2.5f * x) + across * (2.5f * y), apex, 0.36f);
	b.tint = kWhiteTin; // the driver's cabin
	const V3 house = c.mast + kUp * 50.5f + across * 4.2f;
	auto ring = [&](float z, float k) { return Ring{ house + kUp * z + level * (2.2f * k) + across * 1.7f, house + kUp * z - level * 2.2f + across * 1.7f, house + kUp * z - level * 2.2f - across * 1.7f, house + kUp * z + level * (2.2f * k) - across * 1.7f }; };
	b.block({ ring(-2.4f, 0.8f), ring(-0.2f, 1.15f), ring(2.4f, 1.0f) });
	b.tint = kGlass;
	b.plaque(house + level * 2.38f + kUp * 1.0f, across, unit(kUp * 2.6f - level * 0.33f), 2.8f, 2.1f, 0.1f);
	b.plaque(house + across * 1.7f + kUp * 1.0f, level * -1.0f, kUp, 3.2f, 1.9f, 0.1f);
	b.on("BOX64", "BOX64");
	b.tint = steel;
	lattice(b, c.pivot - c.way * 26.0f, c.pivot + c.way * 47.0f, c.up, 4.6f, 4.6f, 16, 0.28f);
	b.tint = kSteel;
	const V3 trolley = c.rope + c.up * 0.2f;
	b.block({ { trolley - c.way * 1.4f - side * 1.9f, trolley - c.way * 1.4f + side * 1.9f, trolley - c.way * 1.4f + side * 1.9f + c.up * 0.9f, trolley - c.way * 1.4f - side * 1.9f + c.up * 0.9f }, { trolley + c.way * 1.4f - side * 1.9f, trolley + c.way * 1.4f + side * 1.9f, trolley + c.way * 1.4f + side * 1.9f + c.up * 0.9f, trolley + c.way * 1.4f - side * 1.9f + c.up * 0.9f } });
	b.on("BOX65", "BOX65"); // the stays: along the jib while it is folded
	b.tint = kCable;
	const V3 stay = down ? c.way * -45.7f : c.way * -44.2f + c.up * 12.3f, rear = down ? c.way * 26.0f : c.way * 22.6f + c.up * 12.0f;
	for (float s : { -0.7f, 0.7f })
		bar(b, c.stay + side * s, c.stay + stay + side * (s * 0.3f), 0.2f);
	b.on("BOX13", "BOX13");
	b.tint = kCable;
	for (float s : { -0.7f, 0.7f })
		bar(b, c.rear + side * s, c.rear + rear + side * (s * 0.3f), 0.2f);
	b.on("BOX08", "BOX08");
	b.tint = weight;
	const V3 w = c.weight - c.up * 0.2f;
	auto block = [&](float t, float grow) { const V3 o = w + c.way * t; return Ring{ o - side * (3.4f + grow) - c.up * (2.6f + grow), o + side * (3.4f + grow) - c.up * (2.6f + grow), o + side * (3.4f + grow) + c.up * (2.6f + grow), o - side * (3.4f + grow) + c.up * (2.6f + grow) }; };
	b.block({ block(-4.0f, 0.0f), block(4.0f, 0.0f) });
	for (float t : { -2.6f, 0.0f, 2.6f })
		b.block({ block(t - 0.35f, 0.22f), block(t + 0.35f, 0.22f) });
	b.on("BOX66", "BOX66");
	b.tint = kCable;
	for (float s : { -0.45f, 0.45f })
		bar(b, c.rope + side * s, V3{ c.rope.x, c.rope.y, c.hook.z } + side * s, 0.16f);
	b.on("BOX14", "BOX14");
	b.tint = kHazard;
	const V3 k = c.hook;
	b.turned(k - side * 0.7f - kUp * 0.4f, k + side * 0.7f - kUp * 0.4f, { { 0.0f, 1.0f }, { 1.0f, 1.0f } }, 9);
	b.tint = kGunmetal;
	pipe(b, { k - kUp * 1.0f, k - kUp * 1.9f, k - kUp * 2.6f + level * 0.8f, k - kUp * 3.2f, k - kUp * 2.8f - level * 0.9f }, 0.3f, 6);
}

// Posts, rails and braces round a box, and beams across its top.
void cage(Builder &b, const Cage &c, char side)
{
	const float x = c.x1 - c.x0, y = c.y1 - c.y0, h = c.z1 - c.z0;
	const float bay = side == 'a' ? 14.0f : side == 'n' ? 11.0f : 9.0f, r = side == 'a' ? 0.42f : side == 'n' ? 0.36f : 0.40f, past = side == 'n' ? 1.5f : 0.0f;
	const int nx = std::max(static_cast<int>(std::lround(x / bay)), 1), ny = std::max(static_cast<int>(std::lround(y / bay)), 1), nz = std::max(static_cast<int>(std::lround(h / (side == 'a' ? 16.0f : side == 'n' ? 9.0f : 11.0f))), 1);
	const float sx = x / static_cast<float>(nx), sy = y / static_cast<float>(ny), sz = h / static_cast<float>(nz);
	b.tint = side == 'a' ? kSteel : side == 'n' ? kBamboo : kLattice;
	const V3 o = { c.x0, c.y0, c.z0 };
	auto put = [&](int i, int j, int k) { return Stamp{ b.part, { sx * static_cast<float>(i), sy * static_cast<float>(j), sz * static_cast<float>(k) } }; };
	std::vector<Stamp> posts, alongX, alongY;
	for (int i = 0; i <= nx; ++i)
		for (int j = 0; j <= ny; ++j)
			if (i == 0 || j == 0 || i == nx || j == ny)
				posts.push_back(put(i, j, 0));
	for (int k = side == 'a' ? 0 : 1; k <= nz; ++k)
	{
		for (int j = 0; j <= ny; ++j)
			if (j == 0 || j == ny || k == nz)
				alongX.push_back(put(0, j, k));
		for (int i = 0; i <= nx; ++i)
			if (i == 0 || i == nx || k == nz)
				alongY.push_back(put(i, 0, k));
	}
	b.stamps = posts;
	bar(b, o, o + kUp * (h + past), r);
	b.stamps = alongX;
	bar(b, o - kFore * past, o + kFore * (x + past), r * 0.9f);
	b.stamps = alongY;
	bar(b, o - kLeft * past, o + kLeft * (y + past), r * 0.9f);
	if (side != 'n') // braced crosswise
		for (int half = 0; half < 2; ++half)
		{
			std::vector<Stamp> dx, dy, top;
			for (int k = 0; k < nz; ++k)
			{
				for (int i = 0; i < nx; ++i)
					if (side == 'u' || ((i + k) & 1) == half)
						dx.push_back(put(i, 0, k)), dx.push_back(put(i, ny, k));
				for (int j = 0; j < ny; ++j)
					if (side == 'u' || ((j + k) & 1) == half)
						dy.push_back(put(0, j, k)), dy.push_back(put(nx, j, k));
			}
			if (side == 'a')
				for (int i = 0; i < nx; ++i)
					for (int j = 0; j < ny; ++j)
						if (((i + j) & 1) == half)
							top.push_back(put(i, j, nz));
			const V3 lo = half ? kUp * sz : V3{ 0.0f, 0.0f, 0.0f }, hi = kUp * sz - lo;
			if (!dx.empty())
			{
				b.stamps = dx;
				bar(b, o + lo, o + hi + kFore * sx, r * 0.62f);
			}
			if (!dy.empty())
			{
				b.stamps = dy;
				bar(b, o + lo, o + hi + kLeft * sy, r * 0.62f);
			}
			if (!top.empty())
			{
				b.stamps = top;
				bar(b, o + (half ? kLeft * sy : V3{ 0.0f, 0.0f, 0.0f }), o + kFore * sx + (half ? V3{ 0.0f, 0.0f, 0.0f } : kLeft * sy), r * 0.55f);
			}
		}
	else // planks to walk on, lashed at two of its sides
	{
		b.tint = kPaling;
		b.tint.r *= 0.72f; b.tint.g *= 0.72f; b.tint.b *= 0.72f;
		b.stamps = { { b.part } };
		b.box(c.x0 - 0.6f, c.x1 + 0.6f, c.y0 + 0.3f, c.y0 + 2.2f, c.z0 + sz + 0.4f, c.z0 + sz + 0.8f);
		b.box(c.x0 + 0.3f, c.x0 + 2.2f, c.y0 + 2.4f, c.y1 + 0.6f, c.z0 + sz + 0.4f, c.z0 + sz + 0.8f);
	}
	b.stamps = { { b.part } };
}
void scaffold(Builder &b, const Frame &f)
{
	b.metre = 0.11f;
	b.plates = 1.25f;
	for (const Cage &c : f.cages)
	{
		b.on(c.joint, c.joint);
		if (c.what == 'c')
		{
			cage(b, c, f.side);
			continue;
		}
		b.tint = f.side == 'a' ? kSlab : f.side == 'n' ? kYard : kBeaten;
		const float top = std::max(c.z1, c.z0 + 0.3f);
		if (c.what == 'o')
			b.plate(around((c.x0 + c.x1) * 0.5f, (c.y0 + c.y1) * 0.5f, (c.x1 - c.x0) * 0.49f, 14), c.z0 - 0.2f, std::min(top, c.z0 + 1.2f), 0.3f);
		else
			b.box(c.x0, c.x1, c.y0, c.y1, c.z0 - 0.2f, top, 0.15f);
	}
}

// ---- a boat ---------------------------------------------------------------------------------------

// The torpedo boat: a tan hull with a rust line under its rim, a low wheelhouse, a lattice mast.
void torpedoBoat(Builder &b)
{
	const Tint tan = { 0.62f, 0.52f, 0.30f, 0.55f, 0.1f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.18f }, below = { 0.40f, 0.36f, 0.27f, 0.65f, 0.1f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f }, deck = { 0.36f, 0.36f, 0.37f, 0.7f, 0.0f, Smooth };
	b.metre = 0.15f;
	b.plates = 1.6f;
	// Across the hull from the keel up: the bow raked, the rim falling from bow to stern.
	const struct { float x, w, rim, lean; } ribs[] = { { -43.6f, 9.4f, 4.4f, 0.0f }, { -30.0f, 10.4f, 4.9f, 0.2f }, { -5.0f, 11.0f, 6.0f, 0.6f }, { 14.0f, 10.4f, 7.4f, 1.6f }, { 28.0f, 8.0f, 8.7f, 3.6f }, { 38.0f, 5.0f, 9.4f, 6.0f }, { 47.6f, 0.5f, 9.9f, 10.0f } };
	const auto hull = [&](float from, float to, float out, float shrink) { // from..to: 0 keel, 1 water, 2 rim
		std::vector<Ring> rings;
		for (const auto &p : ribs)
		{
			const auto at = [&](float t) {
				const float z = t < 1.0f ? -4.3f + 4.3f * t : (t - 1.0f) * p.rim, w = (t < 1.0f ? 0.55f + 0.27f * t : 0.82f + 0.18f * (t - 1.0f)) * p.w * shrink + out;
				return V3{ p.x - p.lean * (2.0f - t) * 0.72f, w, z };
			};
			const V3 low = at(from), high = at(to);
			rings.push_back({ { low.x, -low.y, low.z }, { low.x, low.y, low.z }, high, { high.x, -high.y, high.z } });
		}
		return rings;
	};
	b.on("HULL", "CHASSIS");
	b.tint = below;
	b.block(hull(0.0f, 1.02f, 0.0f, 1.0f));
	b.tint = tan;
	b.block(hull(1.0f, 1.80f, 0.0f, 1.0f));
	b.tint = { 0.42f, 0.24f, 0.11f, 0.7f, 0.0f, Smooth };
	b.block(hull(1.74f, 1.94f, 0.22f, 1.0f));
	b.tint = kWhiteLine;
	b.block(hull(1.92f, 2.02f, 0.12f, 1.0f));
	b.tint = deck;
	b.block(hull(1.96f, 2.06f, -0.6f, 1.0f));
	const auto rim = [&](float x) { return 4.4f + (x + 43.6f) * 0.0585f; };
	// The wheelhouse, its front a wedge; two walls run back from it round the well.
	b.tint = tan;
	auto house = [&](float x0, float mid, float front, float w, float z, float slope) { return Ring{ { x0, -w, z + slope * (x0 - 12.0f) }, { mid, -w, z + slope * (mid - 12.0f) }, { front, 0.0f, z + slope * (front - 12.0f) }, { mid, w, z + slope * (mid - 12.0f) }, { x0, w, z + slope * (x0 - 12.0f) } }; };
	b.block({ house(1.0f, 21.4f, 24.8f, 7.4f, 7.2f, 0.05f), house(1.0f, 18.4f, 21.8f, 7.0f, 13.0f, -0.02f), house(1.4f, 17.6f, 20.8f, 6.4f, 13.5f, -0.02f) });
	b.stamps = { { b.part, { 0.0f, 0.0f, 0.0f } }, { b.part, { 0.0f, -14.0f, 0.0f } } };
	b.slab({ { -11.0f, 6.4f }, { 12.6f, 7.4f }, { 12.6f, 15.0f }, { 1.4f, 11.8f }, { -11.0f, 8.4f } }, 6.7f, 7.3f, 0.12f);
	b.stamps = { { b.part, { 0.0f, 0.0f, 0.0f } } };
	b.tint = kGlass;
	for (float s : { -1.0f, 1.0f })
	{
		b.plaque({ 21.1f, s * 3.5f, 11.1f }, unit(V3{ -s * 0.42f, s * 0.91f, 0.0f }) * s, unit(V3{ -0.42f, 0.0f, 0.9f }), 5.0f, 2.2f, 0.1f);
		b.plaque({ 15.0f, s * 7.25f, 11.0f }, s > 0.0f ? kOnLeft : kFore, kUp, 4.4f, 1.9f, 0.1f);
	}
	b.tint = tan;
	b.box(8.0f, 11.0f, -3.6f, -1.2f, 13.0f, 14.0f, 0.2f);
	b.box(6.0f, 8.4f, 2.2f, 4.2f, 13.0f, 13.9f, 0.2f);
	b.box(-26.0f, -13.6f, -7.4f, 7.4f, 4.8f, 8.2f, 0.4f); // the house under the mast
	b.box(-23.6f, -20.8f, -5.2f, -2.4f, 8.0f, 9.0f, 0.2f);
	b.tint = kPale;
	for (int i = 0; i < 3; ++i) // white planks aft
		b.box(-41.0f + 4.2f * static_cast<float>(i), -38.0f + 4.2f * static_cast<float>(i), -6.6f, 6.6f, 4.4f, 5.2f, 0.1f);
	for (float y : { -3.2f, -0.6f })
	{
		const float x = 33.6f;
		b.turned({ x, y, rim(x) - 0.2f }, { x, y, rim(x) + 1.1f }, { { 0.0f, 0.8f }, { 0.5f, 0.5f }, { 0.8f, 0.9f }, { 1.0f, 0.7f } }, 10);
	}
	// Four tubes on either rim, a torpedo in each.
	for (float s : { -1.0f, 1.0f })
	{
		const V3 front = { 1.6f, s * 9.9f, 7.6f }, back = { -31.0f, s * 8.4f, 6.6f };
		b.tint = tan;
		for (int i = 0; i < 4; ++i)
			b.turned(front + (back - front) * (0.02f + 0.165f * static_cast<float>(i)), front + (back - front) * (0.175f + 0.165f * static_cast<float>(i)), { { 0.0f, 1.3f }, { 0.03f, 1.55f }, { 0.12f, 1.55f }, { 0.13f, 1.4f }, { 0.87f, 1.4f }, { 0.88f, 1.55f }, { 0.97f, 1.55f }, { 1.0f, 1.3f } }, 14);
		b.tint = kSteel;
		b.turned(front + (back - front) * 0.05f, front - (back - front) * 0.04f, { { 0.0f, 1.2f }, { 0.4f, 1.0f }, { 0.8f, 0.6f }, { 1.0f, 0.1f } }, 14);
		b.turned(front + (back - front) * 0.66f, back, { { 0.0f, 1.2f }, { 0.7f, 1.05f }, { 1.0f, 0.8f } }, 14);
		b.tint = tan;
		b.turned(back, back + (back - front) * 0.09f, { { 0.0f, 1.3f }, { 1.0f, 1.5f } }, 14);
	}
	// Mast.
	b.tint = kSteel;
	truss(b, { -10.4f, -1.4f, 8.0f }, { -9.6f, -1.0f, 27.4f }, { 0.0f, 2.6f, 0.0f }, 9, 0.16f);
	truss(b, { -7.6f, -1.4f, 8.0f }, { -8.6f, -1.0f, 27.4f }, { 0.0f, 2.6f, 0.0f }, 9, 0.16f);
	b.tint = kPale;
	b.turned({ -9.1f, 0.2f, 27.2f }, { -9.1f, 0.2f, 31.4f }, { { 0.0f, 1.7f }, { 0.6f, 1.8f }, { 0.62f, 1.95f }, { 0.72f, 1.95f }, { 0.74f, 1.8f }, { 1.0f, 0.4f } }, 14);
	b.tint = kGunmetal;
	b.rod({ -9.2f, 0.2f, 31.2f }, { -9.5f, 0.1f, 34.6f }, 0.24f, 6);
	b.on("LAMP", "LIGHT01|CHASSIS");
	b.tint = kRed;
	b.turned({ -9.5f, 0.1f, 34.4f }, { -9.5f, 0.1f, 35.9f }, { { 0.0f, 0.75f }, { 0.7f, 0.75f }, { 1.0f, 0.4f } }, 10);
	b.on("TEAM", "HOUSECOLOR01|CHASSIS");
	b.tint = kTeam;
	const struct { float x, y, l, w, h; } boxes[] = { { 37.6f, -2.6f, 1.4f, 2.0f, 1.0f }, { 35.5f, -2.8f, 1.4f, 2.0f, 1.0f }, { 32.6f, 4.6f, 2.2f, 2.4f, 1.2f }, { 26.8f, -3.7f, 3.0f, 5.6f, 2.0f }, { -38.6f, 5.2f, 3.2f, 2.8f, 1.6f }, { -39.8f, -5.2f, 3.2f, 2.8f, 1.6f } };
	for (const auto &p : boxes)
		b.box(p.x - p.l * 0.5f, p.x + p.l * 0.5f, p.y - p.w * 0.5f, p.y + p.w * 0.5f, rim(p.x) - 0.2f, rim(p.x) + p.h, 0.12f);
	b.box(-22.0f, -19.4f, -5.4f, -2.8f, 8.0f, 10.4f, 0.14f);
	b.box(-27.0f, -25.9f, 0.4f, 5.6f, 5.2f, 7.8f, 0.12f);
	b.block(hull(1.50f, 1.62f, 0.10f, 1.0f)); // a band round the hull
}
// What hangs from the battle drone while it mends something.
void arcWelder(Builder &b)
{
	b.metre = 0.2f;
	b.on("ARM", "ARCWELDER01");
	b.tint = kPale;
	b.block({ { { -0.42f, -0.36f, 2.0f }, { 0.42f, -0.36f, 2.0f }, { 0.42f, 0.36f, 2.0f }, { -0.42f, 0.36f, 2.0f } }, { { -0.62f, -0.54f, 3.0f }, { 0.62f, -0.54f, 3.0f }, { 0.62f, 0.54f, 3.0f }, { -0.62f, 0.54f, 3.0f } }, { { -0.66f, -0.58f, 8.4f }, { 0.66f, -0.58f, 8.4f }, { 0.66f, 0.58f, 8.4f }, { -0.66f, 0.58f, 8.4f } } });
	b.tint = kGunmetal;
	for (float z : { 4.0f, 5.6f, 6.2f, 7.8f })
		b.box(-0.70f, 0.70f, -0.62f, 0.62f, z, z + 0.26f, 0.04f);
	b.tint = kSteel;
	b.turned({ 0.0f, 0.0f, 2.1f }, { 0.0f, 0.0f, 0.0f }, { { 0.0f, 0.26f }, { 0.4f, 0.26f }, { 0.42f, 0.15f }, { 0.85f, 0.12f }, { 1.0f, 0.03f } }, 10);
}

// ---- what is thrown, fired and dropped -------------------------------------------------------------

// Fins standing off a tail: n of them, the first turned by from; each from the body to r.
void fins(Builder &b, float x0, float x1, float tip0, float tip1, float in, float r, int n, float from, float thick)
{
	for (int i = 0; i < n; ++i)
	{
		const float a = (from + 360.0f * static_cast<float>(i) / static_cast<float>(n)) * 0.0174533f, c = std::cos(a), s = std::sin(a);
		b.foil({ x1, in * c, in * s }, { x0, in * c, in * s }, { tip1, r * c, r * s }, { tip0, r * c, r * s }, { 0.0f, -s, c }, thick, thick * 0.6f);
	}
}
const Tint kShellPaint = { 0.60f, 0.53f, 0.36f, 0.5f, 0.1f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f }, kMissileWhite = { 0.80f, 0.82f, 0.82f, 0.4f, 0.1f, Sheet };
// A fat bomb with four fins in the team's colour. back: how far those reach behind it.
void bomb(Builder &b, const char *fin, float x0, float x1, float r, float back, float turn)
{
	b.metre = 0.2f;
	b.on("BOMB", "BOMB01");
	b.tint = kShellPaint;
	b.turned({ x0, 0.0f, 0.0f }, { x1, 0.0f, 0.0f }, { { 0.0f, r * 0.42f }, { 0.12f, r * 0.62f }, { 0.34f, r * 0.97f }, { 0.45f, r }, { 0.72f, r }, { 0.86f, r * 0.8f }, { 0.96f, r * 0.42f }, { 1.0f, r * 0.12f } }, 20);
	b.tint = kGunmetal;
	const float l = x1 - x0;
	for (float t : { 0.45f, 0.72f })
		b.turned({ x0 + l * t - 0.12f, 0.0f, 0.0f }, { x0 + l * t + 0.12f, 0.0f, 0.0f }, { { 0.0f, r * 1.03f }, { 1.0f, r * 1.03f } }, 20);
	b.tint = kHazard;
	b.turned({ x0 + l * 0.76f, 0.0f, 0.0f }, { x0 + l * 0.80f, 0.0f, 0.0f }, { { 0.0f, r * 0.96f }, { 1.0f, r * 0.92f } }, 20);
	b.tint = kSteel;
	b.turned({ x1 - 0.3f, 0.0f, 0.0f }, { x1 + 0.1f, 0.0f, 0.0f }, { { 0.0f, r * 0.2f }, { 1.0f, r * 0.13f } }, 10);
	for (float t : { 0.5f, 0.66f }) // where it hung
		b.box(x0 + l * t - 0.2f, x0 + l * t + 0.2f, -0.12f, 0.12f, r * 0.95f, r * 1.2f, 0.04f);
	b.on("FINS", fin);
	b.tint = kTeam;
	fins(b, x0 - back, x0 + l * 0.3f, x0 - back - 0.4f, x0 + l * 0.08f, r * 0.45f, r * 1.42f, 4, turn, 0.3f);
	b.turned({ x0 - back, 0.0f, 0.0f }, { x0 - back + l * 0.12f, 0.0f, 0.0f }, { { 0.0f, r * 1.3f }, { 1.0f, r * 1.3f }, { 1.0f, r * 1.18f }, { 0.0f, r * 1.18f }, { 0.0f, r * 1.3f } }, 20, false);
}
void anthraxBomb(Builder &b) { bomb(b, "HOUSECOLOR FINS|BOMB01", -8.6f, 7.1f, 2.95f, 2.4f, 45.0f); }
void clusterBomb(Builder &b) { bomb(b, "HOUSECOLOR01|BOMB01", -7.2f, 8.6f, 2.5f, 1.2f, 45.0f); }
void carpetBomb(Builder &b)
{
	const Tint green = { 0.66f, 0.55f, 0.32f, 0.55f, 0.1f, Smooth, 0.25f, 0.33f, 0.20f, 0.9f };
	b.metre = 0.2f;
	b.on("BOMB");
	b.tint = green;
	b.turned({ -2.6f, 0.0f, 0.0f }, { 9.2f, 0.0f, 0.0f }, { { 0.0f, 0.75f }, { 0.14f, 1.05f }, { 0.36f, 1.55f }, { 0.62f, 1.55f }, { 0.8f, 1.15f }, { 0.93f, 0.5f }, { 1.0f, 0.1f } }, 18);
	b.tint = kRed;
	b.turned({ 6.5f, 0.0f, 0.0f }, { 7.2f, 0.0f, 0.0f }, { { 0.0f, 1.2f }, { 1.0f, 0.95f } }, 18);
	b.tint = kGold;
	b.turned({ 4.6f, 0.0f, 0.0f }, { 5.0f, 0.0f, 0.0f }, { { 0.0f, 1.59f }, { 1.0f, 1.57f } }, 18);
	b.tint = kGunmetal;
	fins(b, -3.4f, 0.4f, -3.6f, -1.6f, 0.7f, 3.5f, 4, 45.0f, 0.22f);
}
void shell(Builder &b)
{
	b.metre = 0.2f;
	b.on("SHELL");
	b.tint = { 0.27f, 0.27f, 0.28f, 0.4f, 0.6f, Smooth };
	b.turned({ -2.05f, 0.0f, 0.0f }, { 3.15f, 0.0f, 0.0f }, { { 0.0f, 0.62f }, { 0.06f, 0.74f }, { 0.55f, 0.74f }, { 0.72f, 0.62f }, { 0.88f, 0.36f }, { 1.0f, 0.05f } }, 16);
	b.tint = kBronze;
	b.turned({ -1.6f, 0.0f, 0.0f }, { -1.25f, 0.0f, 0.0f }, { { 0.0f, 0.79f }, { 1.0f, 0.79f } }, 16);
	b.turned({ 2.45f, 0.0f, 0.0f }, { 3.2f, 0.0f, 0.0f }, { { 0.0f, 0.4f }, { 0.5f, 0.26f }, { 1.0f, 0.04f } }, 12);
	b.tint = kGold;
	b.turned({ 0.75f, 0.0f, 0.0f }, { 0.95f, 0.0f, 0.0f }, { { 0.0f, 0.77f }, { 1.0f, 0.76f } }, 16);
}
void patriotMissile(Builder &b)
{
	b.metre = 0.2f;
	b.on("HULL", "AVRAPTOR_M");
	b.tint = kMissileWhite;
	b.turned({ -3.15f, 0.0f, 0.0f }, { 1.75f, 0.0f, 0.0f }, { { 0.0f, 0.34f }, { 0.04f, 0.42f }, { 1.0f, 0.42f } }, 14);
	fins(b, -3.2f, -1.7f, -3.2f, -2.6f, 0.36f, 1.12f, 4, 45.0f, 0.1f);
	b.tint = kBore;
	b.turned({ -3.2f, 0.0f, 0.0f }, { -3.1f, 0.0f, 0.0f }, { { 0.0f, 0.28f }, { 1.0f, 0.3f } }, 12);
	b.tint = kGunmetal;
	for (float x : { -0.9f, 0.9f })
		b.turned({ x, 0.0f, 0.0f }, { x + 0.12f, 0.0f, 0.0f }, { { 0.0f, 0.44f }, { 1.0f, 0.44f } }, 14);
	b.on("TEAM", "HOUSECOLOR01|AVRAPTOR_M");
	b.tint = kTeam;
	b.turned({ 1.7f, 0.0f, 0.0f }, { 3.4f, 0.0f, 0.0f }, { { 0.0f, 0.43f }, { 0.3f, 0.37f }, { 0.7f, 0.2f }, { 1.0f, 0.02f } }, 14);
}
void tomahawkMissile(Builder &b)
{
	b.metre = 0.2f;
	b.on("HULL", "MISSILE01");
	b.tint = kMissileWhite;
	b.turned({ -12.0f, 0.0f, 0.0f }, { 12.2f, 0.0f, 0.0f }, { { 0.0f, 0.8f }, { 0.04f, 1.0f }, { 0.12f, 1.3f }, { 0.9f, 1.3f }, { 0.96f, 0.95f }, { 0.99f, 0.45f }, { 1.0f, 0.05f } }, 20);
	b.tint = kGunmetal;
	for (float x : { -8.9f, -4.2f, 3.6f, 9.4f })
		b.turned({ x, 0.0f, 0.0f }, { x + 0.18f, 0.0f, 0.0f }, { { 0.0f, 1.33f }, { 1.0f, 1.33f } }, 20);
	b.tint = kBore;
	b.turned({ -12.2f, 0.0f, 0.0f }, { -11.8f, 0.0f, 0.0f }, { { 0.0f, 0.62f }, { 1.0f, 0.7f } }, 14);
	b.tint = kDark; // where it breathes in
	b.slab({ { -6.6f, -1.95f }, { -3.6f, -1.95f }, { -3.2f, -1.2f }, { -7.6f, -1.2f } }, -0.7f, 0.7f, 0.12f);
	b.on("TEAM", "HOUSECOLOR01|MISSILE01");
	b.tint = kTeam;
	for (float s : { -1.0f, 1.0f })
		b.foil({ 2.4f, s * 1.15f, 0.1f }, { -0.6f, s * 1.15f, 0.1f }, { 0.6f, s * 4.6f, 0.1f }, { -1.2f, s * 4.6f, 0.1f }, kUp, 0.3f, 0.16f);
	fins(b, -11.8f, -9.4f, -12.1f, -10.6f, 0.9f, 3.0f, 4, 45.0f, 0.24f);
}
void maverick(Builder &b)
{
	b.metre = 0.2f;
	b.on("HULL", "AVWARTHOG_M");
	b.tint = { 0.22f, 0.28f, 0.19f, 0.5f, 0.1f, Smooth };
	b.turned({ -4.0f, 0.0f, 0.0f }, { 4.0f, 0.0f, 0.0f }, { { 0.0f, 0.36f }, { 0.03f, 0.46f }, { 0.82f, 0.46f }, { 0.92f, 0.34f }, { 1.0f, 0.05f } }, 14);
	b.tint = kGold;
	for (float x : { -1.0f, 1.9f })
		b.turned({ x, 0.0f, 0.0f }, { x + 0.16f, 0.0f, 0.0f }, { { 0.0f, 0.48f }, { 1.0f, 0.48f } }, 14);
	b.tint = kGunmetal;
	fins(b, 0.6f, 1.7f, 0.6f, 1.0f, 0.4f, 0.9f, 4, 45.0f, 0.08f);
	b.on("TEAM", "HOUSECOLOR01|AVWARTHOG_M");
	b.tint = kTeam;
	fins(b, -4.1f, -2.4f, -4.1f, -3.2f, 0.4f, 1.45f, 4, 45.0f, 0.12f);
}
// The GLA's great rocket, as it lies on its launcher: ribbed, nose and fins in the team's colour. Better
// ones have more engines strapped on (more: 1, 2), the best a longer neck. from: where its tail is.
void scud(Builder &b, const char *hull, const char *team, float from, int more)
{
	b.metre = 0.2f;
	const Tint casing = { 0.40f, 0.415f, 0.345f, 0.45f, 0.35f, Sheet, 0.35f, 0.355f, 0.285f, 1.2f, 0.18f }, dark = { 0.24f, 0.245f, 0.18f, 0.5f, 0.2f, Smooth, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f }, sooty = { 0.06f, 0.057f, 0.052f, 0.85f };
	const float r = more ? 2.0f : 1.9f, end = more == 2 ? 41.8f : more ? 36.0f : 34.0f, tip = more == 2 ? 52.2f : 46.0f;
	auto turn = [&](float x0, float x1, const Line &p, int n = 16, bool closed = false) { b.turned({ from + x0, 0.0f, 0.0f }, { from + x1, 0.0f, 0.0f }, p, n, closed); };
	auto round = [&](int n, float first, float d, auto draw) {
		for (int i = 0; i < n; ++i)
		{
			const float a = (first + 360.0f * static_cast<float>(i) / static_cast<float>(n)) * 0.0174533f;
			const V3 out = { 0.0f, std::cos(a), std::sin(a) }, side = cross(kFore, out);
			draw([=](float x, float far, float s) { return V3{ from + x, 0.0f, 0.0f } + out * (d + far) + side * s; });
		}
	};
	b.on("HULL", hull);
	b.tint = casing;
	turn(0.0f, end, { { 0.0f, r * 0.72f }, { 0.01f, r * 0.94f }, { 0.28f, r * 0.94f }, { 0.29f, r }, { 0.64f, r }, { 0.65f, r * 0.95f }, { 1.0f, r * 0.95f } });
	round(6, 30.0f, r, [&](auto at) {
		b.block({ { at(0.8f, -0.3f, -0.16f), at(0.8f, -0.3f, 0.16f), at(0.8f, 0.2f, 0.16f), at(0.8f, 0.2f, -0.16f) }, { at(end - 1.0f, -0.3f, -0.16f), at(end - 1.0f, -0.3f, 0.16f), at(end - 1.0f, 0.14f, 0.16f), at(end - 1.0f, 0.14f, -0.16f) } });
	});
	b.tint = dark;
	turn(end * 0.66f, end * 0.80f, { { 0.0f, r }, { 0.03f, r * 1.05f }, { 0.97f, r * 1.05f }, { 1.0f, r } });
	b.tint = kWhite;
	for (float x : { end * 0.42f, end - 1.0f })
		turn(x, x + 0.7f, { { 0.0f, r }, { 0.1f, r * 1.06f }, { 0.9f, r * 1.06f }, { 1.0f, r } });
	b.tint = sooty;
	turn(-0.05f, 1.2f, { { 0.0f, r * 0.74f }, { 1.0f, r * 0.2f } }, 12, true);
	for (int k = 0; k < more; ++k) // engines round it: at its tail, then behind the nose
		round(4, 45.0f, r + 0.05f, [&](auto at) {
			const float x0 = k ? end - 12.0f : 0.2f, x1 = x0 + 8.0f;
			b.tint = casing;
			b.turned(at(x0, 0.0f, 0.0f), at(x1, 0.0f, 0.0f), { { 0.0f, 0.75f }, { 0.04f, 0.9f }, { 0.72f, 0.9f }, { 1.0f, 0.12f } }, 10);
			b.tint = sooty;
			b.turned(at(x0 - 0.35f, 0.0f, 0.0f), at(x0 + 0.1f, 0.0f, 0.0f), { { 0.0f, 0.62f }, { 1.0f, 0.4f } }, 8);
			b.tint = dark;
			b.turned(at(x0 + 1.6f, 0.0f, 0.0f), at(x0 + 2.1f, 0.0f, 0.0f), { { 0.0f, 0.97f }, { 1.0f, 0.97f } }, 10);
		});
	if (more == 2) // the neck
	{
		b.tint = dark;
		turn(end - 0.2f, end + 1.4f, { { 0.0f, r * 0.95f }, { 0.2f, r * 0.6f }, { 0.8f, r * 0.6f }, { 1.0f, r } });
	}
	b.on("TEAM", team);
	b.tint = kTeam;
	const float cone = more == 2 ? end + 1.3f : end;
	turn(cone, tip, { { 0.0f, r * 0.9f }, { 0.01f, r * 1.04f }, { 0.4f, r * 0.76f }, { 0.8f, r * 0.28f }, { 1.0f, 0.03f } }, 16, true);
	const float tail = more ? 1.35f : 1.6f;
	auto fin = [&](float x, float l) {
		round(4, more ? 0.0f : 45.0f, r * 0.9f, [&](auto at) { b.block({ { at(x, 0.0f, 0.15f), at(x + l, 0.0f, 0.15f), at(x + l * 0.45f, tail, 0.09f), at(x, tail, 0.09f) }, { at(x, 0.0f, -0.15f), at(x + l, 0.0f, -0.15f), at(x + l * 0.45f, tail, -0.09f), at(x, tail, -0.09f) } }); });
	};
	fin(0.0f, 7.4f);
	if (more)
		fin(end - 12.0f, 6.0f);
}
void scudOne(Builder &b) { scud(b, "MISSILE", "HOUSECOLOR02|MISSILE", 0.0f, 0); }
void scudHit(Builder &b) { scud(b, "MISSILE", "HOUSECOLOR02|MISSILE", -19.1f, 0); }
void scudTwo(Builder &b) { scud(b, "WEAPONB01", "HOUSECOLOR03|WEAPONB01", 0.0f, 1); }
void scudThree(Builder &b) { scud(b, "WEAPONC01", "HOUSECOLOR04|WEAPONC01", 0.0f, 2); }
// One of the Scud Storm's nine, as it lies on its ramp there.
void stormRocket(Builder &b)
{
	b.metre = 0.2f;
	const Tint pale = { 0.60f, 0.63f, 0.55f, 0.45f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f }, dark = { 0.33f, 0.34f, 0.21f, 0.5f, 0.0f, Painted, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f };
	auto part = [&](float x0, float x1, const Line &shape, int sides = 14) { b.turned({ x0, 0.0f, 0.0f }, { x1, 0.0f, 0.0f }, shape, sides); };
	b.on("HULL", "WEAPONA01");
	b.tint = kIron;
	part(0.0f, 1.0f, { { 0.0f, 1.35f }, { 0.1f, 1.65f }, { 1.0f, 1.5f } });
	b.tint = kBore;
	part(-0.1f, 0.1f, { { 0.0f, 1.2f }, { 1.0f, 1.2f } });
	b.tint = dark;
	part(0.6f, 8.4f, { { 0.0f, 2.0f }, { 0.03f, 2.3f }, { 0.93f, 2.3f }, { 1.0f, 2.1f } });
	b.tint = pale;
	part(8.3f, 31.4f, { { 0.0f, 2.1f }, { 1.0f, 2.1f } });
	b.tint = kWhite;
	for (float x : { 16.6f, 30.6f })
		part(x, x + 1.1f, { { 0.0f, 2.1f }, { 0.05f, 2.25f }, { 0.95f, 2.25f }, { 1.0f, 2.1f } });
	b.tint = dark;
	part(21.8f, 25.8f, { { 0.0f, 2.1f }, { 0.02f, 2.2f }, { 0.98f, 2.2f }, { 1.0f, 2.1f } });
	b.box(8.4f, 30.4f, -0.4f, 0.4f, 1.9f, 2.45f, 0.1f); // a duct along its back
	b.on("TEAM", "HOUSECOLOR10|WEAPONA01");
	b.tint = kTeam;
	part(31.7f, 38.8f, { { 0.0f, 2.14f }, { 0.3f, 1.78f }, { 0.65f, 1.05f }, { 1.0f, 0.06f } });
	b.box(1.4f, 7.8f, -0.45f, 0.45f, 2.1f, 2.65f, 0.1f);
	for (float s : { -1.0f, 1.0f })
	{
		b.foil({ 8.0f, s * 1.3f, 1.3f }, { 0.2f, s * 1.3f, 1.3f }, { 4.6f, s * 5.1f, 5.4f }, { 0.0f, s * 5.1f, 5.4f }, { 0.0f, -0.70711f * s, 0.70711f }, 0.5f, 0.24f);
		b.foil({ 5.0f, s * 1.3f, -1.3f }, { 0.2f, s * 1.3f, -1.3f }, { 2.8f, s * 2.5f, -2.5f }, { 0.0f, s * 2.5f, -2.5f }, { 0.0f, 0.70711f * s, 0.70711f }, 0.5f, 0.24f);
	}
}
// Small rockets, from tail to tip, fins aslant.
void tube(Builder &b, float x0, float x1, float r, Tint paint)
{
	b.tint = paint;
	b.turned({ x0, 0.0f, 0.0f }, { x1, 0.0f, 0.0f }, { { 0.0f, r * 0.8f }, { 0.03f, r }, { 1.0f, r } }, 14);
	b.tint = kBore;
	b.turned({ x0 - 0.06f, 0.0f, 0.0f }, { x0 + 0.05f, 0.0f, 0.0f }, { { 0.0f, r * 0.62f }, { 1.0f, r * 0.7f } }, 10);
}
void ring(Builder &b, float x, float wide, float r, Tint paint)
{
	b.tint = paint;
	b.turned({ x, 0.0f, 0.0f }, { x + wide, 0.0f, 0.0f }, { { 0.0f, r }, { 1.0f, r } }, 14);
}
void nose(Builder &b, float x0, float x1, float r, Tint paint)
{
	b.tint = paint;
	b.turned({ x0, 0.0f, 0.0f }, { x1, 0.0f, 0.0f }, { { 0.0f, r }, { 0.35f, r * 0.86f }, { 0.75f, r * 0.45f }, { 1.0f, r * 0.05f } }, 14);
}
void scorpionRocket(Builder &b)
{
	b.metre = 0.7f; // (or they would be scuffed all over)
	b.on("HULL", "MISSILE");
	tube(b, -6.4f, 4.4f, 0.75f, kMissileWhite);
	nose(b, 4.4f, 6.2f, 0.75f, { 0.88f, 0.88f, 0.86f, 0.4f, 0.1f, Smooth });
	for (float x : { -3.0f, 0.4f, 4.0f })
		ring(b, x, 0.16f, 0.79f, kGunmetal);
	b.on("TEAM", "HOUSECOLOR02|MISSILE");
	b.tint = kTeam;
	fins(b, -6.6f, -3.2f, -6.8f, -5.2f, 0.65f, 2.0f, 4, 45.0f, 0.16f);
	fins(b, 1.9f, 3.6f, 1.9f, 2.7f, 0.65f, 1.5f, 4, 45.0f, 0.14f);
}
void defenderRocket(Builder &b)
{
	b.metre = 0.7f; // (or they would be scuffed all over)
	b.on("HULL", "MISSILE01");
	tube(b, -1.8f, 2.4f, 0.56f, kMissileWhite);
	nose(b, 2.4f, 3.8f, 0.56f, { 0.88f, 0.88f, 0.86f, 0.4f, 0.1f, Smooth });
	for (float x : { -1.2f, 0.9f, 2.3f })
		ring(b, x, 0.11f, 0.59f, kGunmetal);
	b.on("TEAM", "HOUSECOLOR01|MISSILE01");
	b.tint = kTeam;
	fins(b, -1.4f, 0.8f, -1.6f, -0.5f, 0.45f, 1.25f, 4, 45.0f, 0.12f);
}
void hunterRocket(Builder &b)
{
	b.metre = 0.7f; // (or they would be scuffed all over)
	b.on("HULL", "BOX04");
	tube(b, -1.7f, 4.6f, 0.36f, { 0.16f, 0.17f, 0.16f, 0.45f, 0.3f, Smooth });
	nose(b, 4.6f, 5.5f, 0.36f, kRed);
	ring(b, 3.2f, 0.9f, 0.38f, { 0.12f, 0.25f, 0.42f, 0.5f, 0.0f, Smooth });
	ring(b, -0.6f, 0.12f, 0.39f, kGold);
	b.tint = kGunmetal;
	fins(b, 2.7f, 3.4f, 2.7f, 3.1f, 0.3f, 0.86f, 4, 45.0f, 0.08f);
	fins(b, -1.8f, -0.7f, -2.0f, -1.4f, 0.3f, 1.0f, 4, 45.0f, 0.07f);
}
void stealthRocket(Builder &b)
{
	b.metre = 0.7f; // (or they would be scuffed all over)
	b.on("HULL", "AVRAPTOR_M");
	tube(b, -3.2f, 3.3f, 0.42f, { 0.33f, 0.335f, 0.35f, 0.5f, 0.2f, Smooth });
	ring(b, 2.2f, 0.12f, 0.45f, kGunmetal);
	ring(b, -1.6f, 0.12f, 0.45f, kGunmetal);
	b.tint = { 0.28f, 0.285f, 0.30f, 0.5f, 0.2f, Smooth };
	fins(b, -0.2f, 1.2f, -0.2f, 0.5f, 0.36f, 1.55f, 4, 45.0f, 0.1f);
	fins(b, -3.3f, -2.0f, -3.5f, -2.8f, 0.36f, 1.3f, 4, 45.0f, 0.1f);
	b.on("TEAM", "HOUSECOLOR02|AVRAPTOR_M");
	nose(b, 3.3f, 5.0f, 0.42f, kTeam);
}
void buggyRocket(Builder &b)
{
	b.metre = 0.7f; // (or they would be scuffed all over)
	b.on("HULL", "NVBUGGY_M");
	tube(b, -1.6f, 1.4f, 0.27f, kMissileWhite);
	ring(b, 0.1f, 0.5f, 0.285f, kGunmetal);
	b.tint = { 0.33f, 0.38f, 0.26f, 0.5f, 0.1f, Smooth };
	fins(b, -1.7f, -0.8f, -1.8f, -1.4f, 0.22f, 0.62f, 4, 45.0f, 0.06f);
	b.on("TEAM", "HOUSECOLOR01|NVBUGGY_M");
	nose(b, 1.4f, 2.1f, 0.27f, kTeam);
}
// The great missiles with an atom bomb on them, drawn lying along x.
void atomRocket(Builder &b, bool china)
{
	b.metre = 0.2f;
	const Tint paint = china ? Tint{ 0.27f, 0.36f, 0.16f, 0.45f, 0.05f, Painted } : Tint{ 0.25f, 0.28f, 0.33f, 0.45f, 0.1f, Painted }, black = { 0.13f, 0.14f, 0.12f, 0.5f, 0.1f, Smooth }, tip = { 0.80f, 0.78f, 0.70f, 0.4f, 0.05f, Smooth };
	auto turn = [&](float x0, float x1, const Line &p, bool closed = false) { b.turned({ x0, 0.0f, 0.0f }, { x1, 0.0f, 0.0f }, p, 20, closed); };
	if (!china)
		b.aim({ 0.0f, 0.0f, 0.0f }, 0.0f, 90.0f);
	const V3 ax = b.ax, ay = b.ay, az = b.az;
	b.on("HULL", "ROCKET");
	b.ax = ax; b.ay = ay; b.az = az;
	b.tint = kGunmetal;
	turn(0.0f, 4.2f, { { 0.0f, 2.9f }, { 0.35f, 3.7f }, { 0.4f, 3.95f }, { 1.0f, 3.95f } });
	b.tint = kBore;
	turn(-0.05f, 1.2f, { { 0.0f, 2.6f }, { 1.0f, 1.0f } }, true);
	b.tint = paint;
	turn(4.0f, 34.0f, { { 0.0f, 3.9f }, { 0.02f, 4.15f }, { 0.97f, 4.15f }, { 1.0f, 3.9f } });
	turn(34.0f, 47.0f, { { 0.0f, 3.9f }, { 0.24f, 3.2f }, { 1.0f, 3.0f } });
	b.tint = black;
	for (float x : { 12.6f, 25.4f, 37.0f })
		turn(x, x + 0.5f, { { 0.0f, x > 34.0f ? 3.3f : 4.22f }, { 1.0f, x > 34.0f ? 3.25f : 4.22f } });
	turn(47.0f, 55.6f, { { 0.0f, 3.0f }, { 0.04f, 3.12f }, { 0.96f, 2.95f }, { 1.0f, 2.8f } });
	b.tint = paint; // ribs along the upper stage
	for (int i = 0; i < 8; ++i)
	{
		const float a = 0.7853982f * static_cast<float>(i), c = std::cos(a), s = std::sin(a);
		b.rod({ 47.4f, 3.05f * c, 3.05f * s }, { 55.2f, 2.9f * c, 2.9f * s }, 0.24f, 6);
	}
	b.tint = tip;
	turn(55.6f, 66.5f, { { 0.0f, 2.8f }, { 0.12f, 2.75f }, { 0.13f, 2.6f }, { 0.55f, 1.35f }, { 0.9f, 0.4f }, { 1.0f, 0.06f } }, true);
	b.tint = kRed;
	turn(56.0f, 56.7f, { { 0.0f, 2.86f }, { 1.0f, 2.84f } });
	for (float side : { -1.0f, 1.0f })
	{
		b.tint = china ? kSealRed : kWhite;
		roundStar(b, { 19.0f, 0.0f, 0.0f }, kUp, kLeft * side, 4.42f, china ? 3.6f : 2.9f);
	}
	b.on("TEAM", "HOUSECOLOR05|ROCKET");
	b.ax = ax; b.ay = ay; b.az = az;
	b.tint = kTeam;
	turn(39.0f, 41.0f, { { 0.0f, 3.1f }, { 0.05f, 3.4f }, { 0.95f, 3.35f }, { 1.0f, 3.0f } });
	turn(33.0f, 34.2f, { { 0.0f, 4.2f }, { 1.0f, 4.2f } });
	fins(b, 0.6f, 13.6f, -0.1f, 5.6f, 3.8f, 8.8f, 3, china ? 90.0f : 0.0f, 0.55f);
}
void atomRocketChina(Builder &b) { atomRocket(b, true); }
void atomRocketUSA(Builder &b) { atomRocket(b, false); }
// A gun out of the window of a house that soldiers hold.
void windowGun(Builder &b)
{
	b.metre = 0.2f;
	b.on("GUN");
	b.tint = kGunmetal;
	auto turn = [&](float x0, float x1, const Line &p, int n = 10) { b.turned({ x0, 0.0f, -0.25f }, { x1, 0.0f, -0.25f }, p, n); };
	b.box(-1.0f, 0.9f, -0.42f, 0.42f, -0.72f, 0.2f, 0.08f);
	turn(0.8f, 4.0f, { { 0.0f, 0.42f }, { 1.0f, 0.38f } });
	b.tint = kBore;
	for (float x : { 1.3f, 2.1f, 2.9f })
		turn(x, x + 0.35f, { { 0.0f, 0.43f }, { 1.0f, 0.42f } });
	b.tint = kSteel;
	turn(3.9f, 6.4f, { { 0.0f, 0.22f }, { 1.0f, 0.2f } }, 8);
	b.tint = kGunmetal;
	turn(6.3f, 7.4f, { { 0.0f, 0.24f }, { 0.2f, 0.36f }, { 1.0f, 0.4f } }, 8);
}
// What the crowd throws: a bottle with a burning rag, a stone.
void fireBottle(Builder &b)
{
	b.metre = 0.13f;
	b.on("BOTTLE", "BONE_BOTTLE");
	b.tint = { 0.22f, 0.46f, 0.20f, 0.15f, 0.0f };
	b.turned({ 0.0f, 0.0f, -0.4f }, { 0.0f, 0.0f, 2.1f }, { { 0.0f, 0.42f }, { 0.04f, 0.50f }, { 0.55f, 0.50f }, { 0.75f, 0.20f }, { 1.0f, 0.20f } }, 12);
	b.tint = { 0.70f, 0.66f, 0.56f, 0.9f };
	b.turned({ 0.0f, 0.0f, 2.0f }, { 0.0f, 0.12f, 3.0f }, { { 0.0f, 0.17f }, { 0.5f, 0.28f }, { 1.0f, 0.07f } }, 7);
}
void thrownStone(Builder &b)
{
	b.metre = 0.13f;
	b.on("STONE", "BONE_ROCK");
	b.tint = { 0.56f, 0.51f, 0.43f, 0.95f, 0.0f, Earth, 0.42f, 0.39f, 0.32f, 0.02f };
	b.turned({ -0.6f, 0.0f, -0.1f }, { 0.6f, 0.1f, 0.15f }, { { 0.0f, 0.28f }, { 0.3f, 0.60f }, { 0.7f, 0.54f }, { 1.0f, 0.22f } }, 7);
}
}

const std::vector<Design> &designsWorks()
{
	static const std::vector<Design> s_designs = {
		bright(1.47f, { "ubscudstrm_ac", {}, {}, {}, [](Builder &b) { scaffold(b, s_scudStormFrameGLA); }, false, true, 1024u }),
		bright(1.20f, { "avptboat", {}, {}, {}, torpedoBoat, true, false, 2048u }),
		bright(1.50f, { "avbattledr_a", {}, {}, {}, arcWelder, true, false, 512u }),
		bright(1.73f, { "avbomber_b", {}, {}, {}, anthraxBomb, true, false, 512u }),
		bright(1.79f, { "examine_a", {}, {}, {}, clusterBomb, true, false, 512u }),
		bright(1.69f, { "excarptbmb", {}, {}, {}, carpetBomb, true, false, 512u }),
		bright(1.42f, { "avtankshel", {}, {}, {}, shell, true, false, 512u }),
		bright(0.86f, { "avraptor_m", {}, {}, {}, patriotMissile, true, false, 512u }),
		bright(1.3f, { "avtomahawk_m", {}, {}, {}, tomahawkMissile, true, false, 512u }),
		bright(1.62f, { "avwarthog_m", {}, {}, {}, maverick, true, false, 512u }),
		bright(1.45f, { "uvscudlchr_m", {}, {}, {}, scudOne, true, false, 1024u }),
		bright(1.45f, { "uvscudlchr_dm", {}, {}, {}, scudHit, true, false, 1024u }),
		bright(1.50f, { "uvscudlchr_b", {}, {}, {}, scudTwo, true, false, 1024u }),
		bright(1.50f, { "uvscudlchr_c", {}, {}, {}, scudThree, true, false, 1024u }),
		bright(1.30f, { "ubscudstrm_m", {}, {}, {}, stormRocket, true, false, 1024u }),
		bright(1.15f, { "uvscorpion_m", {}, {}, {}, scorpionRocket, true, false, 512u }),
		bright(1.15f, { "exmssltm", {}, {}, {}, defenderRocket, true, false, 512u }),
		bright(1.15f, { "exstinger01", {}, {}, {}, hunterRocket, true, false, 512u }),
		bright(1.0f, { "avstealth_m", {}, {}, {}, stealthRocket, true, false, 512u }),
		bright(1.0f, { "nvmbuggy_m", {}, {}, {}, buggyRocket, true, false, 512u }),
		bright(1.20f, { "nbnrocket", {}, {}, {}, atomRocketChina, true, false, 1024u }),
		bright(1.30f, { "abnukemissle", {}, {}, {}, atomRocketUSA, true, false, 1024u }),
		bright(1.35f, { "exgunbrrl", {}, {}, {}, windowGun, true, false, 512u }),
		bright(1.0f, { "mob_botl", {}, {}, {}, fireBottle, true, false, 256u }),
		bright(1.0f, { "mob_rock", {}, {}, {}, thrownStone, true, false, 256u }),
		bright(1.65f, { "abarfrccmd_a4", {}, {}, {}, [](Builder &b) { site(b, s_arfrccmdUSA); }, false, true, 2048u }),
		bright(1.74f, { "abbarracks_a4", {}, {}, {}, [](Builder &b) { site(b, s_barracksUSA); }, false, true, 2048u }),
		bright(1.74f, { "abbtcmdhq_a4", {}, {}, {}, [](Builder &b) { site(b, s_btcmdhqUSA); }, false, true, 2048u }),
		bright(1.77f, { "abpatriot_a4", {}, {}, {}, [](Builder &b) { site(b, s_patriotUSA); }, false, true, 2048u }),
		bright(1.69f, { "abpwrplant_a4", {}, {}, {}, [](Builder &b) { site(b, s_pwrplantUSA); }, false, true, 2048u }),
		bright(1.68f, { "absdilink_a4", {}, {}, {}, [](Builder &b) { site(b, s_sdilinkUSA); }, false, true, 2048u }),
		bright(1.68f, { "abstrategy_a4", {}, {}, {}, [](Builder &b) { site(b, s_strategyUSA); }, false, true, 2048u }),
		bright(1.72f, { "absupdrop_a4", {}, {}, {}, [](Builder &b) { site(b, s_supdropUSA); }, false, true, 2048u }),
		bright(1.69f, { "absupplyct_a4", {}, {}, {}, [](Builder &b) { site(b, s_supplyctUSA); }, false, true, 2048u }),
		bright(1.66f, { "abwarfact_a4", {}, {}, {}, [](Builder &b) { site(b, s_warfactUSA); }, false, true, 2048u }),
		bright(1.85f, { "nbairfield_a4", {}, {}, {}, [](Builder &b) { site(b, s_airfieldChina); }, false, true, 2048u }),
		bright(1.87f, { "nbbarracks_a4", {}, {}, {}, [](Builder &b) { site(b, s_barracksChina); }, false, true, 2048u }),
		bright(1.65f, { "nbbunker_a4", {}, {}, {}, [](Builder &b) { site(b, s_bunkerChina); }, false, true, 2048u }),
		bright(1.89f, { "nbconyard_a4", {}, {}, {}, [](Builder &b) { site(b, s_conyardChina); }, false, true, 2048u }),
		bright(1.91f, { "nbgattling_a4", {}, {}, {}, [](Builder &b) { site(b, s_gattlingChina); }, false, true, 2048u }),
		bright(1.91f, { "nbnmissle_a4", {}, {}, {}, [](Builder &b) { site(b, s_nmissleChina); }, false, true, 2048u }),
		bright(1.78f, { "nbpcenter_a4", {}, {}, {}, [](Builder &b) { site(b, s_pcenterChina); }, false, true, 2048u }),
		bright(1.76f, { "nbptower_a4", {}, {}, {}, [](Builder &b) { site(b, s_ptowerChina); }, false, true, 2048u }),
		bright(1.66f, { "nbpwrplant_a4", {}, {}, {}, [](Builder &b) { site(b, s_pwrplantChina); }, false, true, 2048u }),
		bright(1.92f, { "nbsupcent_a4", {}, {}, {}, [](Builder &b) { site(b, s_supcentChina); }, false, true, 2048u }),
		bright(1.89f, { "nbwarfact_a4", {}, {}, {}, [](Builder &b) { site(b, s_warfactChina); }, false, true, 2048u }),
		bright(1.62f, { "ubarmdeal_a4", {}, {}, {}, [](Builder &b) { site(b, s_armdealGLA); }, false, true, 2048u }),
		bright(1.59f, { "ubbarracks_a4", {}, {}, {}, [](Builder &b) { site(b, s_barracksGLA); }, false, true, 2048u }),
		bright(1.70f, { "ubblackmkt_a4", {}, {}, {}, [](Builder &b) { site(b, s_blackmktGLA); }, false, true, 2048u }),
		bright(1.64f, { "ubcmdhq_a4", {}, {}, {}, [](Builder &b) { site(b, s_cmdhqGLA); }, false, true, 2048u }),
		bright(1.65f, { "ubpalace_a4", {}, {}, {}, [](Builder &b) { site(b, s_palaceGLA); }, false, true, 2048u }),
		bright(1.51f, { "ubstingers_a4", {}, {}, {}, [](Builder &b) { site(b, s_stingersGLA); }, false, true, 2048u }),
		bright(1.52f, { "ubsupply_a4", {}, {}, {}, [](Builder &b) { site(b, s_supplyGLA); }, false, true, 2048u }),
		bright(1.49f, { "ubundtunn_a4", {}, {}, {}, [](Builder &b) { site(b, s_undtunnGLA); }, false, true, 2048u }),
		bright(1.22f, { "ubscudstrm_ab", {}, {}, {}, [](Builder &b) { site(b, s_scudstrmGLA); }, false, true, 2048u }),
		bright(1.3f, { "abarfrccmd_a5", {  }, {}, {}, [](Builder &b) { crane(b, s_crane1, true); }, false, true, 1024u }),
		bright(1.3f, { "abarfrccmd_ab", {  }, {}, {}, [](Builder &b) { crane(b, s_crane2, true); }, false, true, 1024u }),
		bright(1.3f, { "abbarracks_a5", { "abbarracks_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane3, true); }, false, true, 1024u }),
		bright(1.3f, { "abbtcmdhq_a3", { "abbtcmdhq_a5", "abbtcmdhq_a5" }, {}, {}, [](Builder &b) { crane(b, s_crane4, true); }, false, true, 1024u }),
		bright(1.3f, { "abpwrplant_a5", { "abpwrplant_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane5, true); }, false, true, 1024u }),
		bright(1.3f, { "absdilink_a5", { "absdilink_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane6, true); }, false, true, 1024u }),
		bright(1.3f, { "abstrategy_a5", { "abstrategy_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane7, true); }, false, true, 1024u }),
		bright(1.3f, { "absupplyct_a5", { "absupplyct_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane8, true); }, false, true, 1024u }),
		bright(1.3f, { "abwarfact_a5", { "abwarfact_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane9, true); }, false, true, 1024u }),
		bright(1.23f, { "nbairfield_a5", { "nbairfield_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane10, false); }, false, true, 1024u }),
		bright(1.3f, { "nbbarracks_a5", { "nbbarracks_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane11, false); }, false, true, 1024u }),
		bright(1.3f, { "nbbunker_a5", { "nbbunker_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane12, false); }, false, true, 1024u }),
		bright(1.3f, { "nbconyard_a5", { "nbconyard_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane13, false); }, false, true, 1024u }),
		bright(1.20f, { "nbnmissle_a5", { "nbnmissle_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane14, false); }, false, true, 1024u }),
		bright(1.3f, { "nbpcenter_a5", {  }, {}, {}, [](Builder &b) { crane(b, s_crane15, false); }, false, true, 1024u }),
		bright(1.21f, { "nbpcenter_ab", {  }, {}, {}, [](Builder &b) { crane(b, s_crane16, false); }, false, true, 1024u }),
		bright(1.3f, { "nbptower_a5", {  }, {}, {}, [](Builder &b) { crane(b, s_crane17, false); }, false, true, 1024u }),
		bright(1.3f, { "nbptower_ab", {  }, {}, {}, [](Builder &b) { crane(b, s_crane18, false); }, false, true, 1024u }),
		bright(1.3f, { "nbpwrplant_a5", { "nbpwrplant_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane19, false); }, false, true, 1024u }),
		bright(1.3f, { "nbsupcent_a5", { "nbsupcent_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane20, false); }, false, true, 1024u }),
		bright(1.3f, { "nbwarfact_a5", { "nbwarfact_ab" }, {}, {}, [](Builder &b) { crane(b, s_crane21, false); }, false, true, 1024u }),
		bright(1.3f, { "abarfrccmd_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_arfrccmdFrameUSA); }, false, true, 1024u }),
		bright(1.69f, { "abbarracks_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_barracksFrameUSA); }, false, true, 1024u }),
		bright(1.98f, { "abbtcmdhq_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_btcmdhqFrameUSA); }, false, true, 1024u }),
		bright(1.82f, { "abpatriot_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_patriotFrameUSA); }, false, true, 1024u }),
		bright(1.92f, { "abpwrplant_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_pwrplantFrameUSA); }, false, true, 1024u }),
		bright(1.48f, { "absdilink_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_sdilinkFrameUSA); }, false, true, 1024u }),
		bright(1.70f, { "abstrategy_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_strategyFrameUSA); }, false, true, 1024u }),
		bright(1.73f, { "absupdrop_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_supdropFrameUSA); }, false, true, 1024u }),
		bright(1.73f, { "absupplyct_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_supplyctFrameUSA); }, false, true, 1024u }),
		bright(1.94f, { "abwarfact_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_warfactFrameUSA); }, false, true, 1024u }),
		bright(1.81f, { "nbairfield_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_airfieldFrameChina); }, false, true, 1024u }),
		bright(1.57f, { "nbbarracks_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_barracksFrameChina); }, false, true, 1024u }),
		bright(1.62f, { "nbbunker_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_bunkerFrameChina); }, false, true, 1024u }),
		bright(1.51f, { "nbconyard_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_conyardFrameChina); }, false, true, 1024u }),
		bright(1.65f, { "nbgattling_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_gattlingFrameChina); }, false, true, 1024u }),
		bright(1.49f, { "nbnmissle_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_nmissleFrameChina); }, false, true, 1024u }),
		bright(1.57f, { "nbpcenter_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_pcenterFrameChina); }, false, true, 1024u }),
		bright(2.02f, { "nbptower_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_ptowerFrameChina); }, false, true, 1024u }),
		bright(1.76f, { "nbpwrplant_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_pwrplantFrameChina); }, false, true, 1024u }),
		bright(1.72f, { "nbsupcent_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_supcentFrameChina); }, false, true, 1024u }),
		bright(1.56f, { "nbwarfact_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_warfactFrameChina); }, false, true, 1024u }),
		bright(1.48f, { "ubarmdeal_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_armdealFrameGLA); }, false, true, 1024u }),
		bright(1.49f, { "ubbarracks_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_barracksFrameGLA); }, false, true, 1024u }),
		bright(1.3f, { "ubblackmkt_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_blackmktFrameGLA); }, false, true, 1024u }),
		bright(1.69f, { "ubcmdhq_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_cmdhqFrameGLA); }, false, true, 1024u }),
		bright(1.47f, { "ubpalace_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_palaceFrameGLA); }, false, true, 1024u }),
		bright(1.74f, { "ubstingers_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_stingersFrameGLA); }, false, true, 1024u }),
		bright(1.3f, { "ubsupply_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_supplyFrameGLA); }, false, true, 1024u }),
		bright(1.69f, { "ubundtunn_a6", {}, {}, {}, [](Builder &b) { scaffold(b, s_undtunnFrameGLA); }, false, true, 1024u }),
	};
	return s_designs;
}

}
}
}
