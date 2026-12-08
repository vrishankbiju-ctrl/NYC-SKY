#include "GPUMesh.h"
#include <cstddef>

void GPUMesh::upload(const std::vector<float>& data) {
    m_mesh.setData(data);
}

void GPUMesh::draw() const {
    if (m_mesh.vao() && m_mesh.numVertices()) m_mesh.draw();
}

void GPUMesh::uploadInstances(const std::vector<InstanceData>& instances) {
    m_instanceCount = static_cast<GLsizei>(instances.size());
    if (!m_mesh.vao() || instances.empty()) return;
    if (!m_instanceVbo) glGenBuffers(1, &m_instanceVbo);
    glBindVertexArray(m_mesh.vao());
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
    glBufferData(GL_ARRAY_BUFFER, instances.size() * sizeof(InstanceData),
                 instances.data(), GL_STATIC_DRAW);
    auto attribute = [](GLuint location, GLint size, size_t offset) {
        glVertexAttribPointer(location, size, GL_FLOAT, GL_FALSE,
                              sizeof(InstanceData), reinterpret_cast<void*>(offset * sizeof(float)));
        glEnableVertexAttribArray(location);
        glVertexAttribDivisor(location, 1);
    };
    for (GLuint i = 0; i < 4; ++i) attribute(2 + i, 4, 4 * i);
    for (GLuint i = 0; i < 3; ++i) attribute(6 + i, 3, 16 + 3 * i);
    attribute(9, 3, 25);
    attribute(10, 3, 28);
    attribute(11, 3, 31);
    attribute(12, 1, 34);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void GPUMesh::drawInstanced() const {
    if (!m_mesh.vao() || !m_mesh.numVertices() || !m_instanceCount) return;
    glBindVertexArray(m_mesh.vao());
    glDrawArraysInstanced(GL_TRIANGLES, 0, m_mesh.numVertices(), m_instanceCount);
    glBindVertexArray(0);
}

void GPUMesh::destroy() {
    if (m_instanceVbo) glDeleteBuffers(1, &m_instanceVbo);
    m_instanceVbo = 0;
    m_instanceCount = 0;
    m_mesh.destroy();
}
