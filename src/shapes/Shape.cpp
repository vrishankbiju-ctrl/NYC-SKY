#include "Shape.h"

#include <algorithm>

using namespace glm;

void Shape::updateParams(int param1, int param2) {
    m_vertexData.clear();
    m_param1 = std::max(param1, minParam1());
    m_param2 = std::max(param2, minParam2());
    setVertexData();
}

void Shape::insertVec3(std::vector<float> &data, vec3 v) {
    data.push_back(v.x);
    data.push_back(v.y);
    data.push_back(v.z);
}

// make wedge/flat cap ts used by cone and cylinder y = +-0.5
void Shape::makeCapSlice(float currentTheta, float nextTheta, bool top) {
    float y = top ? 0.5f : -0.5f;
    vec3 normal = vec3(0.f, top ? 1.f : -1.f, 0.f);

    if (top) std::swap(currentTheta, nextTheta);

    float dr = m_radius / float(m_param1);

    for (int i = 0; i < m_param1; i++) {
        float innerR = i * dr;
        float outerR = (i + 1) * dr;

        vec3 innerLeft = vec3(innerR * cos(currentTheta), y, innerR * sin(currentTheta));
        vec3 innerRight = vec3(innerR * cos(nextTheta), y, innerR * sin(nextTheta));
        vec3 outerLeft = vec3(outerR * cos(currentTheta), y, outerR * sin(currentTheta));
        vec3 outerRight = vec3(outerR * cos(nextTheta), y, outerR * sin(nextTheta));

        insertVec3(m_vertexData, innerLeft);
        insertVec3(m_vertexData, normal);
        insertVec3(m_vertexData, outerLeft);
        insertVec3(m_vertexData, normal);
        insertVec3(m_vertexData, outerRight);
        insertVec3(m_vertexData, normal);

        insertVec3(m_vertexData, innerLeft);
        insertVec3(m_vertexData, normal);
        insertVec3(m_vertexData, outerRight);
        insertVec3(m_vertexData, normal);
        insertVec3(m_vertexData, innerRight);
        insertVec3(m_vertexData, normal);
    }
}
