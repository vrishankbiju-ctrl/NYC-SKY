#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>
#include "camera/camera.h"
#include "utils/shader.h"

// Night sky drawn as a fullscreen background behind everything else.
class Sky
{
public:
    // Fog should fade towards this so the horizon has no seam.
    static const glm::vec3 HORIZON_COLOR;

    void init();
    void draw(const Camera &camera) const;
    void destroy();

private:
    Shader m_shader;
    GLuint m_triangleVao = 0;
};
