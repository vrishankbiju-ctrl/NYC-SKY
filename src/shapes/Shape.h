#pragma once

#include <vector>
#include <glm/glm.hpp>

//base for all prims
class Shape
{
public:
    virtual ~Shape() = default;

    void updateParams(int param1, int param2);
    const std::vector<float> &generateShape() const { return m_vertexData; }

protected:
    virtual void setVertexData() = 0;
    virtual int minParam1() const { return 1; }
    virtual int minParam2() const { return 3; }

    void insertVec3(std::vector<float> &data, glm::vec3 v);
    void makeCapSlice(float currentTheta, float nextTheta, bool top);

    std::vector<float> m_vertexData;
    int m_param1 = 1;
    int m_param2 = 3;
    float m_radius = 0.5f;
};
