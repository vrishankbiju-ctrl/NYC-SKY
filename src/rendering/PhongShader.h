#pragma once
#include <GL/glew.h>
#include "utils/sceneparser.h"
#include "camera/camera.h"
class PhongShader {
public:
    void initialize();
    void destroy();
    void bind() const;
    void unbind() const;
    GLuint program() const { return m_shader; }
    void setFrame(const Camera& camera, const RenderData& scene, float nearPlane, float farPlane) const;
    void setShape(const RenderShapeData& shape) const;
    void setInstancing(bool enabled) const;
private:
    GLuint m_shader = 0;
};
