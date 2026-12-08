#version 330 core
layout (location = 0) in vec3 position;
layout (location = 1) in vec2 across_along;
layout (location = 2) in vec4 road_shape;
layout (location = 3) in vec3 road_lanes;

out vec3 world_pos;
out vec2 road_uv;
flat out vec4 shape;
flat out vec3 lanes;

uniform mat4 view_matrix;
uniform mat4 proj_matrix;
uniform vec3 camera_pos;

// Far terrain is drawn with fewer triangles and no longer matches the road exactly,
// so distant roads are raised a little to stay on top of it.
const float LIFT_START_DISTANCE = 1500.0;
const float LIFT_PER_METER = 0.002;

void main() {
    world_pos = position;
    road_uv = across_along;
    shape = road_shape;
    lanes = road_lanes;

    float distance_to_camera = distance(position, camera_pos);
    vec3 lifted = position;
    lifted.y += max(distance_to_camera - LIFT_START_DISTANCE, 0.0) * LIFT_PER_METER;
    gl_Position = proj_matrix * view_matrix * vec4(lifted, 1.0);
}
