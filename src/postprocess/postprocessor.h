#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <functional>
#include <vector>
#include "utils/shader.h"

class PostProcessor
{
public:
    using RunCount = std::function<int()>;
    using SetUniforms = std::function<void(const Shader &, int run)>;

    void init(int width, int height);
    void resize(int width, int height);
    void destroy();

    // Pass shaders can read four samplers:
    //   - image: output of the previous pass
    //   - scene: the untouched scene render
    //   - depth: the scene's depth buffer, raw [0, 1] in .r, not linearized
    //   - held:  the image that entered the most recent pass added with holdsInput, or the
    //          scene if there is none yet
    //   - Color is floating point and unclamped until it reaches the screen.
    //   - A pass runs runCount() times in a row each frame; 0 skips it.
    //   - holdsInput keeps the image entering this pass available to later passes as `held`,
    //     for effects that blur a copy and then add it back, like bloom.
    void addPass(const char *fragPath, RunCount runCount, SetUniforms setUniforms = {}, bool holdsInput = false);

    void beginScene() const;
    void present(GLuint outputFbo) const;

private:
    struct Target {
        GLuint fbo = 0;
        GLuint color = 0;
        GLuint depth = 0;
    };

    struct Pass {
        Shader shader;
        RunCount runCount;
        SetUniforms setUniforms;
        bool holdsInput = false;
    };

    Target makeTarget(bool withDepth) const;
    void makeTargets();
    void destroyTargets();
    void drawPass(const Pass &pass, int run, GLuint inputTexture, GLuint heldTexture, GLuint outputFbo) const;
    void copySceneTo(GLuint outputFbo) const;

    int m_width = 0;
    int m_height = 0;
    GLuint m_triangleVao = 0;
    Target m_scene;
    static const int NUM_SCRATCH = 3;
    Target m_scratch[NUM_SCRATCH];
    std::vector<Pass> m_passes;
};
