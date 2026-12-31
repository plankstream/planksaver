// SPDX-FileCopyrightText: 2026 PlankSaver contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// Rows of glowing dots on a sheet that ripples with slow waves crossing each other. The dots are lit
// by the slope of the sheet, like folds of cloth catching light: slopes facing the light glow large
// and warm, the others fade to faint blue specks. The output is premultiplied.
#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;   // seconds
    float aspect; // width / height
    float rows;   // rows of dots from top to bottom
};

// The height of the sheet at a point, about -1 to 1
float wave(vec2 at)
{
    float h = 0.55 * sin(7.0 * at.x - 3.0 * at.y - 0.45 * time);
    h += 0.35 * sin(4.3 * at.x + 5.1 * at.y + 0.33 * time + 2.0);
    h += 0.20 * sin(11.0 * at.x + 0.6 * time + 2.5 * sin(2.2 * at.y - 0.21 * time));
    h += 0.15 * sin(9.0 * length(at - vec2(0.3 * aspect, 0.8)) - 0.5 * time);
    return h / 1.25;
}

// How much light a point catches: the sheet is lit from the upper left, so slopes facing it shine
float light(vec2 at)
{
    const float e = 0.004;
    float dx = (wave(at + vec2(e, 0.0)) - wave(at - vec2(e, 0.0))) / (2.0 * e);
    float dy = (wave(at + vec2(0.0, e)) - wave(at - vec2(0.0, e))) / (2.0 * e);
    vec3 normal = normalize(vec3(-dx * 0.2, -dy * 0.2, 1.0));
    vec3 sun = normalize(vec3(-0.6, -0.5, 0.45));
    // Compared with a flat sheet, so half the field is lit and half in shadow
    return clamp(0.4 + (dot(normal, sun) - sun.z) * 1.9, 0.0, 1.0);
}

void main()
{
    vec2 uv = qt_TexCoord0;
    vec2 p = vec2(uv.x * aspect, uv.y) * rows;
    float pixel = fwidth(p.y);

    vec3 colour = vec3(0.0);
    float alpha = 0.0;

    // A dot can be lifted or lowered by up to two rows, so the rows around this one are looked at too
    float row = floor(p.y);
    for (int i = -3; i <= 3; ++i) {
        float r = row + float(i);
        float shift = mod(r, 2.0) * 0.5;
        float cx = floor(p.x - shift + 0.5) + shift;
        vec2 at = vec2(cx, r) / rows;
        float h = wave(at);
        float lift = light(at);
        vec2 centre = vec2(cx, r - h * 1.4);
        float d = length(p - centre);

        // Larger towards the bottom, as if nearer
        float near = mix(0.75, 1.2, uv.y);
        float radius = mix(0.06, 0.2, lift) * near;
        float disc = 1.0 - smoothstep(radius - pixel, radius + pixel, d);
        float glow = exp(-d * d / (radius * radius * 7.0)) * 0.3 * lift * lift;

        vec3 deep = vec3(0.16, 0.32, 0.78);
        vec3 crest = vec3(1.0, 0.80, 0.52);
        vec3 tint = mix(deep, crest, smoothstep(0.6, 1.0, lift));
        float bright = 0.2 + 0.8 * pow(lift, 1.5);

        float a = max(disc * bright, glow);
        colour = max(colour, tint * a);
        alpha = max(alpha, a);
    }

    // Faded at the top and bottom edges
    float edges = smoothstep(0.0, 0.12, uv.y) * smoothstep(1.0, 0.9, uv.y);
    fragColor = vec4(colour, alpha) * edges * qt_Opacity;
}
