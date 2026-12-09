#include "rooftop.h"

#include <cmath>
#include <random>
#include "city/buildingmesh.h"
#include "city/cityconfig.h"

using namespace std;
using namespace glm;
using namespace CityConfig;
using namespace RooftopConfig;

struct RoofBuilder {
    vector<float> &data;
    const Building &building;
    mt19937 generator;

    float random() { return uniform_real_distribution<float>(0.f, 1.f)(generator); }
    float random(float low, float high) { return mix(low, high, random()); }
};

static vec2 pointOn(const CityBox &box, float alongWidth, float alongDepth) {
    vec2 widthAxis = vec2(cos(box.yaw), sin(box.yaw));
    vec2 depthAxis = vec2(-widthAxis.y, widthAxis.x);
    return box.center + widthAxis * (alongWidth * box.halfSize.x) + depthAxis * (alongDepth * box.halfSize.y);
}

static bool insideRing(const vector<vec2> &ring, vec2 point) {
    bool inside = false;
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
        vec2 a = ring[i];
        vec2 b = ring[j];
        bool crosses = (a.y > point.y) != (b.y > point.y);
        if (crosses && point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x) inside = !inside;
    }
    return inside;
}

static bool onRoof(const Building &building, vec2 point) {
    if (!insideRing(building.footprint, point)) return false;
    for (const vector<vec2> &hole : building.holes) {
        if (insideRing(hole, point)) return false;
    }
    return true;
}

static bool fitsOnRoof(const Building &building, const CityBox &box) {
    for (vec2 spot : {vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, 1), vec2(0, 0),
                      vec2(0, -1), vec2(1, 0), vec2(0, 1), vec2(-1, 0)}) {
        if (!onRoof(building, pointOn(box, spot.x, spot.y))) return false;
    }
    return true;
}

static CityBox boxOnTopOf(const CityBox &below, float height) {
    CityBox box = below;
    box.baseY = below.roofY;
    box.roofY = below.roofY + height;
    return box;
}

static void addTiers(RoofBuilder &builder, CityBox &top) {
    float buildingHeight = builder.building.roofHeight;
    int tierCount = 1 + (builder.random() < 0.5f ? 1 : 0);
    if (buildingHeight >= MIN_HEIGHT_FOR_THIRD_TIER && builder.random() < 0.6f) tierCount++;

    for (int tier = 0; tier < tierCount; tier++) {
        float heightShare = builder.random(TIER_SHORTEST_HEIGHT_SHARE, TIER_TALLEST_HEIGHT_SHARE);
        float floors = std::max(2.f, round(buildingHeight * heightShare / FLOOR_HEIGHT));

        CityBox next = boxOnTopOf(top, floors * FLOOR_HEIGHT);
        next.halfSize *= builder.random(TIER_NARROWEST_WIDTH_SHARE, TIER_WIDEST_WIDTH_SHARE);
        if (std::min(next.halfSize.x, next.halfSize.y) < NARROWEST_ROOF_HALF_WIDTH) break;
        if (tier == 0 && !fitsOnRoof(builder.building, next)) break;

        appendBox(builder.data, next);
        top = next;
    }
}

static void addMachineRooms(RoofBuilder &builder, const CityBox &top, bool alreadyFits) {
    int roomCount = 1 + (builder.random() < 0.4f ? 1 : 0);
    for (int room = 0; room < roomCount; room++) {
        vec2 share = vec2(builder.random(0.22f, 0.5f), builder.random(0.22f, 0.5f));
        vec2 spare = vec2(1.f) - share;

        CityBox machineRoom = boxOnTopOf(top, builder.random(2.8f, 6.5f));
        machineRoom.center = pointOn(top, builder.random(-spare.x, spare.x), builder.random(-spare.y, spare.y));
        machineRoom.halfSize = top.halfSize * share;
        machineRoom.hasWindows = false;

        if (!alreadyFits && !fitsOnRoof(builder.building, machineRoom)) continue;
        appendBox(builder.data, machineRoom);
    }
}

static CityBox addMast(RoofBuilder &builder, const CityBox &top) {
    float mastHeight = builder.building.roofHeight * builder.random(MAST_SHORTEST_HEIGHT_SHARE, MAST_TALLEST_HEIGHT_SHARE);
    CityBox mast = boxOnTopOf(top, mastHeight);
    mast.halfSize = vec2(MAST_HALF_WIDTH);
    mast.hasWindows = false;
    appendBox(builder.data, mast);
    return mast;
}

void appendRooftop(vector<float> &data, vector<Beacon> &beacons, const Building &building, const CityBox &box) {
    float height = building.roofHeight;
    if (height < MIN_HEIGHT_FOR_ROOFTOP_DETAIL) return;
    if (std::min(box.halfSize.x, box.halfSize.y) < NARROWEST_ROOF_HALF_WIDTH) return;

    RoofBuilder builder = {data, building, mt19937(building.buildingId)};

    CityBox top = box;
    if (height >= MIN_HEIGHT_FOR_TIERS) addTiers(builder, top);
    bool hasTiers = top.roofY > box.roofY;

    bool hasMast = hasTiers && height >= MIN_HEIGHT_FOR_MAST && builder.random() < MAST_CHANCE;
    if (hasMast) {
        top = addMast(builder, top);
    } else {
        addMachineRooms(builder, top, hasTiers);
    }

    bool isTallEnoughForLight = height >= MIN_HEIGHT_FOR_WARNING_LIGHT;
    bool hasLight = isTallEnoughForLight && (hasMast || builder.random() < ROOF_WARNING_LIGHT_CHANCE);
    if (hasLight && (hasTiers || onRoof(building, top.center))) {
        beacons.push_back({vec3(top.center.x, top.roofY + WARNING_LIGHT_LIFT, top.center.y), builder.random()});
    }
}
