#pragma once
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <vector>
#include <array>
#include "utils/mesh.h"

// Packed floats: model (16), normal matrix (9), ambient/diffuse/specular (9), shininess (1).
using InstanceData = std::array<float, 35>;

// CPU tessellation data is stored once per primitive type on the GPU.
class GPUMesh {
public:
    void upload(const std::vector<float>& vertexData);
    void draw() const;
    void uploadInstances(const std::vector<InstanceData>& instances);
    void drawInstanced() const;
    void destroy();  // call while OpenGL context is current
private:
    Mesh m_mesh;
    GLuint m_instanceVbo = 0;
    GLsizei m_instanceCount = 0;
};
