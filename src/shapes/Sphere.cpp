#include "Sphere.h"

using namespace glm;

void Sphere::makeTile(glm::vec3 topLeft,
                      glm::vec3 topRight,
                      glm::vec3 bottomLeft,
                      glm::vec3 bottomRight) {
    vec3 topLeftNormal = normalize(topLeft);
    vec3 topRightNormal = normalize(topRight);
    vec3 bottomLeftNormal = normalize(bottomLeft);
    vec3 bottomRightNormal = normalize(bottomRight);

    // upper left triangle
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, topLeftNormal);
    insertVec3(m_vertexData, bottomLeft);
    insertVec3(m_vertexData, bottomLeftNormal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, bottomRightNormal);

    // lower right triangle
    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, topLeftNormal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, bottomRightNormal);
    insertVec3(m_vertexData, topRight);
    insertVec3(m_vertexData, topRightNormal);
}

void Sphere::makeWedge(float currentTheta, float nextTheta) {
    float phiStep = radians(180.f / m_param1);

    for (int i = 0; i < m_param1; i++) {
        float phiTop = i * phiStep;
        float phiBottom = (i + 1) * phiStep;

        vec3 topLeft = vec3(m_radius * sin(phiTop) * cos(currentTheta),
                            m_radius * cos(phiTop),
                            -m_radius * sin(phiTop) * sin(currentTheta)); // phiTop, currentTheta

        vec3 topRight = vec3(m_radius * sin(phiTop) * cos(nextTheta),
                             m_radius * cos(phiTop),
                             -m_radius * sin(phiTop) * sin(nextTheta)); // phiTop, nextTheta

        vec3 bottomLeft = vec3(m_radius * sin(phiBottom) * cos(currentTheta),
                               m_radius * cos(phiBottom),
                               -m_radius * sin(phiBottom) * sin(currentTheta)); // phiBottom, currentTheta

        vec3 bottomRight = vec3(m_radius * sin(phiBottom) * cos(nextTheta),
                                m_radius * cos(phiBottom),
                                -m_radius * sin(phiBottom) * sin(nextTheta)); // phiBottom, nextTheta

        makeTile(topLeft, topRight, bottomLeft, bottomRight);
    }
}

void Sphere::makeSphere() {
    float dTheta = radians(360.f / m_param2);

    for (int i = 0; i < m_param2; i++)
        makeWedge(i * dTheta, (i + 1) * dTheta);
}

void Sphere::setVertexData() {
    makeSphere();
}
