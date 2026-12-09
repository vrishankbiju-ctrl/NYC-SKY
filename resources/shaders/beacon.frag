#version 330 core

in float brightness;

out vec4 fragColor;

// Brighter than 1 so the bloom pass gives it a glow.
const vec3 WARNING_RED = vec3(7.0, 0.5, 0.25);

void main() {
    float fromCenter = length(gl_PointCoord - 0.5) * 2.0;
    float falloff = pow(max(1.0 - fromCenter, 0.0), 2.0);
    fragColor = vec4(WARNING_RED * brightness * falloff, 1.0);
}
