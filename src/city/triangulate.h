#pragma once

#include <vector>
#include <glm/glm.hpp>

// Cuts a building's flat roof into triangles.
//   outline:   outer edge seen from above, corners as (x, z) in meters, in order, not closed
//   holes:     courtyards inside the outline, one corner list each
//   triangles: output, corners appended three per triangle, covering outline minus holes
// Returns false and appends nothing if the shape is too broken to cut.
bool triangulate(const std::vector<glm::vec2> &outline,
                 const std::vector<std::vector<glm::vec2>> &holes,
                 std::vector<glm::vec2> &triangles);

// Area of a closed corner loop in square meters: positive for outlines, negative for holes.
float signedArea(const std::vector<glm::vec2> &ring);
