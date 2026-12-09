#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "city/citybox.h"
#include "city/citydata.h"
#include "city/rooftop.h"
#include "utils/mesh.h"

class City
{
public:
    bool load(const std::string &path);
    void draw(bool exactOutlines, bool rooftopDetail = true) const;
    void destroy();

    const std::vector<Building> &buildings() const { return m_buildings; }
    const std::vector<CityBox> &boxes() const { return m_boxes; }
    const std::vector<Beacon> &beacons() const { return m_beacons; }

private:
    std::vector<Building> m_buildings;
    std::vector<CityBox> m_boxes;
    Mesh m_boxMesh;
    Mesh m_outlineMesh;
    Mesh m_rooftopMesh;
    std::vector<Beacon> m_beacons;
};
