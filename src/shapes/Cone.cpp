#include "Cone.h"

using namespace glm;

void Cone::makeSlopeTile(vec3 topLeft,
                         vec3 topRight,
                         vec3 bottomLeft,
                         vec3 bottomRight) {
    vec3 bottomLeftNormal = calcNorm(bottomLeft);
    vec3 bottomRightNormal = calcNorm(bottomRight);

    vec3 topLeftNormal;
    vec3 topRightNormal;

    if (topLeft.y + 1e-6 >=  0.5f) { // shape cpp said "Conical top x^2 + z^2 = ((0.5 - y) / 2)^2, valid if -0.5 <= y <= 0.5"
        // so 0.5 is the top lowk
        topLeftNormal = normalize(bottomLeftNormal + bottomRightNormal);
        topRightNormal = topLeftNormal;
    } else {
        topLeftNormal = calcNorm(topLeft);
        topRightNormal = calcNorm(topRight);
    }

    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, topLeftNormal);
    insertVec3(m_vertexData, topRight);
    insertVec3(m_vertexData, topRightNormal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, bottomRightNormal);

    insertVec3(m_vertexData, topLeft);
    insertVec3(m_vertexData, topLeftNormal);
    insertVec3(m_vertexData, bottomRight);
    insertVec3(m_vertexData, bottomRightNormal);
    insertVec3(m_vertexData, bottomLeft);
    insertVec3(m_vertexData, bottomLeftNormal);
}

vec3 Cone::calcNorm(vec3 pt) {
    float xNorm = 2.f * pt.x;
    float yNorm = -(1.f / 4.f) * (2.f * pt.y - 1.f);
    float zNorm = 2.f * pt.z;
    return normalize(vec3(xNorm, yNorm, zNorm));
}

void Cone::makeSlopeSlice(float currentTheta, float nextTheta){
    float dh = 1.f / float(m_param1);

    for (int i = 0; i < m_param1; i++) {
        float topDrop = i * dh;
        float bottomDrop = (i + 1) * dh;
        float yTop = 0.5f - topDrop;
        float yBottom = 0.5f - bottomDrop;
        float radiusTop = m_radius * topDrop;
        float radiusBottom = m_radius * bottomDrop;

        vec3 topLeft = vec3(radiusTop * cos(currentTheta), yTop, radiusTop * sin(currentTheta));
        vec3 topRight = vec3(radiusTop * cos(nextTheta), yTop, radiusTop * sin(nextTheta));
        vec3 bottomLeft = vec3(radiusBottom * cos(currentTheta), yBottom, radiusBottom * sin(currentTheta));
        vec3 bottomRight = vec3(radiusBottom * cos(nextTheta), yBottom, radiusBottom * sin(nextTheta));
        makeSlopeTile(topLeft, topRight, bottomLeft, bottomRight);
    }
}

void Cone::makeWedge(float currentTheta, float nextTheta) {
    makeCapSlice(currentTheta, nextTheta, false);
    makeSlopeSlice(currentTheta, nextTheta);
}

void Cone::setVertexData() {
    float dTheta = radians(360.f / m_param2);

    for (int i = 0; i < m_param2; i++) {
        makeWedge(i * dTheta, (i + 1) * dTheta);
    }
}
