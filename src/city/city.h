#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "city/citybox.h"
#include "city/citydata.h"
#include "utils/mesh.h"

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
