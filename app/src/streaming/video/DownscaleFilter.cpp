#include "streaming/video/DownscaleFilter.hpp"

#include <algorithm>
#include <cmath>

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
} // namespace

std::vector<DownscaleTap> downscaleTaps(DownscaleFilter filter, int outIndex, float ratio, int srcSize) {
    std::vector<DownscaleTap> taps;
    if (filter == DownscaleFilter::Bilinear || ratio <= 0.0f || srcSize <= 0)
        return taps;

    const float centre = (static_cast<float>(outIndex) + 0.5f) * ratio;
    const float support = filter == DownscaleFilter::Smooth ? 0.5f * ratio + 0.5f : 2.0f * ratio;
    const int first = static_cast<int>(std::floor(centre - support));
    const int last = static_cast<int>(std::ceil(centre + support));

    float sum = 0.0f;
    for (int j = first; j <= last; j++) {
        const float d = (static_cast<float>(j) + 0.5f) - centre;
        const float weight = filter == DownscaleFilter::Smooth ? areaWeight(d, ratio) : catmullRom(d / ratio);
        if (weight == 0.0f)
            continue;
        const int texel = std::clamp(j, 0, srcSize - 1);
        if (!taps.empty() && taps.back().texel == texel)
            taps.back().weight += weight;
        else
            taps.push_back({texel, weight});
        sum += weight;
    }

    if (sum != 0.0f)
        for (auto& tap : taps)
            tap.weight /= sum;
    return taps;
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
    return std::fabs(ratioX - ratioY) <= 0.01f * ratioY;
}

} // namespace selene::video
