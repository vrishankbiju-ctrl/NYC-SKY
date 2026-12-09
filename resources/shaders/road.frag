#version 330 core
in vec3 world_pos;
// x: meters left of the centerline, y: meters along the road from its start
in vec2 road_uv;
// half width, length, start setback, end setback, all in meters
flat in vec4 road_dimensions;
// travel lanes, parking lanes, 1 if one way
flat in vec3 lane_info;

out vec4 fragColor;

uniform float snow_cover;

const vec3 ASPHALT = vec3(0.075, 0.077, 0.082);
const vec3 WHITE_PAINT = vec3(0.62, 0.62, 0.60);
const vec3 YELLOW_PAINT = vec3(0.62, 0.45, 0.10);
const vec3 SNOW = vec3(0.65, 0.72, 0.80);
// matches the terrain's lighting of flat ground, so roads and pavement sit in the same light
const float GROUND_LIGHTING = 0.736;

const float PARKING_LANE_WIDTH = 2.4;
const float MIN_TRAVEL_LANE_WIDTH = 2.7;
const float ASSUMED_LANE_WIDTH = 3.3;

const float LINE_HALF_WIDTH = 0.07;
const float DOUBLE_LINE_OFFSET = 0.15;
const float DASH_LENGTH = 3.0;
const float DASH_PERIOD = 12.0;

const float CROSSWALK_DEPTH = 3.0;
const float CROSSWALK_BAR_PERIOD = 1.2;
const float CROSSWALK_EDGE_MARGIN = 0.4;
const float LANE_LINE_GAP_AFTER_CROSSWALK = 1.5;
const float MIN_LENGTH_FOR_CROSSWALKS = 14.0;

float hash(vec2 point) {
    return fract(sin(dot(point, vec2(127.1, 311.7))) * 43758.5453);
}

float valueNoise(vec2 point) {
    vec2 cell = floor(point);
    vec2 blend = fract(point);
    blend = blend * blend * (3.0 - 2.0 * blend);
    return mix(mix(hash(cell), hash(cell + vec2(1.0, 0.0)), blend.x),
               mix(hash(cell + vec2(0.0, 1.0)), hash(cell + vec2(1.0, 1.0)), blend.x), blend.y);
}

// How much of this pixel a stripe covers: 1 inside it, fading to its share of the pixel
// when the stripe is thinner than a pixel, so thin lines dim with distance instead of flickering.
float stripeCoverage(float distanceToCenter, float halfWidth, float pixelSize) {
    return clamp((halfWidth - distanceToCenter) / max(pixelSize, 1e-4) + 0.5, 0.0, 1.0)
         * min(1.0, 2.0 * halfWidth / max(pixelSize, 1e-4));
}

float repeatingCoverage(float coordinate, float period, float filledFraction, float pixelSize) {
    float sharp = step(fract(coordinate / period), filledFraction);
    float blurred = smoothstep(0.25 * period, period, pixelSize);
    return mix(sharp, filledFraction, blurred);
}

vec3 asphaltColor() {
    float patchNoise = valueNoise(world_pos.xz * 0.08);
    float grainNoise = valueNoise(world_pos.xz * 2.5);
    float grainFade = 1.0 - smoothstep(0.2, 1.0, fwidth(world_pos.x) + fwidth(world_pos.z));
    return ASPHALT * (0.86 + 0.22 * patchNoise + 0.12 * (grainNoise - 0.5) * grainFade);
}

void main() {
    float across = road_uv.x;
    float along = road_uv.y;
    float halfWidth = road_dimensions.x;
    float roadLength = road_dimensions.y;
    float startSetback = road_dimensions.z;
    float endSetback = road_dimensions.w;
    float acrossPixel = fwidth(across);
    float alongPixel = fwidth(along);

    vec3 color = asphaltColor();
    float paintWear = 0.72 + 0.28 * valueNoise(world_pos.xz * 0.9);

    bool hasCrosswalks = roadLength > startSetback + endSetback + MIN_LENGTH_FOR_CROSSWALKS;
    float laneLinesFrom = 0.0;
    float laneLinesTo = roadLength;

    if (hasCrosswalks) {
        float fromStart = along - startSetback;
        float fromEnd = roadLength - endSetback - along;
        bool inStartCrosswalk = startSetback > 0.0 && fromStart > 0.0 && fromStart < CROSSWALK_DEPTH;
        bool inEndCrosswalk = endSetback > 0.0 && fromEnd > 0.0 && fromEnd < CROSSWALK_DEPTH;

        if ((inStartCrosswalk || inEndCrosswalk) && abs(across) < halfWidth - CROSSWALK_EDGE_MARGIN) {
            float barCoverage = repeatingCoverage(across + halfWidth, CROSSWALK_BAR_PERIOD, 0.5, acrossPixel);
            color = mix(color, WHITE_PAINT * paintWear, barCoverage);
        }
        if (startSetback > 0.0) laneLinesFrom = startSetback + CROSSWALK_DEPTH + LANE_LINE_GAP_AFTER_CROSSWALK;
        if (endSetback > 0.0) laneLinesTo = roadLength - endSetback - CROSSWALK_DEPTH - LANE_LINE_GAP_AFTER_CROSSWALK;
    } else {
        laneLinesFrom = startSetback;
        laneLinesTo = roadLength - endSetback;
    }

    bool isIntersectionPatch = roadLength <= 0.0;
    if (!isIntersectionPatch && along > laneLinesFrom && along < laneLinesTo) {
        float travelLanes = lane_info.x;
        float travelWidth = 2.0 * halfWidth - lane_info.y * PARKING_LANE_WIDTH;
        if (travelWidth < MIN_TRAVEL_LANE_WIDTH * max(travelLanes, 1.0)) travelWidth = 2.0 * halfWidth;
        if (travelLanes < 1.0) travelLanes = max(1.0, floor(travelWidth / ASSUMED_LANE_WIDTH));
        float laneWidth = travelWidth / travelLanes;

        float fromTravelEdge = across + travelWidth / 2.0;
        float nearestLaneLine = floor(fromTravelEdge / laneWidth + 0.5);
        float distanceToLaneLine = abs(fromTravelEdge - nearestLaneLine * laneWidth);
        bool isBetweenLanes = nearestLaneLine > 0.5 && nearestLaneLine < travelLanes - 0.5;

        bool isOneWay = lane_info.z > 0.5;
        float centerLaneLine = floor(travelLanes / 2.0 + 0.5);
        bool isCenterLine = !isOneWay && abs(nearestLaneLine - centerLaneLine) < 0.5;

        if (isBetweenLanes && isCenterLine) {
            float lineCoverage = stripeCoverage(abs(distanceToLaneLine - DOUBLE_LINE_OFFSET), LINE_HALF_WIDTH, acrossPixel);
            color = mix(color, YELLOW_PAINT * paintWear, lineCoverage);
        } else if (isBetweenLanes) {
            float lineCoverage = stripeCoverage(distanceToLaneLine, LINE_HALF_WIDTH, acrossPixel);
            float dashCoverage = repeatingCoverage(along, DASH_PERIOD, DASH_LENGTH / DASH_PERIOD, alongPixel);
            color = mix(color, WHITE_PAINT * paintWear, lineCoverage * dashCoverage);
        }
    }

    color = mix(color, SNOW, clamp(snow_cover, 0.0, 1.0) * 0.75);
    fragColor = vec4(color * GROUND_LIGHTING, 1.0);
}
