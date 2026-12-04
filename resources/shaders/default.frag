#version 330 core

in vec3 world_pos;
in vec3 world_normal;

out vec4 fragColor;

//matches LightType in scenedata.h
const int LIGHT_POINT = 0;
const int LIGHT_DIRECTIONAL = 1;
const int LIGHT_SPOT = 2;

struct Light {
    int type;
    vec3 color;
    vec3 function;
    vec3 pos;
    vec3 dir;
    float penumbra;
    float angle;
};

uniform Light lights[8];
uniform int num_lights;

uniform float k_a;
uniform float k_d;
uniform float k_s;

uniform vec3 c_ambient;
uniform vec3 c_diffuse;
uniform vec3 c_specular;
uniform float shininess;

uniform vec3 camera_pos;

//min(1, 1 / (c1 + c2 * d + c3 * d^2))
float attenuation(vec3 f, float dist) {
    float denom = f.x + f.y * dist + f.z * dist * dist;
    if (denom <= 0.0) return 1.0;
    return min(1.0, 1.0 / denom);
}

float spotFalloff(Light light, vec3 toPoint) {
    float x = acos(clamp(dot(normalize(light.dir), toPoint), -1.0, 1.0));
    float outer = light.angle;
    float inner = light.angle - light.penumbra;

    if (x <= inner) return 1.0;
    if (x >= outer) return 0.0;

    float t = (x - inner) / (outer - inner);
    return 1.0 - (-2.0 * t * t * t + 3.0 * t * t);
}

void main() {
    vec3 N = normalize(world_normal);
    vec3 V = normalize(camera_pos - world_pos);

    vec3 diffuse = k_d * c_diffuse;
    vec3 specular = k_s * c_specular;

    //ambient color handling
    vec3 color = k_a * c_ambient;

    for (int i = 0; i < num_lights; i++) {
        vec3 L;
        float intensity = 1.0;

        if (lights[i].type == LIGHT_DIRECTIONAL) {
            L = -normalize(lights[i].dir);
        } else {
            vec3 toLight = lights[i].pos - world_pos;
            float dist = length(toLight);
            L = toLight / dist;
            intensity = attenuation(lights[i].function, dist);

            if (lights[i].type == LIGHT_SPOT) {
                intensity *= spotFalloff(lights[i], -L);
            }
        }

        float NdotL = dot(N, L);
        if (NdotL <= 0.0 || intensity <= 0.0) continue;

        vec3 R = 2.0 * NdotL * N - L;
        float RdotV = max(0.0, dot(R, V));

        //pow(0, 0) is undefined in glsl
        float spec = shininess > 0.0 ? pow(RdotV, shininess) : 1.0;

        color += intensity * lights[i].color * (diffuse * NdotL + specular * spec);
    }

    // Not clamped: the scene target is floating point, so bright values feed bloom.
    fragColor = vec4(color, 1.0);
}
