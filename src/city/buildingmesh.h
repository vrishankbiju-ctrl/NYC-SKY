#pragma once

#include <vector>
#include "city/citybox.h"
#include "city/citydata.h"


enum class RoofKind { Exact, WithoutHoles, Box };

void appendBox(std::vector<float> &data, const CityBox &box);

RoofKind appendExtrusion(std::vector<float> &data, const Building &building, const CityBox &box);
