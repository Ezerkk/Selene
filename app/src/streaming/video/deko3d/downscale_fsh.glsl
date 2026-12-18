#version 460

// Selene: one axis of the Smooth / Sharp downscaling (run once horizontally,
// once vertically). The CPU works out the reads and weights once
// (downscaleFetches in app/src/streaming/video/DownscaleFilter.cpp, tested in
// tests/downscale_filter_test.cpp) and this shader only applies them: working
// the weights out here took over 16 ms per frame at the handheld GPU clock.

layout (location = 0) in vec2 vTextureCoord;
layout (location = 0) out vec4 outColor;

// Linear, clamp-to-edge: one read blends two neighbouring texels.
layout (binding = 0) uniform sampler2D inputTexture;

layout (std140, binding = 0) uniform DownscaleSettings
{
    vec4 scale;         // xy: 1 / output size, zw: one source texel along the axis (uv)
    vec4 axis;          // xy: (1, 0) or (0, 1), z: phases, w: 1 / phases
    vec4 count;         // x: reads per pixel
    vec4 fetches[192];  // kMaxDownscalePhases * 3, two (offset, weight) reads each
} u;

vec3 read(vec2 uv, vec2 fetch)
{
    return textureLod(inputTexture, uv + u.scale.zw * fetch.x, 0.0).rgb * fetch.y;
}

void main()
{
    vec2 uv = gl_FragCoord.xy * u.scale.xy;
    float pixel = dot(gl_FragCoord.xy, u.axis.xy);
    int slot = int(pixel - u.axis.z * floor(pixel * u.axis.w)) * 3;

    vec4 pair = u.fetches[slot];
    vec3 sum = read(uv, pair.xy);
    if (u.count.x > 1.5) {
        sum += read(uv, pair.zw);
        if (u.count.x > 2.5) {
            pair = u.fetches[slot + 1];
            sum += read(uv, pair.xy) + read(uv, pair.zw);
            if (u.count.x > 4.5) {
                pair = u.fetches[slot + 2];
                sum += read(uv, pair.xy) + read(uv, pair.zw);
            }
        }
    }

    outColor = vec4(clamp(sum, 0.0, 1.0), 1.0);
}
