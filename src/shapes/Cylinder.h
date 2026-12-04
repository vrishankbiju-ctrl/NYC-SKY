#pragma once

#include "Shape.h"

class Cylinder : public Shape
{
private:
    void setVertexData() override;
    void makeSideSlice(float currentTheta, float nextTheta);
    void makeWedge(float currentTheta, float nextTheta);
};
