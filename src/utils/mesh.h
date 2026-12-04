#pragma once

#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <vector>

class Mesh
{
public:
    // `data` is interleaved floats. `layout` gives the float count of each attribute, in
    // location order: the default {3, 3} is position (location 0) and normal (location 1).
    void setData(const std::vector<float> &data, const std::vector<int> &layout = {3, 3});
    void draw() const;
    void destroy();

    // For callers that add their own attributes or draw calls, e.g. instancing.
    GLuint vao() const { return m_vao; }
    GLsizei numVertices() const { return m_numVertices; }
    int numAttributes() const { return m_numAttributes; }

private:
    GLuint m_vbo = 0;
    GLuint m_vao = 0;
    GLsizei m_numVertices = 0;
    int m_numAttributes = 0;
};
