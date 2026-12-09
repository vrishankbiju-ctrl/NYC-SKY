#include "colorgrading.h"

#include "settings.h"

static int gradingRunCount() {
    return settings.colorGrading ? 1 : 0;
}

static void setGradingUniforms(const Shader &shader, int run) {
    shader.setFloat("exposure", settings.gradeExposure);
    shader.setFloat("contrast", settings.gradeContrast);
    shader.setFloat("saturation", settings.gradeSaturation);
    shader.setFloat("temperature", settings.gradeTemperature);
    shader.setFloat("splitTone", settings.gradeSplitTone);
    shader.setFloat("vignette", settings.gradeVignette);
}

void addColorGradingPass(PostProcessor &postProcessor) {
    postProcessor.addPass(":/resources/shaders/color_grade.frag", gradingRunCount, setGradingUniforms);
}
