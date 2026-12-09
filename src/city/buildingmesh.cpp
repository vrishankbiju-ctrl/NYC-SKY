#include "buildingmesh.h"

#include <cmath>
#include "city/cityconfig.h"
#include "city/triangulate.h"

using namespace std;
using namespace glm;
using namespace CityConfig;

struct FacadeVertex {
    vec3 position;
    vec2 uv;
};

struct BuildingLook {
    float seed;
    float floorCount;
};

static float seedFromBuildingId(uint32_t buildingId) {
    uint32_t hashed = buildingId * 2654435761u;
    hashed ^= hashed >> 16;
    hashed *= 2246822519u;
    hashed ^= hashed >> 13;
    return float(hashed & 0xFFFFFFu) / float(0x1000000u);
}

static float wholeCellsAlong(float length, float cellSize) {
    float cells = round(length / cellSize);
    return cells < 1.f ? 1.f : cells;
}

static BuildingLook lookOf(const CityBox &box) {
    BuildingLook look;
    look.seed = seedFromBuildingId(box.buildingId);
    look.floorCount = box.hasWindows ? wholeCellsAlong(box.roofY, FLOOR_HEIGHT) : 0.f;
    return look;
}

static void addVertex(vector<float> &data, const FacadeVertex &vertex, vec3 normal, BuildingLook look) {
    data.insert(data.end(), {vertex.position.x, vertex.position.y, vertex.position.z,
                             normal.x, normal.y, normal.z,
                             vertex.uv.x, vertex.uv.y,
                             look.seed, look.floorCount});
}

static void addQuad(vector<float> &data, FacadeVertex a, FacadeVertex b, FacadeVertex c, FacadeVertex d,
                    vec3 normal, BuildingLook look) {
    if (dot(cross(b.position - a.position, c.position - a.position), normal) < 0.f) {
        swap(b, d);
    }
    for (const FacadeVertex &corner : {a, b, c, a, c, d}) {
        addVertex(data, corner, normal, look);
    }
}

static void addWall(vector<float> &data, vec2 from, vec2 to, float columnFrom, float columnTo,
                    float baseY, float roofY, BuildingLook look) {
    vec2 edge = to - from;
    vec3 outward = normalize(vec3(edge.y, 0.f, -edge.x));
    float floors = wholeCellsAlong(roofY - baseY, FLOOR_HEIGHT);
    addQuad(data,
            {vec3(from.x, baseY, from.y), vec2(columnFrom, 0.f)},
            {vec3(to.x, baseY, to.y), vec2(columnTo, 0.f)},
            {vec3(to.x, roofY, to.y), vec2(columnTo, floors)},
            {vec3(from.x, roofY, from.y), vec2(columnFrom, floors)},
            outward, look);
}

static void addRoofTriangle(vector<float> &data, vec2 a, vec2 b, vec2 c, float roofY, BuildingLook look) {
    const vec3 up = vec3(0.f, 1.f, 0.f);
    FacadeVertex corners[3] = {{vec3(a.x, roofY, a.y), vec2(0.f)},
                               {vec3(b.x, roofY, b.y), vec2(0.f)},
                               {vec3(c.x, roofY, c.y), vec2(0.f)}};
    vec3 faceNormal = cross(corners[1].position - corners[0].position, corners[2].position - corners[0].position);
    if (dot(faceNormal, up) < 0.f) swap(corners[1], corners[2]);
    for (const FacadeVertex &corner : corners) addVertex(data, corner, up, look);
}

void appendBox(vector<float> &data, const CityBox &box) {
    BuildingLook look = lookOf(box);
    vec2 axisU = vec2(cos(box.yaw), sin(box.yaw));
    vec2 axisV = vec2(-axisU.y, axisU.x);
    vec2 u = axisU * box.halfSize.x;
    vec2 v = axisV * box.halfSize.y;

    vec2 corners[4] = {box.center - u - v, box.center + u - v, box.center + u + v, box.center - u + v};

    for (int i = 0; i < 4; i++) {
        vec2 from = corners[i];
        vec2 to = corners[(i + 1) % 4];
        if (length(to - from) < SHORTEST_EDGE_KEPT) continue;
        addWall(data, from, to, 0.f, wholeCellsAlong(length(to - from), WINDOW_COLUMN_WIDTH), box.baseY, box.roofY, look);
    }

    addRoofTriangle(data, corners[0], corners[1], corners[2], box.roofY, look);
    addRoofTriangle(data, corners[0], corners[2], corners[3], box.roofY, look);
}

static vector<vec2> withoutDegenerateEdges(const vector<vec2> &ring) {
    vector<vec2> cleaned;
    for (vec2 point : ring) {
        if (cleaned.empty() || length(point - cleaned.back()) >= SHORTEST_EDGE_KEPT) cleaned.push_back(point);
    }
    while (cleaned.size() > 1 && length(cleaned.front() - cleaned.back()) < SHORTEST_EDGE_KEPT) cleaned.pop_back();
    return cleaned;
}

static bool isSharpCorner(const vector<vec2> &ring, size_t index) {
    size_t count = ring.size();
    vec2 incoming = normalize(ring[index] - ring[(index + count - 1) % count]);
    vec2 outgoing = normalize(ring[(index + 1) % count] - ring[index]);
    return dot(incoming, outgoing) < NEW_FACADE_CORNER_COSINE;
}

static void addWalls(vector<float> &data, const vector<vec2> &rawRing, float roofY, BuildingLook look) {
    vector<vec2> ring = withoutDegenerateEdges(rawRing);
    size_t count = ring.size();
    if (count < 3) return;

    size_t firstCorner = 0;
    for (size_t i = 0; i < count; i++) {
        if (isSharpCorner(ring, i)) {
            firstCorner = i;
            break;
        }
    }

    size_t edgesDone = 0;
    while (edgesDone < count) {
        size_t facadeStart = (firstCorner + edgesDone) % count;

        size_t facadeEdges = 0;
        float facadeLength = 0.f;
        do {
            size_t from = (facadeStart + facadeEdges) % count;
            facadeLength += length(ring[(from + 1) % count] - ring[from]);
            facadeEdges++;
        } while (edgesDone + facadeEdges < count && !isSharpCorner(ring, (facadeStart + facadeEdges) % count));

        float columns = wholeCellsAlong(facadeLength, WINDOW_COLUMN_WIDTH);
        float walked = 0.f;
        for (size_t i = 0; i < facadeEdges; i++) {
            vec2 from = ring[(facadeStart + i) % count];
            vec2 to = ring[(facadeStart + i + 1) % count];
            float columnFrom = walked / facadeLength * columns;
            walked += length(to - from);
            float columnTo = walked / facadeLength * columns;
            addWall(data, from, to, columnFrom, columnTo, 0.f, roofY, look);
        }

        edgesDone += facadeEdges;
    }
}

static float triangleArea(const vector<vec2> &triangles) {
    float total = 0.f;
    for (size_t i = 0; i + 2 < triangles.size(); i += 3) {
        vec2 ab = triangles[i + 1] - triangles[i];
        vec2 ac = triangles[i + 2] - triangles[i];
        total += abs(ab.x * ac.y - ab.y * ac.x) / 2.f;
    }
    return total;
}

static vector<vec2> roofTriangles(const vector<vec2> &outline, const vector<vector<vec2>> &holes) {
    float expectedArea = signedArea(outline);
    for (const vector<vec2> &hole : holes) expectedArea += signedArea(hole);
    float tolerance = ROOF_AREA_TOLERANCE_FRACTION * expectedArea + ROOF_AREA_TOLERANCE_SQUARE_METERS;

    vector<vec2> triangles;
    if (!triangulate(outline, holes, triangles)) return {};
    if (abs(triangleArea(triangles) - expectedArea) > tolerance) return {};
    return triangles;
}

RoofKind appendExtrusion(vector<float> &data, const Building &building, const CityBox &box) {
    float roofY = box.roofY;
    BuildingLook look = lookOf(box);

    RoofKind kind = RoofKind::Exact;
    vector<vec2> roof = roofTriangles(building.footprint, building.holes);
    if (roof.empty() && !building.holes.empty()) {
        kind = RoofKind::WithoutHoles;
        roof = roofTriangles(building.footprint, {});
    }
    if (roof.empty()) {
        appendBox(data, box);
        return RoofKind::Box;
    }

    addWalls(data, building.footprint, roofY, look);
    if (kind == RoofKind::Exact) {
        for (const vector<vec2> &hole : building.holes) addWalls(data, hole, roofY, look);
    }

    for (size_t i = 0; i + 2 < roof.size(); i += 3) {
        addRoofTriangle(data, roof[i], roof[i + 1], roof[i + 2], roofY, look);
    }
    return kind;
}
