#version 330 core

// Vertex layout from the Lab 8 meshes: xyz position, xyz normal.
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;

layout(location = 2) in mat4 instanceModel;
layout(location = 6) in mat3 instanceNormal;
layout(location = 9) in vec3 instanceAmbient;
layout(location = 10) in vec3 instanceDiffuse;
layout(location = 11) in vec3 instanceSpecular;
layout(location = 12) in float instanceShininess;

uniform bool useInstancing;
uniform vec3 materialAmbient;
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;
uniform float materialShininess;
flat out vec3 vAmbient;
flat out vec3 vDiffuse;
flat out vec3 vSpecular;
flat out float vShininess;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;

// Phong calculations in the fragment shader use WORLD-space vectors.
out vec2 vUV;
out vec3 vWorldPos;
out vec3 vWorldNormal;
out vec3 vWorldTangent;
out vec3 vWorldBitangent;

void main() {
    mat4 M = useInstancing ? instanceModel : model;
    mat3 N = useInstancing ? instanceNormal : normalMatrix;
    vAmbient = useInstancing ? instanceAmbient : materialAmbient;
    vDiffuse = useInstancing ? instanceDiffuse : materialDiffuse;
    vSpecular = useInstancing ? instanceSpecular : materialSpecular;
    vShininess = useInstancing ? instanceShininess : materialShininess;
    // Cube UVs in object space: stable under model and camera transforms.
    vec3 n = abs(aNormal);
    if (n.y > 0.5) vUV = vec2(aPosition.x, -aPosition.z) + 0.5;
    else if (n.x > 0.5) vUV = vec2(-aPosition.z * sign(aNormal.x), aPosition.y) + 0.5;
    else vUV = vec2(aPosition.x * sign(aNormal.z), aPosition.y) + 0.5;
    // Tangent axes are the directions of increasing U and V on each cube face.
    vec3 T, B;
    if (n.y > 0.5) { T = vec3(1,0,0); B = vec3(0,0,-1); }
    else if (n.x > 0.5) { T = vec3(0,0,-sign(aNormal.x)); B = vec3(0,1,0); }
    else { T = vec3(sign(aNormal.z),0,0); B = vec3(0,1,0); }
    vWorldTangent = mat3(M) * T;
    vWorldBitangent = mat3(M) * B;
    vec4 worldPosition = M * vec4(aPosition, 1.0);
    vWorldPos = worldPosition.xyz;
    vWorldNormal = normalize(N * aNormal);
    gl_Position = projection * view * worldPosition;
}
