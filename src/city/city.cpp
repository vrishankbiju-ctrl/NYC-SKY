#include "city.h"

#include <cmath>
#include <iostream>
#include <limits>
#include "city/triangulate.h"

using namespace std;
using namespace glm;

static const float MIN_EDGE_LENGTH = 1e-4f;
static const float ROOF_AREA_RELATIVE_TOLERANCE = 0.01f;
static const float ROOF_AREA_ABSOLUTE_TOLERANCE = 0.5f;

static CityBox fitBox(const Building &building) {
    const vector<vec2> &ring = building.footprint;

    CityBox best;
    float bestArea = numeric_limits<float>::max();

    for (size_t i = 0; i < ring.size(); i++) {
        vec2 edge = ring[(i + 1) % ring.size()] - ring[i];
        if (length(edge) < MIN_EDGE_LENGTH) continue;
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

static void addVertex(vector<float> &data, vec3 position, vec3 normal) {
    data.insert(data.end(), {position.x, position.y, position.z, normal.x, normal.y, normal.z});
}

static void addQuad(vector<float> &data, vec3 a, vec3 b, vec3 c, vec3 d, vec3 normal) {
    if (dot(cross(b - a, c - a), normal) < 0.f) {
        swap(b, d);
    }
    for (vec3 corner : {a, b, c, a, c, d}) {
        addVertex(data, corner, normal);
    }
}

static void addBox(vector<float> &data, const CityBox &box) {
    vec2 axisU = vec2(cos(box.yaw), sin(box.yaw));
    vec2 axisV = vec2(-axisU.y, axisU.x);
    vec2 u = axisU * box.halfSize.x;
    vec2 v = axisV * box.halfSize.y;

    vec2 corners[4] = {box.center - u - v, box.center + u - v, box.center + u + v, box.center - u + v};
    vec2 outward[4] = {-axisV, axisU, axisV, -axisU};

    for (int i = 0; i < 4; i++) {
        vec2 from = corners[i];
        vec2 to = corners[(i + 1) % 4];
        addQuad(data,
                vec3(from.x, 0.f, from.y), vec3(to.x, 0.f, to.y),
                vec3(to.x, box.roofY, to.y), vec3(from.x, box.roofY, from.y),
                vec3(outward[i].x, 0.f, outward[i].y));
    }

    addQuad(data,
            vec3(corners[0].x, box.roofY, corners[0].y), vec3(corners[1].x, box.roofY, corners[1].y),
            vec3(corners[2].x, box.roofY, corners[2].y), vec3(corners[3].x, box.roofY, corners[3].y),
            vec3(0.f, 1.f, 0.f));
}

static void addWalls(vector<float> &data, const vector<vec2> &ring, float roofY) {
    for (size_t i = 0; i < ring.size(); i++) {
        vec2 from = ring[i];
        vec2 to = ring[(i + 1) % ring.size()];
        vec2 edge = to - from;
        if (length(edge) < MIN_EDGE_LENGTH) continue;

        vec3 normal = normalize(vec3(edge.y, 0.f, -edge.x));
        addQuad(data,
                vec3(from.x, 0.f, from.y), vec3(to.x, 0.f, to.y),
                vec3(to.x, roofY, to.y), vec3(from.x, roofY, from.y),
                normal);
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
    float tolerance = ROOF_AREA_RELATIVE_TOLERANCE * expectedArea + ROOF_AREA_ABSOLUTE_TOLERANCE;

    vector<vec2> triangles;
    if (!triangulate(outline, holes, triangles)) return {};
    if (abs(triangleArea(triangles) - expectedArea) > tolerance) return {};
    return triangles;
}

enum class RoofKind { Exact, WithoutHoles, Box };

static RoofKind addExtrusion(vector<float> &data, const Building &building, const CityBox &box) {
    float roofY = box.roofY;

    RoofKind kind = RoofKind::Exact;
    vector<vec2> roof = roofTriangles(building.footprint, building.holes);
    if (roof.empty() && !building.holes.empty()) {
        kind = RoofKind::WithoutHoles;
        roof = roofTriangles(building.footprint, {});
    }
    if (roof.empty()) {
        addBox(data, box);
        return RoofKind::Box;
    }

    addWalls(data, building.footprint, roofY);
    if (kind == RoofKind::Exact) {
        for (const vector<vec2> &hole : building.holes) addWalls(data, hole, roofY);
    }

    const vec3 up = vec3(0.f, 1.f, 0.f);
    for (size_t i = 0; i + 2 < roof.size(); i += 3) {
        vec3 a = vec3(roof[i].x, roofY, roof[i].y);
        vec3 b = vec3(roof[i + 1].x, roofY, roof[i + 1].y);
        vec3 c = vec3(roof[i + 2].x, roofY, roof[i + 2].y);
        if (dot(cross(b - a, c - a), up) < 0.f) swap(b, c);
        for (vec3 corner : {a, b, c}) addVertex(data, corner, up);
    }
    return kind;
}

bool City::load(const string &path) {
    m_boxes.clear();
    if (!CityData::load(path, m_buildings)) return false;

    m_boxes.reserve(m_buildings.size());
    for (const Building &building : m_buildings) {
        m_boxes.push_back(fitBox(building));
    }

    {
        const int facesPerBox = 5;
        const int verticesPerFace = 6;
        const int floatsPerVertex = 6;
        vector<float> data;
        data.reserve(m_boxes.size() * facesPerBox * verticesPerFace * floatsPerVertex);
        for (const CityBox &box : m_boxes) addBox(data, box);
        m_boxMesh.setData(data);
    }

    {
        vector<float> data;
        int withoutHoles = 0;
        int asBox = 0;
        for (size_t i = 0; i < m_buildings.size(); i++) {
            RoofKind kind = addExtrusion(data, m_buildings[i], m_boxes[i]);
            if (kind == RoofKind::WithoutHoles) withoutHoles++;
            if (kind == RoofKind::Box) asBox++;
        }
        m_outlineMesh.setData(data);

        cout << "City: " << m_buildings.size() << " buildings, " << m_outlineMesh.numVertices() / 3
             << " triangles. Fallbacks: " << withoutHoles << " without courtyards, " << asBox
             << " as boxes." << endl;
    }
    return true;
}

void City::draw(bool exactOutlines) const {
    if (exactOutlines) {
        m_outlineMesh.draw();
    } else {
        m_boxMesh.draw();
    }
}

void City::destroy() {
    m_boxMesh.destroy();
    m_outlineMesh.destroy();
}
