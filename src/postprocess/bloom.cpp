#include "bloom.h"

#include "settings.h"

static int bloomRunCount() {
    return settings.bloom ? 1 : 0;
}

static int blurRunCount() {
    return settings.bloom ? 2 * settings.bloomBlurIterations : 0;
}

static void setBrightUniforms(const Shader &shader, int run) {
    shader.setFloat("threshold", settings.bloomThreshold);
}

static void setBlurUniforms(const Shader &shader, int run) {
    bool horizontal = run % 2 == 0;
    shader.setInt("horizontal", horizontal);
    int iteration = run / 2;
    shader.setFloat("spread", 1.f + iteration * settings.bloomRadius);
}

static void setCombineUniforms(const Shader &shader, int run) {
    shader.setFloat("intensity", settings.bloomIntensity);
}

void addBloomPasses(PostProcessor &postProcessor) {
    postProcessor.addPass(":/resources/shaders/bloom_bright.frag", bloomRunCount, setBrightUniforms, true);
    postProcessor.addPass(":/resources/shaders/bloom_blur.frag", blurRunCount, setBlurUniforms);
    postProcessor.addPass(":/resources/shaders/bloom_combine.frag", bloomRunCount, setCombineUniforms);
}
