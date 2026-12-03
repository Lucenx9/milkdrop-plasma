#version 440
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform Params {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec4 echo;         // inverse zoom, alpha, horizontal sign, vertical sign
    float gamma;
    vec2 halfTexel;
    vec3 topLeft, topRight, bottomLeft, bottomRight;
    vec4 effects;      // brighten, darken, solarize, invert
    vec3 surface;      // width, height and corner radius in pixels. A radius of 0 gives square corners.
};
layout(binding = 1) uniform sampler2D source;

void main() {
    vec2 uv = qt_TexCoord0;
    vec3 rgb = texture(source, uv).rgb;
    if (echo.y > 0.0) {
        vec2 echoUV = 0.5 + (uv - 0.5) * echo.zw * echo.x;
        rgb = mix(rgb, texture(source, clamp(echoUV, halfTexel, 1.0 - halfTexel)).rgb, echo.y);
    }
    vec3 tint = mix(mix(topLeft, topRight, uv.x), mix(bottomLeft, bottomRight, uv.x), uv.y);
    rgb = clamp(rgb * gamma * tint, 0.0, 1.0);
    // The switches have the same value for all pixels. Most frames use none of them.
    if (any(notEqual(effects, vec4(0.0)))) {
        rgb = mix(rgb, sqrt(rgb), effects.x);
        rgb = mix(rgb, rgb * rgb, effects.y);
        rgb = mix(rgb, rgb * (1.0 - rgb) * 4.0, effects.z);
        rgb = mix(rgb, 1.0 - rgb, effects.w);
    }
    float mask = 1.0;
    if (surface.z > 0.0) {
        // A signed distance to the rounded rectangle gives an antialiased edge of one pixel.
        vec2 q = abs(uv - 0.5) * surface.xy - (0.5 * surface.xy - surface.z);
        float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - surface.z;
        mask = clamp(0.5 - d, 0.0, 1.0);
    }
    fragColor = vec4(rgb, 1.0) * (qt_Opacity * mask);
}
