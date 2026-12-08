#pragma once

#include <functional>
#include <vector>
#include "roads/roaddata.h"

// World y of the ground at (x, z).
using GroundHeight = std::function<float(float, float)>;

void appendRoads(std::vector<float> &data, const std::vector<Road> &roads, const GroundHeight &groundHeight);
