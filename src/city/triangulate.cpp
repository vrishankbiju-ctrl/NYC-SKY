#include "triangulate.h"

#include <algorithm>
#include <limits>

using namespace std;
using namespace glm;

namespace {
const double EPSILON = 1e-7;

using Ring = vector<dvec2>;

double cross(dvec2 a, dvec2 b) {
    return a.x * b.y - a.y * b.x;
}

bool inTriangle(dvec2 p, dvec2 a, dvec2 b, dvec2 c) {
    return cross(b - a, p - a) >= -EPSILON && cross(c - b, p - b) >= -EPSILON && cross(a - c, p - c) >= -EPSILON;
}

double maxX(const Ring &ring) {
    double best = numeric_limits<double>::lowest();
    for (dvec2 p : ring) {
        if (p.x > best) best = p.x;
    }
    return best;
}

bool bridgeHoleIntoPolygon(Ring &polygon, const Ring &hole) {
    int start = 0;
    for (int i = 1; i < int(hole.size()); i++) {
        if (hole[i].x > hole[start].x) start = i;
    }
    dvec2 from = hole[start];

    double hitX = numeric_limits<double>::max();
    int bridge = -1;
    for (int i = 0; i < int(polygon.size()); i++) {
        int j = (i + 1) % int(polygon.size());
        dvec2 a = polygon[i];
        dvec2 b = polygon[j];
        if (a.y == b.y) continue;
        if ((from.y < a.y && from.y < b.y) || (from.y > a.y && from.y > b.y)) continue;

        double x = a.x + (from.y - a.y) / (b.y - a.y) * (b.x - a.x);
        if (x >= from.x - EPSILON && x < hitX) {
            hitX = x;
            bridge = a.x > b.x ? i : j;
        }
    }
    if (bridge < 0) return false;

    dvec2 hit = dvec2(hitX, from.y);
    dvec2 corner = polygon[bridge];
    if (length(hit - corner) > EPSILON) {
        dvec2 a = from, b = hit, c = corner;
        if (cross(b - a, c - a) < 0.0) swap(b, c);

        double bestCos = -2.0;
        double bestDistance = numeric_limits<double>::max();
        for (int i = 0; i < int(polygon.size()); i++) {
            dvec2 p = polygon[i];
            double reach = length(p - from);
            if (reach < EPSILON || !inTriangle(p, a, b, c)) continue;

            double cosine = (p.x - from.x) / reach;
            if (cosine > bestCos + EPSILON || (cosine > bestCos - EPSILON && reach < bestDistance)) {
                bestCos = cosine;
                bestDistance = reach;
                bridge = i;
            }
        }
    }

    dvec2 target = polygon[bridge];
    int n = int(polygon.size());
    for (int i = 0; i < n; i++) {
        if (polygon[i] != target) continue;
        dvec2 before = polygon[(i + n - 1) % n];
        dvec2 after = polygon[(i + 1) % n];

        bool leftOfIncoming = cross(target - before, from - target) > 0.0;
        bool leftOfOutgoing = cross(after - target, from - after) > 0.0;
        bool convex = cross(target - before, after - target) >= 0.0;
        if (convex ? (leftOfIncoming && leftOfOutgoing) : (leftOfIncoming || leftOfOutgoing)) {
            bridge = i;
            break;
        }
    }

    Ring merged;
    merged.reserve(polygon.size() + hole.size() + 2);
    merged.insert(merged.end(), polygon.begin(), polygon.begin() + bridge + 1);
    for (int i = 0; i <= int(hole.size()); i++) {
        merged.push_back(hole[(start + i) % hole.size()]);
    }
    merged.insert(merged.end(), polygon.begin() + bridge, polygon.end());
    polygon = move(merged);
    return true;
}

bool clipEars(const Ring &polygon, Ring &triangles) {
    vector<int> remaining(polygon.size());
    for (int i = 0; i < int(remaining.size()); i++) remaining[i] = i;

    while (remaining.size() > 3) {
        int n = int(remaining.size());
        bool clipped = false;

        for (int i = 0; i < n && !clipped; i++) {
            dvec2 a = polygon[remaining[(i + n - 1) % n]];
            dvec2 b = polygon[remaining[i]];
            dvec2 c = polygon[remaining[(i + 1) % n]];

            double turn = cross(b - a, c - b);
            if (turn < -EPSILON) continue;
            if (turn <= EPSILON) {
                remaining.erase(remaining.begin() + i);
                clipped = true;
                break;
            }

            bool empty = true;
            for (int j = 0; j < n && empty; j++) {
                dvec2 p = polygon[remaining[j]];
                if (p == a || p == b || p == c) continue;

                dvec2 before = polygon[remaining[(j + n - 1) % n]];
                dvec2 after = polygon[remaining[(j + 1) % n]];
                if (cross(p - before, after - p) >= -EPSILON) continue;

                if (inTriangle(p, a, b, c)) empty = false;
            }
            if (!empty) continue;

            triangles.insert(triangles.end(), {a, b, c});
            remaining.erase(remaining.begin() + i);
            clipped = true;
        }

        if (!clipped) return false;
    }

    dvec2 a = polygon[remaining[0]];
    dvec2 b = polygon[remaining[1]];
    dvec2 c = polygon[remaining[2]];
    if (cross(b - a, c - b) > EPSILON) triangles.insert(triangles.end(), {a, b, c});
    return true;
}

}

float signedArea(const vector<vec2> &ring) {
    double total = 0.0;
    for (size_t i = 1; i + 1 < ring.size(); i++) {
        total += cross(dvec2(ring[i] - ring[0]), dvec2(ring[i + 1] - ring[0]));
    }
    return float(total / 2.0);
}

bool triangulate(const vector<vec2> &outline,
                 const vector<vector<vec2>> &holes,
                 vector<vec2> &triangles) {
    if (outline.size() < 3) return false;

    vec2 origin = outline[0];
    auto toLocal = [origin](const vector<vec2> &ring) {
        Ring local;
        local.reserve(ring.size());
        for (vec2 p : ring) local.push_back(dvec2(p - origin));
        return local;
    };

    Ring polygon = toLocal(outline);

    vector<Ring> localHoles;
    for (const vector<vec2> &hole : holes) {
        if (hole.size() >= 3) localHoles.push_back(toLocal(hole));
    }
    sort(localHoles.begin(), localHoles.end(),
              [](const Ring &a, const Ring &b) { return maxX(a) > maxX(b); });
    for (const Ring &hole : localHoles) {
        if (!bridgeHoleIntoPolygon(polygon, hole)) return false;
    }

    Ring local;
    if (!clipEars(polygon, local)) return false;

    for (dvec2 p : local) triangles.push_back(vec2(p) + origin);
    return true;
}
