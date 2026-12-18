#pragma once

// Selene: filters that shrink a stream larger than the screen (1080p on the
// 720p handheld screen). Plain C++ so the host tests check the exact weights;
// deko3d/downscale_fsh.glsl only applies the table built by downscaleFetches.

#include <vector>

namespace selene::video {

enum class DownscaleFilter : int { Bilinear = 0, Smooth = 1, Sharp = 2 };

// Until the user picks one: no shimmer, little blur, 6 ms of GPU in handheld.
constexpr DownscaleFilter kDefaultDownscaleFilter = DownscaleFilter::Sharp;

// Saved value -> filter; anything unknown falls back to the plain bilinear path.
DownscaleFilter downscaleFilterFromInt(int value);
// "bilinear", "smooth" or "sharp" (benchmark files).
const char* downscaleFilterName(DownscaleFilter filter);

struct DownscaleTap {
    int texel;
    float weight;
};

// Most source texels one output pixel uses on one axis.
constexpr int kMaxDownscaleTaps = 10;
// Above this ratio the filters would need more taps: keep the bilinear path.
constexpr float kMaxDownscaleRatio = 2.0f;

// Taps on one axis for output pixel outIndex, where ratio = source size /
// output size. Weights are normalized (sum 1), zero weights are dropped and
// texels are clamped to [0, srcSize - 1] (taps landing on the same clamped
// texel are merged).
//   Smooth: exact area average of the source texels the output pixel covers.
//   Sharp: Catmull-Rom stretched by the ratio, so it also filters aliasing.
std::vector<DownscaleTap> downscaleTaps(DownscaleFilter filter, int outIndex, float ratio, int srcSize);

// One linear texture read: where, in source texels from the output pixel centre,
// and how much it counts. A read between two texels blends both, so two
// neighbouring taps of the same sign cost a single read.
struct DownscaleFetch {
    float offset;
    float weight;
};

// Size of the shader table (fetches[] in downscale_fsh.glsl).
constexpr int kMaxDownscaleFetches = 6;
constexpr int kMaxDownscalePhases = 64;

// The weights repeat every N output pixels (2 for 1080p on 720p). Returns N, or
// 0 when the sizes are unknown or N does not fit the shader table.
int downscalePhases(int srcSize, int outSize);

// The reads for every output pixel with outIndex % phases == phase; the same
// weights as downscaleTaps, with the edges left to the clamp-to-edge sampler.
std::vector<DownscaleFetch> downscaleFetches(DownscaleFilter filter, int phase, float ratio);

// True when the downscaling passes should run: a filter other than Bilinear,
// a frame larger than the screen on both axes, the same aspect (1% slack), a
// ratio up to kMaxDownscaleRatio and weights that fit the table on both axes.
bool shouldDownscale(DownscaleFilter filter, int frameW, int frameH, int screenW, int screenH);

} // namespace selene::video
