#version 330 core

in vec2 uv;

uniform sampler2D image;
uniform sampler2D held;
uniform float intensity;

out vec4 fragColor;

void main() {
    vec3 glow = texture(image, uv).rgb;
    fragColor = vec4(texture(held, uv).rgb + glow * intensity, 1.0);
}
