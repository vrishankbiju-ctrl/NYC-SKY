#version 330 core

in vec2 uv;

uniform sampler2D image;
uniform bool horizontal;
uniform float spread;

out vec4 fragColor;

// https://learnopengl.com/Advanced-Lighting/Bloom
const float BLUR_WEIGHTS[5] = float[](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);

void main() {
    vec2 pixelSize = spread / vec2(textureSize(image, 0));
    vec2 tapOffset = horizontal ? vec2(pixelSize.x, 0.0) : vec2(0.0, pixelSize.y);

    vec3 color = texture(image, uv).rgb * BLUR_WEIGHTS[0];
    for (int tap = 1; tap < 5; tap++) {
        color += texture(image, uv + tapOffset * float(tap)).rgb * BLUR_WEIGHTS[tap];
        color += texture(image, uv - tapOffset * float(tap)).rgb * BLUR_WEIGHTS[tap];
    }
    fragColor = vec4(color, 1.0);
}
