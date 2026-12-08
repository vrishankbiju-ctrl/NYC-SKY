#pragma once

#include <string>
#include <vector>
#include "camera/camera.h"
#include "roads/roaddata.h"
#include "roads/roadmesh.h"
#include "utils/mesh.h"
#include "utils/shader.h"

class Roads
{
public:
    bool load(const std::string &path, const GroundHeight &groundHeight);
    // snowCover runs from 0 (bare asphalt) to 1 (fully covered)
    void draw(const Camera &camera, float snowCover) const;
    void destroy();

    const std::vector<Road> &roads() const { return m_roads; }

private:
    std::vector<Road> m_roads;
    Mesh m_mesh;
    Shader m_shader;
};
