#include "roadmesh.h"

#include <cmath>
#include <unordered_map>
#include "roads/roadconfig.h"

using namespace std;
using namespace glm;
using namespace RoadConfig;

namespace {

struct Markings {
    float halfWidth;
    float length;
    float startSetback;
    float endSetback;
    float travelLanes;
    float parkingLanes;
    float oneWay;
};

struct CrossSection {
    vec2 center;
    vec2 leftward;
    float along;
};

struct Intersection {
    vec2 position;
    float widestRoad = 0.f;
    float secondWidestRoad = 0.f;
    int numRoads = 0;
};

using IntersectionMap = unordered_map<int64_t, Intersection>;

int64_t intersectionKey(vec2 point) {
    int64_t column = llround(point.x / INTERSECTION_SNAP);
    int64_t row = llround(point.y / INTERSECTION_SNAP);
    return column * 1000003 + row;
}

void addRoadEnd(IntersectionMap &intersections, vec2 point, float width) {
    Intersection &intersection = intersections[intersectionKey(point)];
    intersection.position = point;
    intersection.numRoads++;
    if (width > intersection.widestRoad) {
        intersection.secondWidestRoad = intersection.widestRoad;
        intersection.widestRoad = width;
    } else if (width > intersection.secondWidestRoad) {
        intersection.secondWidestRoad = width;
    }
}

IntersectionMap findIntersections(const vector<Road> &roads) {
    IntersectionMap intersections;
    for (const Road &road : roads) {
        addRoadEnd(intersections, road.path.front(), road.width);
        addRoadEnd(intersections, road.path.back(), road.width);
    }
    return intersections;
}

float setbackAt(const IntersectionMap &intersections, vec2 roadEnd, float roadWidth) {
    const Intersection &intersection = intersections.at(intersectionKey(roadEnd));
    bool isCrossing = intersection.numRoads >= 3;
    if (!isCrossing) return 0.f;

    bool isWidest = roadWidth >= intersection.widestRoad;
    float crossingWidth = isWidest ? intersection.secondWidestRoad : intersection.widestRoad;
    return crossingWidth / 2.f + CROSSWALK_GAP;
}

void addVertex(vector<float> &data, vec3 position, vec2 acrossAlong, const Markings &markings) {
    data.insert(data.end(), {position.x, position.y, position.z, acrossAlong.x, acrossAlong.y,
                             markings.halfWidth, markings.length, markings.startSetback, markings.endSetback,
                             markings.travelLanes, markings.parkingLanes, markings.oneWay});
}

vec2 leftOf(vec2 direction) {
    return vec2(direction.y, -direction.x);
}

vector<CrossSection> crossSectionsAlong(const vector<vec2> &path) {
    vector<CrossSection> sections;
    float along = 0.f;

    for (size_t i = 0; i + 1 < path.size(); i++) {
        vec2 from = path[i];
        vec2 to = path[i + 1];
        float segmentLength = length(to - from);
        vec2 direction = (to - from) / segmentLength;

        vec2 leftward = leftOf(direction);
        if (i > 0) {
            vec2 previousDirection = normalize(from - path[i - 1]);
            vec2 bisector = leftOf(previousDirection) + leftward;
            if (length(bisector) > 0.5f) leftward = normalize(bisector);
        }

        int numSteps = std::max(1, int(ceil(segmentLength / MAX_STEP_LENGTH)));
        for (int step = 0; step < numSteps; step++) {
            float t = float(step) / numSteps;
            sections.push_back({mix(from, to, t), step == 0 ? leftward : leftOf(direction), along + segmentLength * t});
        }
        along += segmentLength;

        bool isLastSegment = i + 2 == path.size();
        if (isLastSegment) sections.push_back({to, leftOf(direction), along});
    }
    return sections;
}

void addRibbon(vector<float> &data, const Road &road, const IntersectionMap &intersections,
               const GroundHeight &groundHeight) {
    vector<CrossSection> sections = crossSectionsAlong(road.path);

    Markings markings;
    markings.halfWidth = road.width / 2.f;
    markings.length = sections.back().along;
    markings.startSetback = setbackAt(intersections, road.path.front(), road.width);
    markings.endSetback = setbackAt(intersections, road.path.back(), road.width);
    markings.travelLanes = road.travelLanes;
    markings.parkingLanes = road.parkingLanes;
    markings.oneWay = road.oneWay ? 1.f : 0.f;

    auto edgeOf = [&](const CrossSection &section, float side) {
        vec2 point = section.center + section.leftward * (side * markings.halfWidth);
        return vec3(point.x, groundHeight(point.x, point.y) + SURFACE_LIFT, point.y);
    };

    for (size_t i = 0; i + 1 < sections.size(); i++) {
        const CrossSection &near = sections[i];
        const CrossSection &far = sections[i + 1];
        vec2 nearLeftUv = vec2(markings.halfWidth, near.along);
        vec2 nearRightUv = vec2(-markings.halfWidth, near.along);
        vec2 farLeftUv = vec2(markings.halfWidth, far.along);
        vec2 farRightUv = vec2(-markings.halfWidth, far.along);

        addVertex(data, edgeOf(near, 1.f), nearLeftUv, markings);
        addVertex(data, edgeOf(far, -1.f), farRightUv, markings);
        addVertex(data, edgeOf(far, 1.f), farLeftUv, markings);

        addVertex(data, edgeOf(near, 1.f), nearLeftUv, markings);
        addVertex(data, edgeOf(near, -1.f), nearRightUv, markings);
        addVertex(data, edgeOf(far, -1.f), farRightUv, markings);
    }
}

void addIntersectionPatch(vector<float> &data, const Intersection &intersection, const GroundHeight &groundHeight) {
    float radius = intersection.widestRoad / 2.f;
    Markings noMarkings = {radius, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f};

    auto surfaceAt = [&](vec2 point) {
        return vec3(point.x, groundHeight(point.x, point.y) + SURFACE_LIFT, point.y);
    };
    auto rimPoint = [&](int side) {
        float angle = 2.f * float(M_PI) * side / INTERSECTION_PATCH_SIDES;
        return intersection.position + radius * vec2(cos(angle), sin(angle));
    };

    for (int side = 0; side < INTERSECTION_PATCH_SIDES; side++) {
        addVertex(data, surfaceAt(intersection.position), vec2(0.f), noMarkings);
        addVertex(data, surfaceAt(rimPoint(side + 1)), vec2(0.f), noMarkings);
        addVertex(data, surfaceAt(rimPoint(side)), vec2(0.f), noMarkings);
    }
}

}

void appendRoads(vector<float> &data, const vector<Road> &roads, const GroundHeight &groundHeight) {
    IntersectionMap intersections = findIntersections(roads);

    for (const Road &road : roads) {
        addRibbon(data, road, intersections, groundHeight);
    }
    for (const auto &[key, intersection] : intersections) {
        addIntersectionPatch(data, intersection, groundHeight);
    }
}
