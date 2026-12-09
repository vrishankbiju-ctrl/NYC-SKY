#version 330 core

in vec2 uv;

uniform sampler2D image;
uniform float exposure;
uniform float contrast;
uniform float saturation;
uniform float temperature;
uniform float splitTone;
uniform float vignette;

out vec4 fragColor;

const float TEMPERATURE_STRENGTH = 0.3;
const vec3 LUMINANCE_WEIGHTS = vec3(0.2126, 0.7152, 0.0722);
const vec3 SHADOW_TINT = vec3(0.78, 0.93, 1.22);
const vec3 HIGHLIGHT_TINT = vec3(1.10, 1.00, 0.84);
// Brightness where the tint has fully changed from shadow to highlight.
const float HIGHLIGHT_START = 0.45;
const float VIGNETTE_INNER_RADIUS = 0.35;
const float VIGNETTE_OUTER_RADIUS = 0.95;

void main() {
    vec3 color = texture(image, uv).rgb;

    color *= exposure;
    color *= vec3(1.0 + TEMPERATURE_STRENGTH * temperature, 1.0, 1.0 - TEMPERATURE_STRENGTH * temperature);

    float brightness = dot(color, LUMINANCE_WEIGHTS);
    vec3 tint = mix(SHADOW_TINT, HIGHLIGHT_TINT, smoothstep(0.0, HIGHLIGHT_START, brightness));
    color *= mix(vec3(1.0), tint, splitTone);

    color = (color - 0.5) * contrast + 0.5;

    float luminance = dot(color, LUMINANCE_WEIGHTS);
    color = mix(vec3(luminance), color, saturation);

    float edge = smoothstep(VIGNETTE_INNER_RADIUS, VIGNETTE_OUTER_RADIUS, length(uv - 0.5) * 1.414);
    color *= 1.0 - vignette * edge;

    fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
