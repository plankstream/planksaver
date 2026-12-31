// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// Flames: noise rising through a row of tongues of fire, coloured from deep red through orange to a
// pale yellow core. The output is premultiplied, so it lights up what's behind it.
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;     // seconds
    float aspect;   // width / height
    float seed;     // keeps two fires apart
    float reach;    // how tall the flames reach, 0 to 1
    float strength; // how bright, about 1
};

float hash(vec2 p)
{
    return fract(sin(dot(p, vec2(127.1, 311.7)) + seed * 17.0) * 43758.5453);
}

float noise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), u.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), u.x), u.y);
}

float fbm(vec2 p)
{
    float value = 0.0;
    float amplitude = 0.5;
    for (int i = 0; i < 5; ++i) {
        value += amplitude * noise(p);
        p = p * 2.02 + vec2(1.7, 9.2);
        amplitude *= 0.5;
    }
    return value;
}

void main()
{
    vec2 uv = qt_TexCoord0;
    float y = 1.0 - uv.y;               // 0 at the bottom
    float x = uv.x * aspect;

    // Turbulence rising, stretched upwards, and bent by a slower noise so it curls
    float warp = fbm(vec2(x * 3.0, y * 1.3 - time * 0.9));
    float n1 = fbm(vec2(x * 3.6 + warp * 0.9, y * 1.7 - time * 1.5));
    float n2 = fbm(vec2(x * 7.5 - warp * 0.7, y * 3.4 - time * 2.6) + 7.0);

    // Tongues of fire along the width, each rising and falling on its own
    float tongue = fbm(vec2(x * 2.4 + seed * 5.0, time * 0.4));
    float sides = smoothstep(0.0, 0.2, uv.x) * smoothstep(0.0, 0.2, 1.0 - uv.x);
    float top = reach * (0.4 + 0.7 * smoothstep(0.3, 0.7, tongue)) * sides;

    // How far into the flame this point is: 1 deep inside, 0 past its edge
    float flame = 1.0 - y / max(top, 0.04);
    flame += (n1 - 0.5) * 1.0 + (n2 - 0.5) * 0.5;
    flame = smoothstep(0.05, 0.85, flame);
    // Nothing at the far ends, so the fire has no hard edge where the logs stop
    flame *= sides;

    float heat = flame * strength * (0.7 + 0.4 * n1);
    vec3 color = vec3(min(1.0, heat * 1.6), pow(heat, 2.1) * 1.1, pow(heat, 6.0) * 0.8);
    float alpha = clamp(heat * 1.7, 0.0, 1.0);
    fragColor = vec4(color * alpha, alpha) * qt_Opacity;
}
