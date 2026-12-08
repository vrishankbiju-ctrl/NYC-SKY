#include "atmosphere.h"

AtmosphereSettings atmosphereSettings;

// the pass only runs when one of the effects is on and the 0 means the standard pipeline skips it
static int atmosphereRunCount() {
    bool anythingOn = atmosphereSettings.showDepthView || atmosphereSettings.fogEnabled || atmosphereSettings.dofEnabled;
    return anythingOn ? 1 : 0;
}

// sends trhe settings to atmosphere.frag every frame so just the same idea as the glUniform calls in project 6
static void setAtmosphereUniforms(const Shader &shader, int run) {
    shader.setFloat("nearPlane", atmosphereSettings.nearPlane);
    shader.setFloat("farPlane", atmosphereSettings.farPlane);
    shader.setInt("showDepthView", atmosphereSettings.showDepthView);
    shader.setInt("fogEnabled", atmosphereSettings.fogEnabled);
    shader.setInt("fogLinear", atmosphereSettings.fogLinear);
    shader.setFloat("fogDensity", atmosphereSettings.fogDensity);
    shader.setVec3("fogColor", atmosphereSettings.fogColor);
    shader.setInt("dofEnabled", atmosphereSettings.dofEnabled);
    shader.setFloat("focusDistance", atmosphereSettings.focusDistance);
    shader.setFloat("focusRange", atmosphereSettings.focusRange);
    shader.setFloat("maxBlurRadius", atmosphereSettings.maxBlurRadius);
}

void addAtmospherePass(PostProcessor &postProcessor) {
    postProcessor.addPass(":/resources/shaders/atmosphere.frag", atmosphereRunCount, setAtmosphereUniforms);
}