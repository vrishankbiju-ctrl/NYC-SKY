#pragma once

#include "Shape.h"

class Cone : public Shape
{
private:
    void setVertexData() override;
    void makeSlopeTile(glm::vec3 topLeft,
                       glm::vec3 topRight,
                       glm::vec3 bottomLeft,
                       glm::vec3 bottomRight);
    glm::vec3 calcNorm(glm::vec3 pt);
    void makeSlopeSlice(float currentTheta, float nextTheta);
    void makeWedge(float currentTheta, float nextTheta);
};
