#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <glm/glm.hpp>

struct Building {
    uint32_t buildingId = 0;
    int borough = 0;
    float roofHeight = 0.f;
    float groundElevation = 0.f;

    std::vector<glm::vec2> footprint;
    std::vector<std::vector<glm::vec2>> holes;
};

namespace CityData {

constexpr uint32_t EMPIRE_STATE_BUILDING_ID = 1015862;

bool load(const std::string &path, std::vector<Building> &buildings);

}
