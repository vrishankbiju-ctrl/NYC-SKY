#version 330 core

layout (location = 0) in vec3 position;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 facade_uv;
layout (location = 3) in vec2 building_look;

out vec3 world_pos;
out vec3 world_normal;
out vec2 uv;
flat out float seed;
flat out float floor_count;

uniform mat4 view_matrix;
uniform mat4 proj_matrix;

void main() {
    world_pos = position;
    world_normal = normal;
    uv = facade_uv;
    seed = building_look.x;
    floor_count = building_look.y;
    gl_Position = proj_matrix * view_matrix * vec4(position, 1.0);
}
