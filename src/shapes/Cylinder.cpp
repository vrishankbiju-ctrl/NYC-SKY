#include "Cylinder.h"

using namespace glm;

void Cylinder::makeSideSlice(float currentTheta, float nextTheta) {
    float dh = 1.f / float(m_param1);
    vec3 leftNormal = vec3(cos(currentTheta), 0.f, sin(currentTheta));
    vec3 rightNormal = vec3(cos(nextTheta), 0.f, sin(nextTheta));

    for (int i = 0; i < m_param1; i++) {
        float yTop = 0.5f - i * dh;
        float yBottom = 0.5f - (i + 1) * dh;

        vec3 topLeft = vec3(m_radius * leftNormal.x, yTop, m_radius * leftNormal.z);
        vec3 topRight = vec3(m_radius * rightNormal.x, yTop, m_radius * rightNormal.z);
        vec3 bottomLeft = vec3(m_radius * leftNormal.x, yBottom, m_radius * leftNormal.z);
        vec3 bottomRight = vec3(m_radius * rightNormal.x, yBottom, m_radius * rightNormal.z);

        insertVec3(m_vertexData, topLeft);
        insertVec3(m_vertexData, leftNormal);
        insertVec3(m_vertexData, topRight);
        insertVec3(m_vertexData, rightNormal);
        insertVec3(m_vertexData, bottomRight);
        insertVec3(m_vertexData, rightNormal);

        insertVec3(m_vertexData, topLeft);
        insertVec3(m_vertexData, leftNormal);
        insertVec3(m_vertexData, bottomRight);
        insertVec3(m_vertexData, rightNormal);
        insertVec3(m_vertexData, bottomLeft);
        insertVec3(m_vertexData, leftNormal);
    }
}

void Cylinder::makeWedge(float currentTheta, float nextTheta) {
    makeCapSlice(currentTheta, nextTheta, true);
    makeCapSlice(currentTheta, nextTheta, false);
    makeSideSlice(currentTheta, nextTheta);
}

void Cylinder::setVertexData() {
    float dTheta = radians(360.f / m_param2);

    for (int i = 0; i < m_param2; i++) {
        makeWedge(i * dTheta, (i + 1) * dTheta);
    }
}
