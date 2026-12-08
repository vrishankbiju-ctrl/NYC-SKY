#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <glm/glm.hpp>

// One stretch of street between two intersections.
struct Road {
    uint32_t roadId = 0;
    // the city's roadway type: 1 street, 2 highway, 9 ramp, 10 alley, 13 U-turn
    int kind = 0;
    // 0 when the city does not list them
    int travelLanes = 0;
    int parkingLanes = 0;
    bool oneWay = false;
    // curb to curb, meters
    float width = 0.f;
    // centerline in (x, z), meters; its first and last points are where it meets other roads
    std::vector<glm::vec2> path;
};

namespace RoadData {

bool load(const std::string &path, std::vector<Road> &roads);

}
