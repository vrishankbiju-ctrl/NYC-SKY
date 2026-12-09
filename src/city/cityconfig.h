#pragma once

#include <vector>

namespace CityConfig {

// meters; edges shorter than this are dropped
inline constexpr float SHORTEST_EDGE_KEPT = 1e-4f;

// a triangulated roof must match the outline's area within this fraction plus this many square meters
inline constexpr float ROOF_AREA_TOLERANCE_FRACTION = 0.01f;
inline constexpr float ROOF_AREA_TOLERANCE_SQUARE_METERS = 0.5f;

// meters between window columns and between floors
inline constexpr float WINDOW_COLUMN_WIDTH = 3.f;
inline constexpr float FLOOR_HEIGHT = 3.6f;

// cos(30 degrees): a tighter turn than this starts a new facade
inline constexpr float NEW_FACADE_CORNER_COSINE = 0.866f;

// floats per attribute: position, normal, facade uv, (seed, floor count)
inline const std::vector<int> FLOATS_PER_ATTRIBUTE = {3, 3, 2, 2};
inline constexpr int FLOATS_PER_VERTEX = 10;

}

namespace RooftopConfig {

// meters above the ground; shorter buildings get no rooftop detail
inline constexpr float MIN_HEIGHT_FOR_ROOFTOP_DETAIL = 14.f;
// meters; half of the narrower side of the roof must be at least this
inline constexpr float NARROWEST_ROOF_HALF_WIDTH = 4.f;

// towers get stepped-back tiers, a mast and warning lights from these heights up, meters
inline constexpr float MIN_HEIGHT_FOR_TIERS = 90.f;
inline constexpr float MIN_HEIGHT_FOR_THIRD_TIER = 180.f;
inline constexpr float MIN_HEIGHT_FOR_MAST = 140.f;
inline constexpr float MIN_HEIGHT_FOR_WARNING_LIGHT = 150.f;

// each tier is this fraction of the width of the one below, and this fraction of the building's height
inline constexpr float TIER_NARROWEST_WIDTH_SHARE = 0.62f;
inline constexpr float TIER_WIDEST_WIDTH_SHARE = 0.82f;
inline constexpr float TIER_SHORTEST_HEIGHT_SHARE = 0.03f;
inline constexpr float TIER_TALLEST_HEIGHT_SHARE = 0.07f;

inline constexpr float MAST_CHANCE = 0.65f;
// a mast is this fraction of the building's height, and this wide from its middle to a side, meters
inline constexpr float MAST_SHORTEST_HEIGHT_SHARE = 0.07f;
inline constexpr float MAST_TALLEST_HEIGHT_SHARE = 0.16f;
inline constexpr float MAST_HALF_WIDTH = 0.5f;
// share of tall buildings without a mast that still get a warning light on the roof
inline constexpr float ROOF_WARNING_LIGHT_CHANCE = 0.35f;
// meters a warning light floats above the surface it sits on
inline constexpr float WARNING_LIGHT_LIFT = 1.5f;

}
