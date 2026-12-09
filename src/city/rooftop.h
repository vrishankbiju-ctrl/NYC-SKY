#pragma once

#include <vector>
#include <glm/glm.hpp>
#include "city/citybox.h"
#include "city/citydata.h"

struct Beacon {
    glm::vec3 position;
    float phase;
};

void appendRooftop(std::vector<float> &data, std::vector<Beacon> &beacons,
                   const Building &building, const CityBox &box);
