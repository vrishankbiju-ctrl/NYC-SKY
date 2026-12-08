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

// fog moved into its own function so the depth of field samples can get fogged too
vec3 applyFog(vec3 color, float viewDistance, float rawDepth) {
    if (!fogEnabled) return color;
    float fogVisibility; // here is how much of the real color that survives and where 1 is clear and 0 is just fully fogged
    if (fogLinear) {
        float fogEnd = 3.0 / max(fogDensity, 0.0001); // fades evenly to full fog at fogEnd
        fogVisibility = clamp((fogEnd - viewDistance) / fogEnd, 0.0, 1.0);
    } else {
        fogVisibility = exp(-fogDensity * viewDistance); // just gets thick fast with distance
    }
    if (rawDepth >= 1.0) fogVisibility = 1.0; // CHANGED: empty background is Anthony's sky now so we leave it alone instead of fogging it
    return mix(fogColor, color, fogVisibility);
}

// how blurry something at this distance should be in pixels so 0 at the focus distance and max blur once its focusRange away
float blurRadiusFor(float viewDistance) {
    float outOfFocus = abs(viewDistance - focusDistance) / max(focusRange, 0.0001);
    return clamp(outOfFocus, 0.0, 1.0) * maxBlurRadius;
}

void main() {
    // NEW: work out this pixel's spot on the screen ourselves since Anthony's vertex shader doesn't give us fragUv
    vec2 pixelSize = 1.0 / vec2(textureSize(image, 0));
    vec2 fragUv = gl_FragCoord.xy *