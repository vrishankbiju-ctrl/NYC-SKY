#version 330 core

in vec3 world_pos;
in vec3 world_normal;
in vec2 uv;
flat in float seed;
flat in float floor_count;

out vec4 fragColor;

uniform bool reflectionPass;
uniform float lit_fraction;
uniform float snow_cover;
uniform float window_brightness;

const vec3 TO_MOON = normalize(vec3(-0.35, 0.8, 0.5));
const vec3 MOONLIGHT = vec3(0.07, 0.08, 0.12);
const vec3 SKY_AMBIENT = vec3(0.04, 0.045, 0.07);
const vec3 STREET_GLOW = vec3(0.09, 0.06, 0.03);
const float STREET_GLOW_HEIGHT = 120.0;

const vec3 WARM_LIGHT = vec3(1.0, 0.74, 0.42);
const vec3 COOL_LIGHT = vec3(0.62, 0.72, 0.85);
const vec3 DARK_GLASS = vec3(0.012, 0.016, 0.028);
const vec3 ROOF_COLOR = vec3(0.10, 0.10, 0.11);

const float TOWER_MIN_FLOORS = 18.0;
const float TOWER_FULL_FLOORS = 40.0;

float hash(float n) {
    return fract(sin(n * 127.1) * 43758.5453);
}

float hash(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

vec3 wallColor() {
    float pick = hash(seed * 5.3 + 1.0);
    if (pick < 0.30) return vec3(0.34, 0.33, 0.33);
    if (pick < 0.55) return vec3(0.30, 0.17, 0.12);
    if (pick < 0.80) return vec3(0.12, 0.14, 0.18);
    return vec3(0.46, 0.43, 0.38);
}

vec3 nightLighting(vec3 N) {
    float moon = max(dot(N, TO_MOON), 0.0);
    float nearStreet = 1.0 - clamp(world_pos.y / STREET_GLOW_HEIGHT, 0.0, 1.0);
    return SKY_AMBIENT + MOONLIGHT * moon + STREET_GLOW * nearStreet * nearStreet;
}

void main() {
    if (reflectionPass && world_pos.y < 0.0) discard;
    vec3 N = normalize(world_normal);
    vec3 lighting = nightLighting(N);

    if (N.y > 0.5) {
        fragColor = vec4(mix(ROOF_COLOR,vec3(.72,.79,.86),snow_cover) * lighting, 1.0);
        return;
    }

    float tower = smoothstep(TOWER_MIN_FLOORS, TOWER_FULL_FLOORS, floor_count);
    float glassy = tower * step(0.3, hash(seed * 11.7));
    vec2 windowHalfSize = mix(vec2(0.24, 0.30), vec2(0.44, 0.38), glassy);
    float windowCoverage = 4.0 * windowHalfSize.x * windowHalfSize.y;

    float coolShare = mix(0.08, 0.55, tower) * mix(0.4, 1.4, hash(seed * 3.3));
    coolShare = clamp(coolShare, 0.0, 1.0);
    float buildingLit = clamp(lit_fraction * mix(0.35, 1.65, hash(seed * 7.1)), 0.0, 1.0);

    vec3 wall = wallColor() * lighting;

    vec2 cell = floor(uv);
    vec2 inCell = fract(uv);
    vec2 cellsPerPixel = fwidth(uv);

    float floorMood = hash(vec2(cell.y, seed * 91.7));
    float litChance = clamp(buildingLit * mix(0.4, 1.6, floorMood), 0.0, 1.0);
    if (cell.y < 1.0) litChance = max(litChance, 0.7);

    float windowsPerRoom = 1.0 + floor(hash(seed * 13.1) * mix(2.0, 5.0, tower));
    vec2 roomId = vec2(floor(cell.x / windowsPerRoom), cell.y) + seed * vec2(37.0, 17.0);
    vec2 cellId = cell + seed * vec2(53.0, 29.0);
    float isLit = step(hash(roomId), litChance);
    float isCool = step(hash(roomId + 71.3), coolShare);
    float curtain = hash(cellId + 13.9);
    float dimmer = mix(0.25, 1.3, curtain * curtain) * mix(0.7, 1.2, hash(roomId + 5.7));
    float blinds = mix(0.75, 1.0, inCell.y);

    vec3 lightColor = mix(WARM_LIGHT, COOL_LIGHT, isCool);
    vec3 window = mix(DARK_GLASS, lightColor * window_brightness * dimmer * blinds, isLit);

    vec2 fromCenter = abs(inCell - 0.5);
    vec2 softEdge = clamp(cellsPerPixel, 0.001, 0.5);
    vec2 inside = smoothstep(windowHalfSize + softEdge, windowHalfSize - softEdge, fromCenter);
    vec3 detailed = mix(wall, window, inside.x * inside.y);

    vec3 averageLight = mix(WARM_LIGHT, COOL_LIGHT, coolShare) * window_brightness * 0.57 * 0.875;
    vec3 averageWindow = mix(DARK_GLASS, averageLight, buildingLit);
    vec3 averaged = mix(wall, averageWindow, windowCoverage);

    float detail = 1.0 - smoothstep(0.6, 1.6, max(cellsPerPixel.x, cellsPerPixel.y));
    fragColor = vec4(mix(averaged, detailed, detail), 1.0);
}
