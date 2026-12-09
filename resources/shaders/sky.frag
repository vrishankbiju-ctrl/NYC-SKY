#version 330 core

in vec2 uv;

out vec4 fragColor;

uniform mat4 inverse_view_proj;
uniform vec3 camera_pos;
uniform vec3 zenith_color;
uniform vec3 horizon_color;
uniform vec3 city_glow_color;
uniform vec3 ground_color;

const float WIDE_GLOW_FALLOFF = 6.0;
const float TIGHT_GLOW_FALLOFF = 20.0;
const float STAR_GRID = 220.0;
const float STAR_DENSITY = 0.012;
const float STAR_RADIUS = 0.14;

float hash(vec3 point) {
    point = fract(point * 0.1031);
    point += dot(point, point.zyx + 31.32);
    return fract((point.x + point.y) * point.z);
}

vec3 viewDirection() {
    vec4 farPoint = inverse_view_proj * vec4(uv * 2.0 - 1.0, 1.0, 1.0);
    return normalize(farPoint.xyz / farPoint.w - camera_pos);
}

float stars(vec3 direction) {
    vec3 gridPosition = direction * STAR_GRID;
    vec3 cell = floor(gridPosition);
    if (hash(cell) > STAR_DENSITY) return 0.0;

    vec3 starOffset = vec3(hash(cell + 1.7), hash(cell + 5.3), hash(cell + 9.1)) * 0.6 + 0.2;
    float distanceToStar = length(fract(gridPosition) - starOffset);
    float brightness = mix(0.25, 0.9, hash(cell + 3.9));
    return brightness * smoothstep(STAR_RADIUS, 0.0, distanceToStar);
}

void main() {
    vec3 direction = viewDirection();
    float elevation = direction.y;
    float towardsHorizon = 1.0 - clamp(elevation, 0.0, 1.0);

    vec3 skyColor = mix(zenith_color, horizon_color, pow(towardsHorizon, 4.0));
    float glowAmount = 0.65 * pow(towardsHorizon, WIDE_GLOW_FALLOFF) + 0.55 * pow(towardsHorizon, TIGHT_GLOW_FALLOFF);
    skyColor += city_glow_color * glowAmount;
    skyColor += vec3(stars(direction)) * smoothstep(0.08, 0.4, elevation);

    vec3 color = mix(skyColor, ground_color, smoothstep(0.0, -0.03, elevation));
    fragColor = vec4(color, 1.0);
}
