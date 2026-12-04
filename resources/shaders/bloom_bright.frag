#version 330 core

in vec2 uv;

uniform sampler2D image;
uniform float threshold;

out vec4 fragColor;

void main() {
    vec3 color = texture(image, uv).rgb;
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    fragColor = vec4(luminance > threshold ? color : vec3(0.0), 1.0);
}
