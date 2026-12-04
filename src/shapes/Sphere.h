#pragma once

#include "Shape.h"

class Sphere : public Shape
{
private:
    void setVertexData() override;
    int minParam1() const override { return 2; }

    void makeTile(glm::vec3 topLeft,
                  glm::vec3 topRight,
                  glm::vec3 bottomLeft,
                  glm::vec3 bottomRight);
    void makeWedge(float currTheta, float nextTheta);
    void makeSphere();
};
