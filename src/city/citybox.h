#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include "city/citydata.h"

struct CityBox {
    uint32_t buildingId = 0;
    glm::vec2 center = glm::vec2(0.f);
    glm::vec2 halfSize = glm::vec2(0.f);
    // rotation about the y axis in radians: halfSize.x runs along (cos yaw, sin yaw) in (x, z)
    float yaw = 0.f;
    // world y of the roof in meters: ground elevation + roof height
    float roofY = 0.f;
    // world y where the walls start: 0 for a building, the roof below for something standing on it
    float baseY = 0.f;
    // false for plain surfaces such as rooftop machinery
    bool hasWindows = true;
};

// Tightest upright box around the building's outline.
CityBox fitBox(const Building &building);
