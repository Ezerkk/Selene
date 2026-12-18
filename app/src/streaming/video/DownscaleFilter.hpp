#pragma once

// Selene: filters that shrink a stream larger than the screen (1080p on the
// 720p handheld screen). Plain C++ so the host tests check the exact weights;
// deko3d/downscale_fsh.glsl repeats this math on the GPU.

#include <vector>

namespace selene::video {

enum class DownscaleFilter : int { Bilinear = 0, Smooth = 1, Sharp = 2 };

// Saved value -> filter; anything unknown keeps today's bilinear path.
DownscaleFilter downscaleFilterFromInt(int value);
// "bilinear", "smooth" or "sharp" (benchmark files).
const char* downscaleFilterName(DownscaleFilter filter);

struct DownscaleTap {
    int texel;
    float weight;
};

// Most source texels the shader loop visits on one axis (Sharp at 2x needs 10).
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

// True when the downscaling passes should run: a filter other than Bilinear,
// a frame larger than the screen on both axes, the same aspect (1% slack) and
// a ratio up to kMaxDownscaleRatio on both axes.
bool shouldDownscale(DownscaleFilter filter, int frameW, int frameH, int screenW, int screenH);

} // namespace selene::video
