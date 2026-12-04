#version 330 core

in vec2 uv;

uniform sampler2D image;
uniform float exposure;
uniform float contrast;
uniform float saturation;
uniform float temperature;

out vec4 fragColor;

const float TEMPERATURE_STRENGTH = 0.3;

void main() {
    vec3 color = texture(image, uv).rgb;

    color *= exposure;
    color *= vec3(1.0 + TEMPERATURE_STRENGTH * temperature, 1.0, 1.0 - TEMPERATURE_STRENGTH * temperature);
    color = (color - 0.5) * contrast + 0.5;

    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = mix(vec3(luminance), color, saturation);

    fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
