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

    // Pass shaders read the previous pass from `image`, the untouched scene from `scene`,
    // and the scene's depth buffer from `depth` (raw [0, 1] values in .r, not linearized).
    // Color is floating point and unclamped until it reaches the screen.
    // A pass runs runCount() times in a row each frame; 0 skips it.
    void addPass(const char *fragPath, RunCount runCount, SetUniforms setUniforms = {});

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
    };

    Target makeTarget(bool withDepth) const;
    void makeTargets();
    void destroyTargets();
    void drawPass(const Pass &pass, int run, GLuint inputTexture, GLuint outputFbo) const;
    void copySceneTo(GLuint outputFbo) const;

    int m_width = 0;
    int m_height = 0;
    GLuint m_triangleVao = 0;
    Target m_scene;
    Target m_scratch[2];
    std::vector<Pass> m_passes;
};
