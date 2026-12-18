#include "DownscaleFilter.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace selene::video {

DownscaleFilter downscaleFilterFromInt(int value) {
    switch (value) {
    case 1:
        return DownscaleFilter::Smooth;
    case 2:
        return DownscaleFilter::Sharp;
    default:
        return DownscaleFilter::Bilinear;
    }
}

const char* downscaleFilterName(DownscaleFilter filter) {
    switch (filter) {
    case DownscaleFilter::Smooth:
        return "smooth";
    case DownscaleFilter::Sharp:
        return "sharp";
    default:
        return "bilinear";
    }
}

namespace {
float catmullRom(float x) {
    x = std::fabs(x);
    if (x < 1.0f)
        return 1.5f * x * x * x - 2.5f * x * x + 1.0f;
    if (x < 2.0f)
        return -0.5f * x * x * x + 2.5f * x * x - 4.0f * x + 2.0f;
    return 0.0f;
}

// Share of the output pixel footprint [-ratio/2, ratio/2] covered by the
// source texel [d - 0.5, d + 0.5].
float areaWeight(float d, float ratio) {
    const float half = 0.5f * ratio;
    return std::max(0.0f, std::min(d + 0.5f, half) - std::max(d - 0.5f, -half)) / ratio;
}

// Normalized weights before any clamping to the image edges.
std::vector<DownscaleTap> unclampedTaps(DownscaleFilter filter, int outIndex, float ratio) {
    std::vector<DownscaleTap> taps;
    if (filter == DownscaleFilter::Bilinear || ratio <= 0.0f)
        return taps;

    const float centre = (static_cast<float>(outIndex) + 0.5f) * ratio;
    const float support = filter == DownscaleFilter::Smooth ? 0.5f * ratio + 0.5f : 2.0f * ratio;
    const int first = static_cast<int>(std::floor(centre - support));
    const int last = static_cast<int>(std::ceil(centre + support));

    float sum = 0.0f;
    for (int j = first; j <= last; j++) {
        const float d = (static_cast<float>(j) + 0.5f) - centre;
        const float weight = filter == DownscaleFilter::Smooth ? areaWeight(d, ratio) : catmullRom(d / ratio);
        // Rounding leaves specks such as 1e-8 where the curve crosses zero.
        if (std::fabs(weight) < 1e-5f)
            continue;
        taps.push_back({j, weight});
        sum += weight;
    }
    for (auto& tap : taps)
        tap.weight /= sum;
    return taps;
}
} // namespace

std::vector<DownscaleTap> downscaleTaps(DownscaleFilter filter, int outIndex, float ratio, int srcSize) {
    std::vector<DownscaleTap> taps;
    if (srcSize <= 0)
        return taps;
    for (const auto& tap : unclampedTaps(filter, outIndex, ratio)) {
        const int texel = std::clamp(tap.texel, 0, srcSize - 1);
        if (!taps.empty() && taps.back().texel == texel)
            taps.back().weight += tap.weight;
        else
            taps.push_back({texel, tap.weight});
    }
    return taps;
}

int downscalePhases(int srcSize, int outSize) {
    if (srcSize <= 0 || outSize <= 0)
        return 0;
    const int phases = outSize / std::gcd(srcSize, outSize);
    return phases <= kMaxDownscalePhases ? phases : 0;
}

std::vector<DownscaleFetch> downscaleFetches(DownscaleFilter filter, int phase, float ratio) {
    const auto taps = unclampedTaps(filter, phase, ratio);
    const float centre = (static_cast<float>(phase) + 0.5f) * ratio;

    std::vector<DownscaleFetch> fetches;
    for (size_t i = 0; i < taps.size(); i++) {
        float weight = taps[i].weight;
        float position = static_cast<float>(taps[i].texel) + 0.5f;
        if (i + 1 < taps.size() && taps[i + 1].texel == taps[i].texel + 1 && (taps[i + 1].weight > 0.0f) == (weight > 0.0f)) {
            weight += taps[i + 1].weight;
            position += taps[i + 1].weight / weight;
            i++;
        }
        fetches.push_back({position - centre, weight});
    }
    return fetches;
}

bool shouldDownscale(DownscaleFilter filter, int frameW, int frameH, int screenW, int screenH) {
    if (filter == DownscaleFilter::Bilinear || frameW <= 0 || frameH <= 0 || screenW <= 0 || screenH <= 0)
        return false;
    if (frameW <= screenW || frameH <= screenH)
        return false;

    const float ratioX = static_cast<float>(frameW) / static_cast<float>(screenW);
    const float ratioY = static_cast<float>(frameH) / static_cast<float>(screenH);
    if (ratioX > kMaxDownscaleRatio || ratioY > kMaxDownscaleRatio)
        return false;
    if (downscalePhases(frameW, screenW) == 0 || downscalePhases(frameH, screenH) == 0)
        return false;
    return std::fabs(ratioX - ratioY) <= 0.01f * ratioY;
}

} // namespace selene::video
