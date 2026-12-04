#version 330 core

in vec2 uv;

uniform sampler2D image;
uniform bool horizontal;

out vec4 fragColor;

// https://learnopengl.com/Advanced-Lighting/Bloom
const float weights[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main() {
    vec2 texel = 1.0 / vec2(textureSize(image, 0));
    vec2 step = horizontal ? vec2(texel.x, 0.0) : vec2(0.0, texel.y);

    vec3 color = texture(image, uv).rgb * weights[0];
    for (int i = 1; i < 5; i++) {
        color += texture(image, uv + step * float(i)).rgb * weights[i];
        color += texture(image, uv - step * float(i)).rgb * weights[i];
    }
    fragColor = vec4(color, 1.0);
}
