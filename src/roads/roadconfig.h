#pragma once

#include <vector>

namespace RoadConfig {

// meters; a road surface gets a new cross-section at least this often so it follows the ground
inline constexpr float MAX_STEP_LENGTH = 12.f;

// meters the road surface sits above the ground
inline constexpr float SURFACE_LIFT = 0.12f;

// meters; road ends closer together than this count as the same intersection
inline constexpr float INTERSECTION_SNAP = 0.5f;

// meters from the crossing road's curb to where the crosswalk starts
inline constexpr float CROSSWALK_GAP = 0.6f;

// triangles in the round patch that fills each intersection
inline constexpr int INTERSECTION_PATCH_SIDES = 12;

// floats per attribute: position, (across, along), (half width, length, start setback,
// end setback), (travel lanes, parking lanes, one way)
inline const std::vector<int> VERTEX_LAYOUT = {3, 2, 4, 3};
inline constexpr int FLOATS_PER_VERTEX = 12;

}
