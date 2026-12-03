#version 440
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform Params {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 viewport;  // aspectX/Y, half a texel in UV units
    vec4 transition; // pattern (-1 when there is no blend), band width, direction vector
    float progress;
    float additive;
    float wrapMode;
    float step30;
    vec4 motion, stretch, drift, frequency, outerColor, innerColor;
    vec4 oldMotion, oldStretch, oldDrift, oldFrequency, oldOuterColor, oldInnerColor;
    vec4 radialMotion, oldRadialMotion; // swirl, relative ripple amplitude, frequency, phase
    vec3 paint;
    float foldSector;
    vec3 oldPaint;
    float oldFoldSector;
};
layout(binding = 1) uniform sampler2D history;
layout(binding = 2) uniform sampler2D waveImage;
layout(binding = 3) uniform sampler2D noiseMap;

vec2 warpUV(vec2 xy, float rad, vec4 m, vec4 stretchAt, vec4 warp, vec4 f, vec4 radial, float sector) {
    // The feature switches have the same value for all pixels.
    float logZoom = m.x;
    if (radial.y != 0.0)
        logZoom += step30 * log2(1.0 + radial.y * sin(rad * radial.z - radial.w));
    float invZoom = m.y != 0.0 ? exp2(-logZoom * exp2(m.y * (rad * 2.0 - 1.0))) : exp2(-logZoom);
    vec2 p = xy * viewport.xy;
    if (sector > 0.0) {
        // atan needs an x that is not zero on the vertical axis.
        float ang = atan(p.y, mix(1.0e-7, p.x, sign(abs(p.x))));
        ang = abs(mod(ang + sector * 0.5, sector) - sector * 0.5);
        p = rad * vec2(cos(ang), sin(ang));
    }
    p = vec2(p.x, -p.y) * (0.5 * invZoom) + 0.5;
    p = (p - stretchAt.xy) * stretchAt.zw + stretchAt.xy;
    if (warp.z != 0.0) {
        float t = warp.w;
        vec2 ripple = vec2(sin(t * 0.333 + xy.x * f.x - xy.y * f.w),
                           cos(t * 0.375 - xy.x * f.z - xy.y * f.y))
                    + vec2(cos(t * 0.753 - xy.x * f.y + xy.y * f.z),
                           sin(t * 0.825 + xy.x * f.x + xy.y * f.w));
        p += ripple * warp.z;
    }
    vec2 rot = m.zw;
    if (radial.x != 0.0) {
        float angle = radial.x * (1.0 - rad);
        rot = mat2(rot.x, rot.y, -rot.y, rot.x) * vec2(cos(angle), sin(angle));
    }
    p = mat2(rot.x, rot.y, -rot.y, rot.x) * (p - stretchAt.xy) + stretchAt.xy - warp.xy;
    return (p - 0.5) / viewport.xy + 0.5;
}

float wipe(vec2 uv) {
    float value;
    if (transition.x < 0.5) {
        vec2 axis = transition.zw * viewport.xy;
        value = 0.5 + dot(uv - 0.5, axis) / (abs(axis.x) + abs(axis.y));
    } else if (transition.x < 1.5) {
        value = texture(noiseMap, uv).r;
    } else {
        value = length((uv * 2.0 - 1.0) * viewport.xy) / length(viewport.xy);
        if (transition.z > 0.0) value = 1.0 - value;
    }
    return clamp(((1.0 + transition.y) * progress + value - 1.0) / transition.y, 0.0, 1.0);
}

vec3 historyAt(vec2 uv) {
    vec2 clamped = clamp(uv, viewport.zw, 1.0 - viewport.zw);
    return texture(history, mix(clamped, uv, wrapMode)).rgb;
}

vec3 bordered(vec3 rgb, float edge, vec3 style, vec4 outer, vec4 inner) {
    float insideOuter = step(style.y, edge);
    float innerMask = insideOuter - step(style.y + style.z, edge);
    rgb = mix(rgb * style.x, outer.rgb, outer.a * (1.0 - insideOuter));
    return mix(rgb, inner.rgb, inner.a * innerMask);
}

void main() {
    vec2 uv = qt_TexCoord0;
    vec2 xy = vec2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    float rad = length(xy * viewport.xy);
    vec2 tap = warpUV(xy, rad, motion, stretch, drift, frequency, radialMotion, foldSector);
    vec2 toEdge = min(uv, 1.0 - uv);
    float edge = min(toEdge.x, toEdge.y);
    vec3 rgb;
    // The branch is the same for all pixels in a draw. Only a blend calculates a second warp.
    if (transition.x >= 0.0) {
        float w = wipe(uv);
        vec2 oldTap = warpUV(xy, rad, oldMotion, oldStretch, oldDrift, oldFrequency, oldRadialMotion, oldFoldSector);
        tap = mix(oldTap, tap, w);
        vec3 sharedRGB = historyAt(tap);
        rgb = mix(bordered(sharedRGB, edge, oldPaint, oldOuterColor, oldInnerColor),
                  bordered(sharedRGB, edge, paint, outerColor, innerColor), w);
    } else {
        rgb = bordered(historyAt(tap), edge, paint, outerColor, innerColor);
    }
    // Qt draws the Shape into a premultiplied texture. Source-over and additive
    // blends are different only in how much of the feedback below stays.
    if (additive > 0.0) {
        vec4 ink = texture(waveImage, uv);
        rgb = min(vec3(1.0), rgb * (1.0 - ink.a * (1.0 - additive)) + ink.rgb);
    }
    fragColor = vec4(rgb, 1.0) * qt_Opacity;
}
