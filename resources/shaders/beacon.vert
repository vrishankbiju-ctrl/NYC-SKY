#version 330 core

layout (location = 0) in vec3 position;
layout (location = 1) in float phase;

out float brightness;

uniform mat4 view_matrix;
uniform mat4 proj_matrix;
uniform float time;
uniform float viewport_height;

const float LIGHT_DIAMETER = 5.0;
// The glow never gets smaller than this share of the screen height, or larger than this many pixels.
const float MIN_SCREEN_SHARE = 0.006;
const float MAX_PIXELS = 96.0;
const float BLINK_PERIOD = 2.4;
const float BRIGHTNESS_WHEN_OFF = 0.1;

void main() {
    vec4 clipPosition = proj_matrix * view_matrix * vec4(position, 1.0);
    gl_Position = clipPosition;

    float pixels = LIGHT_DIAMETER * proj_matrix[1][1] * viewport_height * 0.5 / max(clipPosition.w, 0.001);
    gl_PointSize = clamp(pixels, viewport_height * MIN_SCREEN_SHARE, MAX_PIXELS);

    float cycle = fract(time / BLINK_PERIOD + phase);
    float lit = smoothstep(0.0, 0.1, cycle) * (1.0 - smoothstep(0.4, 0.6, cycle));
    brightness = mix(BRIGHTNESS_WHEN_OFF, 1.0, lit);
}
