#version 330 core

in vec3 world_pos;
in vec3 world_normal;

out vec4 fragColor;

const vec3 TO_LIGHT = normalize(vec3(-0.35, 0.8, 0.5));
const vec3 BASE_COLOR = vec3(0.55, 0.58, 0.65);

void main() {
    vec3 N = normalize(world_normal);
    float diffuse = max(dot(N, TO_LIGHT), 0.0);

    float heightShade = mix(0.55, 1.0, clamp(world_pos.y / 250.0, 0.0, 1.0));

    fragColor = vec4(BASE_COLOR * (0.25 + 0.75 * diffuse) * heightShade, 1.0);
}
