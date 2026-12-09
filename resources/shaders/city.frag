#version 330 core

in vec3 world_pos;
in vec3 world_normal;
in vec2 uv;
flat in float seed;
flat in float floor_count;

out vec4 fragColor;

uniform bool reflectionPass;
uniform float lit_fraction;
uniform float window_brightness;

const vec3 TO_MOON = normalize(vec3(-0.35, 0.8, 0.5));
const vec3 MOONLIGHT = vec3(0.26, 0.29, 0.40);
const vec3 SKY_AMBIENT = vec3(0.17, 0.18, 0.25);
const vec3 STREET_GLOW = vec3(0.34, 0.23, 0.12);
const float STREET_GLOW_HEIGHT = 120.0;

const vec3 WARM_LIGHT = vec3(1.0, 0.74, 0.42);
const vec3 COOL_LIGHT = vec3(0.62, 0.72, 0.85);
const vec3 DARK_GLASS = vec3(0.02, 0.026, 0.045);
const vec3 ROOF_COLOR = vec3(0.16, 0.16, 0.17);
const vec3 MACHINERY_COLOR = vec3(0.36, 0.35, 0.34);
// glow of the streets and windows below, reaching the sides of masts and rooftop machinery
const vec3 CITY_UPLIGHT = vec3(0.30, 0.22, 0.14);

const float TOWER_MIN_FLOORS = 18.0;
const float TOWER_FULL_FLOORS = 40.0;

float hash(float value) {
    return fract(sin(value * 127.1) * 43758.5453);
}

float hash(vec2 point) {
    vec3 scrambled = fract(vec3(point.xyx) * vec3(0.1031, 0.1030, 0.0973));
    scrambled += dot(scrambled, scrambled.yzx + 33.33);
    return fract((scrambled.x + scrambled.y) * scrambled.z);
}

vec3 wallColor() {
    float choice = hash(seed * 5.3 + 1.0);
    if (choice < 0.30) return vec3(0.42, 0.41, 0.40);
    if (choice < 0.55) return vec3(0.40, 0.23, 0.17);
    if (choice < 0.80) return vec3(0.20, 0.23, 0.29);
    return vec3(0.55, 0.51, 0.45);
}

vec3 nightLighting(vec3 normal) {
    float moonFacing = max(dot(normal, TO_MOON), 0.0);
    float nearStreet = 1.0 - clamp(world_pos.y / STREET_GLOW_HEIGHT, 0.0, 1.0);
    return SKY_AMBIENT + MOONLIGHT * moonFacing + STREET_GLOW * nearStreet * nearStreet;
}

void main() {
    if (reflectionPass && world_pos.y < 0.0) discard;
    vec3 normal = normalize(world_normal);
    vec3 lighting = nightLighting(normal);

    if (normal.y > 0.5) {
        fragColor = vec4(ROOF_COLOR * lighting, 1.0);
        return;
    }

    bool hasWindows = floor_count > 0.5;
    if (!hasWindows) {
        float shade = mix(0.75, 1.15, hash(seed * 17.3));
        vec3 cityUplight = CITY_UPLIGHT * (1.0 - abs(normal.y));
        fragColor = vec4(MACHINERY_COLOR * shade * (lighting + cityUplight), 1.0);
        return;
    }

    float towerAmount = smoothstep(TOWER_MIN_FLOORS, TOWER_FULL_FLOORS, floor_count);
    float glassAmount = towerAmount * step(0.3, hash(seed * 11.7));
    vec2 windowHalfSize = mix(vec2(0.24, 0.30), vec2(0.44, 0.38), glassAmount);
    float windowCoverage = 4.0 * windowHalfSize.x * windowHalfSize.y;

    float coolShare = mix(0.08, 0.55, towerAmount) * mix(0.4, 1.4, hash(seed * 3.3));
    coolShare = clamp(coolShare, 0.0, 1.0);
    float buildingLit = clamp(lit_fraction * mix(0.35, 1.65, hash(seed * 7.1)), 0.0, 1.0);

    vec3 litWall = wallColor() * lighting;

    vec2 cell = floor(uv);
    vec2 inCell = fract(uv);
    vec2 cellsPerPixel = fwidth(uv);

    float floorLitBias = hash(vec2(cell.y, seed * 91.7));
    float litChance = clamp(buildingLit * mix(0.4, 1.6, floorLitBias), 0.0, 1.0);
    if (cell.y < 1.0) litChance = max(litChance, 0.7);

    float windowsPerRoom = 1.0 + floor(hash(seed * 13.1) * mix(2.0, 5.0, towerAmount));
    vec2 roomId = vec2(floor(cell.x / windowsPerRoom), cell.y) + seed * vec2(37.0, 17.0);
    vec2 cellId = cell + seed * vec2(53.0, 29.0);
    float isLit = step(hash(roomId), litChance);
    float isCool = step(hash(roomId + 71.3), coolShare);
    float curtainOpenness = hash(cellId + 13.9);
    float roomBrightness = mix(0.25, 1.3, curtainOpenness * curtainOpenness) * mix(0.7, 1.2, hash(roomId + 5.7));
    float blindsShade = mix(0.75, 1.0, inCell.y);

    vec3 lightColor = mix(WARM_LIGHT, COOL_LIGHT, isCool);
    vec3 windowColor = mix(DARK_GLASS, lightColor * window_brightness * roomBrightness * blindsShade, isLit);

    vec2 fromCenter = abs(inCell - 0.5);
    vec2 softEdge = clamp(cellsPerPixel, 0.001, 0.5);
    vec2 insideWindow = smoothstep(windowHalfSize + softEdge, windowHalfSize - softEdge, fromCenter);
    vec3 closeUpColor = mix(litWall, windowColor, insideWindow.x * insideWindow.y);

    vec3 averageLight = mix(WARM_LIGHT, COOL_LIGHT, coolShare) * window_brightness * 0.57 * 0.875;
    vec3 averageWindow = mix(DARK_GLASS, averageLight, buildingLit);
    vec3 distantColor = mix(litWall, averageWindow, windowCoverage);

    float closeUpAmount = 1.0 - smoothstep(0.6, 1.6, max(cellsPerPixel.x, cellsPerPixel.y));
    fragColor = vec4(mix(distantColor, closeUpColor, closeUpAmount), 1.0);
}
