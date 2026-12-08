#version 330 core
layout(location=0) in vec2 corner;
layout(location=1) in vec3 center;
layout(location=2) in vec4 color;
layout(location=3) in float size;
layout(location=4) in vec3 velocityAndLength;
uniform mat4 view, projection;
out vec2 uv;
out vec4 tint;
flat out int isRain;
void main() {
    vec4 eye = view * vec4(center,1.0);
    isRain = velocityAndLength.z > 0.0 ? 1 : 0;
    if (isRain == 1) {
        vec2 velocity = velocityAndLength.xy;
        vec2 along = length(velocity) > 1e-6 ? normalize(velocity) : vec2(0.0,-1.0);
        vec2 across = vec2(-along.y,along.x);
        eye.xy += across * corner.x * size + along * (corner.y - 0.5) * velocityAndLength.z;
    } else {
        eye.xy += corner * size;
    }
    gl_Position = projection * eye;
    uv = corner * 2.0;
    tint = color;
}
