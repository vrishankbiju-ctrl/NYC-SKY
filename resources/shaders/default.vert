#version 330 core

layout (location = 0) in vec3 position;
layout (location = 1) in vec3 normal;

out vec3 world_pos;
out vec3 world_normal;

uniform mat4 model_matrix;
uniform mat3 normal_matrix;
uniform mat4 view_matrix;
uniform mat4 proj_matrix;

void main() {
    world_pos = vec3(model_matrix * vec4(position, 1.0));
    world_normal = normal_matrix * normal;

    gl_Position = proj_matrix * view_matrix * vec4(world_pos, 1.0);
}
