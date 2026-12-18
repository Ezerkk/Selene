#version 460

// Selene: one axis of the Smooth / Sharp downscaling (run once horizontally,
// once vertically). The weights repeat app/src/streaming/video/DownscaleFilter.cpp
// exactly; that file is the tested reference (tests/downscale_filter_test.cpp).
//   params.x: source texels per output pixel on this axis (ratio)
//   params.y: filter, 1 = Smooth (area average), 2 = Sharp (stretched Catmull-Rom)
//   params.z: axis, 0 = horizontal, 1 = vertical

layout (location = 0) in vec2 vTextureCoord;
layout (location = 0) out vec4 outColor;

layout (binding = 0) uniform sampler2D inputTexture;

layout (std140, binding = 0) uniform DownscaleSettings
{
    vec4 params;
} u;

const int MaxTaps = 10; // kMaxDownscaleTaps

float catmullRom(float x)
{
    x = abs(x);
    if (x < 1.0)
        return 1.5 * x * x * x - 2.5 * x * x + 1.0;
    if (x < 2.0)
        return -0.5 * x * x * x + 2.5 * x * x - 4.0 * x + 2.0;
    return 0.0;
}

float areaWeight(float d, float ratio)
{
    float halfFootprint = 0.5 * ratio;
    return max(0.0, min(d + 0.5, halfFootprint) - max(d - 0.5, -halfFootprint)) / ratio;
}

void main()
{
    float ratio = u.params.x;
    bool smoothFilter = u.params.y < 1.5;
    bool vertical = u.params.z > 0.5;

    ivec2 size = textureSize(inputTexture, 0);
    ivec2 outPixel = ivec2(gl_FragCoord.xy);
    int outIndex = vertical ? outPixel.y : outPixel.x;
    int srcSize = vertical ? size.y : size.x;

    float centre = (float(outIndex) + 0.5) * ratio;
    float support = smoothFilter ? 0.5 * ratio + 0.5 : 2.0 * ratio;
    int first = int(floor(centre - support));
    int last = int(ceil(centre + support));

    vec3 sum = vec3(0.0);
    float weightSum = 0.0;
    for (int i = 0; i < MaxTaps; i++) {
        int j = first + i;
        if (j > last)
            break;
        float d = (float(j) + 0.5) - centre;
        float weight = smoothFilter ? areaWeight(d, ratio) : catmullRom(d / ratio);
        if (weight == 0.0)
            continue;
        int texel = clamp(j, 0, srcSize - 1);
        ivec2 coord = vertical ? ivec2(outPixel.x, texel) : ivec2(texel, outPixel.y);
        sum += weight * texelFetch(inputTexture, coord, 0).rgb;
        weightSum += weight;
    }

    outColor = vec4(clamp(sum / weightSum, 0.0, 1.0), 1.0);
}
