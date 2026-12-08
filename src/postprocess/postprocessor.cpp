#include "postprocessor.h"

#include <iostream>

using namespace std;

static GLuint makeTexture(GLint internalFormat, GLenum format, GLenum type, GLint filter, int width, int height) {
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

void PostProcessor::init(int width, int height) {
    m_width = width;
    m_height = height;
    glGenVertexArrays(1, &m_triangleVao);
    makeTargets();
}

void PostProcessor::resize(int width, int height) {
    if (width == m_width && height == m_height) return;
    m_width = width;
    m_height = height;
    destroyTargets();
    makeTargets();
}

void PostProcessor::destroy() {
    destroyTargets();
    glDeleteVertexArrays(1, &m_triangleVao);
    m_triangleVao = 0;
    for (Pass &pass : m_passes) pass.shader.destroy();
    m_passes.clear();
}

void PostProcessor::addPass(const char *fragPath, RunCount runCount, SetUniforms setUniforms, bool holdsInput) {
    Pass pass;
    pass.shader.load(":/resources/shaders/fullscreen.vert", fragPath);
    pass.runCount = std::move(runCount);
    pass.setUniforms = std::move(setUniforms);
    pass.holdsInput = holdsInput;
    m_passes.push_back(std::move(pass));
}

void PostProcessor::beginScene() const {
    glBindFramebuffer(GL_FRAMEBUFFER, m_scene.fbo);
    glViewport(0, 0, m_width, m_height);
}

void PostProcessor::present(GLuint outputFbo) const {
    struct Step {
        const Pass *pass;
        int run;
    };
    vector<Step> steps;
    for (const Pass &pass : m_passes) {
        int runs = pass.runCount();
        for (int run = 0; run < runs; run++) steps.push_back({&pass, run});
    }

    if (steps.empty()) {
        copySceneTo(outputFbo);
        return;
    }

    const int sceneTarget = -1;
    int inputTarget = sceneTarget;
    int heldTarget = sceneTarget;
    auto colorOf = [this](int target) { return target < 0 ? m_scene.color : m_scratch[target].color; };

    glDisable(GL_DEPTH_TEST);
    for (size_t i = 0; i < steps.size(); i++) {
        if (steps[i].pass->holdsInput && steps[i].run == 0) heldTarget = inputTarget;

        int outputTarget = 0;
        while (outputTarget == inputTarget || outputTarget == heldTarget) outputTarget++;

        bool isLast = i + 1 == steps.size();
        drawPass(*steps[i].pass, steps[i].run, colorOf(inputTarget), colorOf(heldTarget),
                 isLast ? outputFbo : m_scratch[outputTarget].fbo);
        inputTarget = outputTarget;
    }
    glEnable(GL_DEPTH_TEST);
}

PostProcessor::Target PostProcessor::makeTarget(bool withDepth) const {
    Target target;
    glGenFramebuffers(1, &target.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, target.fbo);

    // Float color so values above 1 (lit windows, spire lights) survive until the last pass.
    target.color = makeTexture(GL_RGBA16F, GL_RGBA, GL_FLOAT, GL_LINEAR, m_width, m_height);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.color, 0);

    if (withDepth) {
        target.depth = makeTexture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, GL_NEAREST, m_width, m_height);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, target.depth, 0);
    }

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        cerr << "PostProcessor: framebuffer incomplete at " << m_width << "x" << m_height << endl;
    }
    return target;
}

void PostProcessor::makeTargets() {
    GLint previousFbo;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFbo);

    m_scene = makeTarget(true);
    for (Target &scratch : m_scratch) scratch = makeTarget(false);

    glBindFramebuffer(GL_FRAMEBUFFER, previousFbo);
}

void PostProcessor::destroyTargets() {
    for (Target *target : {&m_scene, &m_scratch[0], &m_scratch[1], &m_scratch[2]}) {
        glDeleteFramebuffers(1, &target->fbo);
        glDeleteTextures(1, &target->color);
        glDeleteTextures(1, &target->depth);
        *target = Target();
    }
}

void PostProcessor::drawPass(const Pass &pass, int run, GLuint inputTexture, GLuint heldTexture, GLuint outputFbo) const {
    glBindFramebuffer(GL_FRAMEBUFFER, outputFbo);
    glViewport(0, 0, m_width, m_height);

    pass.shader.use();
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, heldTexture);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_scene.depth);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_scene.color);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, inputTexture);
    pass.shader.setInt("image", 0);
    pass.shader.setInt("scene", 1);
    pass.shader.setInt("depth", 2);
    pass.shader.setInt("held", 3);
    if (pass.setUniforms) pass.setUniforms(pass.shader, run);

    glBindVertexArray(m_triangleVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    for (GLenum unit : {GL_TEXTURE3, GL_TEXTURE2, GL_TEXTURE1, GL_TEXTURE0}) {
        glActiveTexture(unit);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    pass.shader.unuse();
}

void PostProcessor::copySceneTo(GLuint outputFbo) const {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_scene.fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, outputFbo);
    glBlitFramebuffer(0, 0, m_width, m_height, 0, 0, m_width, m_height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, outputFbo);
}
