#include "citybox.h"

#include <cmath>
#include <limits>
#include "city/cityconfig.h"

using namespace std;
using namespace glm;
using namespace CityConfig;

CityBox fitBox(const Building &building) {
    const vector<vec2> &ring = building.footprint;

    CityBox best;
    float bestArea = numeric_limits<float>::max();

    for (size_t i = 0; i < ring.size(); i++) {
        vec2 edge = ring[(i + 1) % ring.size()] - ring[i];
        if (length(edge) < SHORTEST_EDGE_KEPT) continue;
        vec2 axisU = normalize(edge);
        vec2 axisV = vec2(-axisU.y, axisU.x);

        vec2 lo = vec2(numeric_limits<float>::max());
        vec2 hi = vec2(numeric_limits<float>::lowest());
        for (vec2 point : ring) {
            vec2 local = vec2(dot(point, axisU), dot(point, axisV));
            lo = min(lo, local);
            hi = max(hi, local);
        }

        vec2 size = hi - lo;
        float area = size.x * size.y;
        if (area < bestArea) {
            bestArea = area;
            vec2 mid = (lo + hi) / 2.f;
            best.center = mid.x * axisU + mid.y * axisV;
            best.halfSize = size / 2.f;
            best.yaw = atan2(axisU.y, axisU.x);
        }
    }

    best.buildingId = building.buildingId;
    best.roofY = building.groundElevation + building.roofHeight;
    return best;
}
