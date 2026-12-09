#pragma once

#include <vector>
#include "camera/camera.h"
#include "city/rooftop.h"
#include "utils/mesh.h"
#include "utils/shader.h"

class BeaconLights
{
public:
    void init(const std::vector<Beacon> &beacons);
    // `viewportHeight` is in pixels of the render target.
    void draw(const Camera &camera, float timeSeconds, float viewportHeight) const;
    void destroy();

private:
    Mesh m_points;
    Shader m_shader;
};
