#pragma once

// Fire & Manoeuvre: AI texture upscaling and material maps, made on each player's own machine.
//
// The network is Real-ESRGAN's compact model (realesr-general-x4v3, BSD-3-Clause, Xintao Wang et al.),
// converted once, offline, to whole numbers (scripts/upscaler): 8-bit weights, 15-bit values
// between layers, exact 32-bit sums per input and exact 64-bit sums across inputs, integer
// rescaling. Whole-number arithmetic gives the same answer on every processor and graphics card,
// so a texture comes out as exactly the same bytes on every Mac and PC: no player sees a
// different picture from another.
//
// The network is a list of layers (NetLayer), run the same way by the processor (here) and by
// the graphics card (a runner the graphics backend registers), which must agree to the byte.

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace GeneralsX::Graphics::FamUpscale
{

// The network is a plain chain of 3x3 convolutions (zeros around the edges), all at the texture's
// own size. For each pixel and output channel:
//   sum   = over the 3x3 taps and the input channels: weight * value     (int32, exact)
//   v     = (bias + sum * mul + 2^(shift-1)) >> shift                    (int64, exact)
//   if v < 0: v = (v * slope + 32768) >> 16                              (the layer's PReLU)
//   out   = v clamped to +-clampMax
struct NetLayer
{
	uint32_t in = 0, out = 0;           // channels
	int32_t clampMax = 16383;
	std::vector<int8_t> weights;        // [ky][kx][in][out]
	std::vector<int16_t> paired;        // the same as the processor's sums take them
	std::vector<int32_t> mul, shift, slope; // [out]
	std::vector<int64_t> bias;          // [out]
};

// The input is RGB, 0..255. The last layer's 48 channels are what to add to the pixel at four
// times the size: [colour][4 rows][4 columns], colour * 255 * 64.
struct Model
{
	std::vector<NetLayer> layers;
	uint64_t id = 0;
	bool loaded = false;
};

// Loads the converted model (FamUpscaler.bin). Safe to call more than once.
bool loadModel(const std::string &path);
bool modelLoaded();
const Model &model();
// Identifies the loaded model and method: part of each cached texture's key.
uint64_t modelId();

// Runs the network over one region: rgb is w x h x 3 (0..255), out48 w x h x 48. gently: the game
// is being played, so take only a small share of the graphics card, in short pieces.
using NetworkRunner = std::function<bool(const Model &, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, bool gently)>;
// The processor's version (the reference).
bool runNetworkCPU(const Model &m, const int16_t *rgb, uint32_t w, uint32_t h, std::vector<int16_t> &out48, unsigned threads);
// The graphics card's version, registered by the backend (used when there is one).
void setGpuRunner(NetworkRunner runner);

// rgba: width * height * 4 bytes (R, G, B, A). out: (2 * width) * (2 * height) * 4 bytes.
// Colour goes through the network (four times the size, then averaged to twice, then corrected so
// it shrinks back to the original: fine grain kept); alpha is interpolated. Large textures go
// through in tiles, overlapping by as far as the network sees, so the result does not depend on
// the tiles. The same input always gives the same bytes.
// useGpu: through the registered graphics-card runner when there is one.
bool upscale2x(const uint8_t *rgba, uint32_t width, uint32_t height, std::vector<uint8_t> &out, unsigned threads, bool useGpu = true,
	uint32_t *gpuTiles = nullptr, uint32_t *cpuTiles = nullptr, const std::function<bool()> &fullSpeed = {});
// fullSpeed (asked before each tile, when given): false = the game is being played, so go gently on
// the graphics card, or use two processor threads at most. The bytes are the same either way.

// Four times the size, for the ground and tree tiles, which the game packs into its own large
// textures as it loads a map: out is (4 * width) x (4 * height) RGBA. wrap: the texture repeats, so
// its opposite edges continue into each other (no seams). useNetwork false, or no model: a smooth
// (Catmull-Rom) enlargement. strength: from that (0) to the network's result (1) and beyond. The
// result shrinks back to the original either way. The same input always gives the same bytes.
// The game stands still meanwhile, so background work makes way; what the network made is kept in the
// cache folder (fromCache: it was there).
bool enlarge4x(const uint8_t *rgba, uint32_t width, uint32_t height, bool wrap, bool useNetwork, float strength,
	std::vector<uint8_t> &out, unsigned threads, bool useGpu = true, bool *fromCache = nullptr);

// Material maps for an upscaled texture (RGBA, w x h): R, G the slope of its relief (128 = flat,
// one step = 1/16 of a brightness level per texel), B roughness (255 = fully rough), A openness
// of broad hollows and rises (192 = like the area around, lower in hollows). Whole numbers.
void makeMaterialMaps(const uint8_t *rgba, uint32_t w, uint32_t h, std::vector<uint8_t> &maps);

// 64-bit FNV-1a, for cache keys.
uint64_t hashBytes(const void *data, size_t size, uint64_t seed = 1469598103934665603ull);

// Background upscaling: one thread reads finished textures from the cache on disk, another makes
// those that are not there and writes them to it, so each texture is only ever made once on a
// machine. Making them takes all of the graphics card only while allowFullSpeed has been called in
// the last second: on a loading screen, or for "Prepare All Textures". Otherwise the game is being
// played, and it takes a small share.
void allowFullSpeed();
// Somebody waits right now, for that or for enlarge4x. Asked by the graphics card's runner between
// its short pieces: work begun gently goes on at full speed from there.
bool inAHurry();
struct Job
{
	std::vector<uint8_t> rgba;     // the texture (width x height RGBA)
	uint32_t width = 0, height = 0;
	uint64_t key = 0;              // the texture's contents and the model
	std::atomic<int> state{ 0 };   // 0 waiting, 1 done (result filled in), 2 failed
	std::atomic<bool> cancelled{ false };
	std::vector<uint8_t> result;   // (2 * width) x (2 * height) RGBA
	std::vector<uint8_t> maps;     // (2 * width) x (2 * height) material maps
	// What the game's thread gets: result blended by strength, and maps, with all their smaller
	// levels (result and maps themselves are emptied into them).
	float strength = 1.0f;
	std::vector<std::vector<uint8_t>> resultMips, mapsMips;
	bool blocks = false;           // those are BC7 blocks (else RGBA)
	bool cacheOnly = false;        // preparing the cache ahead of use: nothing kept once written
	// Diagnostics, filled in by the worker: read from the cache, or made (and how).
	bool fromCache = false;
	float seconds = 0.0f;          // making it (the network and the material maps)
	uint32_t gpuTiles = 0, cpuTiles = 0;
};

void setCacheDirectory(const std::string &directory);
// Diagnostics: ~/Library/Logs/FireAndManoeuvre/texture-upscale.log (a line each, capped).
void log(const char *format, ...);
std::shared_ptr<Job> requestUpscale(std::vector<uint8_t> &&rgba, uint32_t width, uint32_t height, float strength);
// Textures waiting or being upscaled.
uint32_t pendingCount();

// Preparing ahead (a match's loading screen, "Prepare All Textures"): upscales the texture
// into the cache unless it is there already (or already queued), keeping nothing in memory.
// Waits behind textures already on screen. Returns true if it was queued.
bool prepareInCache(std::vector<uint8_t> &&rgba, uint32_t width, uint32_t height);
// Of the textures queued by prepareInCache since resetPrepareProgress: how many, how many done.
void prepareProgress(uint32_t &done, uint32_t &queued);
void resetPrepareProgress();

} // namespace GeneralsX::Graphics::FamUpscale
