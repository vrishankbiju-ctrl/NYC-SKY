#include "mesh.h"

void Mesh::setData(const std::vector<float> &data, const std::vector<int> &layout) {
    if (m_vbo == 0) {
        glGenBuffers(1, &m_vbo);
        glGenVertexArrays(1, &m_vao);
    }

    int floatsPerVertex = 0;
    for (int size : layout) floatsPerVertex += size;

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(GLfloat), data.data(), GL_STATIC_DRAW);

    glBindVertexArray(m_vao);
    const GLsizei stride = floatsPerVertex * sizeof(GLfloat);

    int offset = 0;
    for (int i = 0; i < int(layout.size()); i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, layout[i], GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<void*>(offset * sizeof(GLfloat)));
        offset += layout[i];
    }
    // a previous, longer layout may have left extra attributes on
    for (int i = int(layout.size()); i < m_numAttributes; i++) {
        glDisableVertexAttribArray(i);
    }

    //unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    m_numAttributes = int(layout.size());
    m_numVertices = floatsPerVertex > 0 ? GLsizei(data.size() / floatsPerVertex) : 0;
}

void Mesh::draw() const {
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, m_numVertices);
    glBindVertexArray(0);
}

void Mesh::destroy() {
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
    m_vbo = 0;
    m_vao = 0;
    m_numVertices = 0;
    m_numAttributes = 0;
}
