#version 330 core

in vec2 uv;

uniform sampler2D image;

out vec4 fragColor;

void main() {
    vec3 color = texture(image, uv).rgb;
    fragColor = vec4(1.0 - exp(-color), 1.0);
}
