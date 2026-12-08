#pragma once

#include <vector>

namespace CityConfig {

// meters; edges shorter than this are dropped
inline constexpr float MIN_EDGE_LENGTH = 1e-4f;

// a triangulated roof must match the outline's area within this fraction plus this many square meters
inline constexpr float ROOF_AREA_RELATIVE_TOLERANCE = 0.01f;
inline constexpr float ROOF_AREA_ABSOLUTE_TOLERANCE = 0.5f;

// meters between window columns and between floors
inline constexpr float WINDOW_SPACING = 3.f;
inline constexpr float FLOOR_HEIGHT = 3.6f;

// cos(30 degrees): a tighter turn than this starts a new facade
inline constexpr float SHARP_CORNER_COSINE = 0.866f;

// floats per attribute: position, normal, facade uv, (seed, floor count)
inline const std::vector<int> VERTEX_LAYOUT = {3, 3, 2, 2};
inline constexpr int FLOATS_PER_VERTEX = 10;

}
