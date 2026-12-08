#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "city/citydata.h"
#include "utils/mesh.h"

struct CityBox {
    uint32_t buildingId = 0;
    glm::vec2 center = glm::vec2(0.f);
    glm::vec2 halfSize = glm::vec2(0.f);
    // rotation about the y axis in radians: halfSize.x runs along (cos yaw, sin yaw) in (x, z)
    float yaw = 0.f;
    // world y of the roof in meters: ground elevation + roof height
    float roofY = 0.f;
};

class City
{
public:
    bool load(const std::string &path);
    void draw(bool exactOutlines) const;
    void destroy();

    const std::vector<Building> &buildings() const { return m_buildings; }
    const std::vector<CityBox> &boxes() const { return m_boxes; }

private:
    std::vector<Building> m_buildings;
    std::vector<CityBox> m_boxes;
    Mesh m_boxMesh;
    Mesh m_outlineMesh;
};
