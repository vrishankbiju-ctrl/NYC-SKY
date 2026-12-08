#version 330 core
uniform sampler2D image;   // the picture so far (was sceneColorTexture)
uniform sampler2D depth;   // the depth texture (was sceneDepthTexture)
uniform bool showDepthView;
uniform float nearPlane;
uniform float farPlane;
uniform bool fogEnabled;
uniform bool fogLinear;
uniform float fogDensity;
uniform vec3 fogColor;
uniform bool fogMatchSky;            // NEW: use the sky's color in each direction instead of fogColor
uniform float fogHeightFalloff;      // NEW: how fast the fog thins out going up
uniform float fogBaseHeight;         // NEW: height where the fog is fogDensity thick
uniform mat4 inverseViewProjection; // NEW: turns screen position + depth back into a world position
uniform vec3 cameraPosition;         // NEW
uniform bool dofEnabled;
uniform float focusDistance;
uniform float focusRange;
uniform float maxBlurRadius;
out vec4 fragColor;

// here is the depth texture and it isn't linear so it just turns it back into actual distance from the camera
float linearizeDepth(float depthSample) {
    float ndcDepth = depthSample * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) / (farPlane + nearPlane - ndcDepth * (farPlane - nearPlane));
}

// NEW: these are copied from sky.cpp (Anthony's sky) so the fog color matches it exactly, keep them in sync if the sky changes
const vec3 SKY_ZENITH_COLOR = vec3(0.008, 0.013, 0.035);
const vec3 SKY_HORIZON_COLOR = vec3(0.07, 0.08, 0.14);
const vec3 SKY_CITY_GLOW_COLOR = vec3(0.36, 0.18, 0.07);

// NEW: the same color sky.frag draws for this view direction (minus the stars), so a far building
// fades into exactly the sky that's behind it and there's no dark band at the horizon
vec3 skyColorInDirection(vec3 viewDirection) {
    float towardsHorizon = 1.0 - clamp(viewDirection.y, 0.0, 1.0); // looking down counts as the horizon since that is the haze we see over the water
    vec3 sky = mix(SKY_ZENITH_COLOR, SKY_HORIZON_COLOR, pow(towardsHorizon, 4.0));
    float glow = 0.65 * pow(towardsHorizon, 6.0) + 0.55 * pow(towardsHorizon, 20.0);
    return sky + SKY_CITY_GLOW_COLOR * glow;
}

// NEW: turns this pixel's depth back into where it is in the world
vec3 worldPositionAt(vec2 uv, float rawDepth) {
    vec4 ndcPosition = vec4(uv * 2.0 - 1.0, rawDepth * 2.0 - 1.0, 1.0);
    vec4 worldPosition = inverseViewProjection * ndcPosition;
    return worldPosition.xyz / worldPosition.w;
}

// fog moved into its own function so the depth of field samples can get fogged too
// CHANGED: takes the uv instead of the view distance so it can work out the world position, the real distance and the direction
vec3 applyFog(vec3 color, vec2 uv, float rawDepth) {
    if (!fogEnabled) return color;
    if (rawDepth >= 1.0) return color; // CHANGED: empty background is Anthony's sky now so we leave it alone instead of fogging it

    vec3 toPixel = worldPositionAt(uv, rawDepth) - cameraPosition;
    float rayLength = length(toPixel); // real distance, not just depth, so the fog doesn't change toward the screen edges
    vec3 viewDirection = toPixel / max(rayLength, 0.0001);

    float fogVisibility; // here is how much of the real color that survives and where 1 is clear and 0 is just fully fogged
    if (fogLinear) {
        float fogEnd = 3.0 / max(fogDensity, 0.0001); // fades evenly to full fog at fogEnd
        fogVisibility = clamp((fogEnd - rayLength) / fogEnd, 0.0, 1.0);
    } else {
        // NEW: height fog. The fog is fogDensity thick at fogBaseHeight and thins out exponentially going up,
        // so we add up (integrate) how much fog is along the ray from the camera to this pixel.
        // That integral has a closed form: density at the camera * (1 - exp(-falloff * rise)) / (falloff * dir.y)
        float densityAtCamera = fogDensity * exp(-fogHeightFalloff * (cameraPosition.y - fogBaseHeight));
        float heightChange = fogHeightFalloff * viewDirection.y * rayLength;
        float fogAlongRay = abs(heightChange) < 0.0001
            ? rayLength // looking almost flat so the density barely changes along the ray
            : (1.0 - exp(-heightChange)) / (fogHeightFalloff * viewDirection.y);
        fogVisibility = exp(-densityAtCamera * fogAlongRay);
    }

    // NEW: lit windows and lights are much brighter than the walls so they punch through the haze more
    float brightness = max(color.r, max(color.g, color.b));
    float lightCutThrough = smoothstep(1.0, 3.0, brightness);
    fogVisibility = mix(fogVisibility, sqrt(fogVisibility), lightCutThrough);

    vec3 hazeColor = fogMatchSky ? skyColorInDirection(viewDirection) : fogColor;
    return mix(hazeColor, color, fogVisibility);
}

// how blurry something at this distance should be in pixels so 0 at the focus distance and max blur once its focusRange away
float blurRadiusFor(float viewDistance) {
    float outOfFocus = abs(viewDistance - focusDistance) / max(focusRange, 0.0001);
    return clamp(outOfFocus, 0.0, 1.0) * maxBlurRadius;
}

void main() {
    // new so that the work out this pixels spot on the screen ourselves since the vertex shader doesn't give us fragUv
    vec2 pixelSize = 1.0 / vec2(textureSize(image, 0));
    vec2 fragUv = gl_FragCoord.xy *  pixelSize;

    float rawDepth = texture(depth, fragUv).r;
    float viewDistance = linearizeDepth(rawDepth);

    if (showDepthView) {
        // CHANGED: was (viewDistance - nearPlane) / (farPlane - nearPlane), but with far = 40000 the whole city
        // (about 500 to 8000 away) landed between 0.01 and 0.2 so it all looked black. A log scale spreads it out.
        float logDistance = log(max(viewDistance, nearPlane) / nearPlane) / log(farPlane / nearPlane);
        float normalizedDistance = clamp(logDistance, 0.0, 1.0); // near is just black and far is just white
        // tonemap.frag runs after this and does 1 - exp(-color), which would squash white down to gray,
        // so we undo it here (-log(1 - v)) and the gray value we pick is what actually reaches the screen
        float preTonemapGray = -log(1.0 - min(normalizedDistance, 0.999));
        fragColor = vec4(vec3(preTonemapGray), 1.0);
        return;
    }

    vec3 sceneColor = applyFog(texture(image, fragUv).rgb, fragUv, rawDepth);

    if (dofEnabled) {
        float centerRadius = blurRadiusFor(viewDistance);
        if (centerRadius > 0.5) { // basically in focus so no need to blur
            vec3 colorSum = sceneColor;
            float weightSum = 1.0;
            for (int i = 1; i < 32; i++) {
                float sampleRadius = sqrt(float(i) / 32.0) * centerRadius; // golden angle spiral so the 32 samples spread out evenly over a disk
                float angle = float(i) * 2.39996;
                vec2 sampleUv = fragUv + vec2(cos(angle), sin(angle)) * sampleRadius * pixelSize;

                float sampleRawDepth = texture(depth, sampleUv).r;
                float sampleDistance = linearizeDepth(sampleRawDepth);
                float weight = clamp(blurRadiusFor(sampleDistance) - sampleRadius + 1.0, 0.0, 1.0); // just skip samples that are sharp so in focus stuff doesnt smear onto the blurry background
                vec3 sampleColor = applyFog(texture(image, sampleUv).rgb, sampleUv, sampleRawDepth);
                colorSum += sampleColor * weight;
                weightSum += weight;
            }
            sceneColor = colorSum / weightSum; // just the average of everything we sampled
        }
    }

    fragColor = vec4(sceneColor, 1.0);
}