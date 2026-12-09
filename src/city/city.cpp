#include "city.h"

#include <iostream>
#include "city/buildingmesh.h"
#include "city/cityconfig.h"

using namespace std;
using namespace CityConfig;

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
        vector<float> data;
        data.reserve(m_boxes.size() * facesPerBox * verticesPerFace * FLOATS_PER_VERTEX);
        for (const CityBox &box : m_boxes) appendBox(data, box);
        m_boxMesh.setData(data, FLOATS_PER_ATTRIBUTE);
    }

    {
        vector<float> data;
        int withoutHoles = 0;
        int asBox = 0;
        for (size_t i = 0; i < m_buildings.size(); i++) {
            RoofKind kind = appendExtrusion(data, m_buildings[i], m_boxes[i]);
            if (kind == RoofKind::WithoutHoles) withoutHoles++;
            if (kind == RoofKind::Box) asBox++;
        }
        m_outlineMesh.setData(data, FLOATS_PER_ATTRIBUTE);

        cout << "City: " << m_buildings.size() << " buildings, " << m_outlineMesh.numVertices() / 3
             << " triangles. Fallbacks: " << withoutHoles << " without courtyards, " << asBox
             << " as boxes." << endl;
    }

    {
        vector<float> data;
        m_beacons.clear();
        for (size_t i = 0; i < m_buildings.size(); i++) {
            appendRooftop(data, m_beacons, m_buildings[i], m_boxes[i]);
        }
        m_rooftopMesh.setData(data, FLOATS_PER_ATTRIBUTE);

        cout << "Rooftops: " << m_rooftopMesh.numVertices() / 3 << " triangles, " << m_beacons.size()
             << " warning lights." << endl;
    }
    return true;
}

void City::draw(bool exactOutlines, bool rooftopDetail) const {
    if (rooftopDetail) m_rooftopMesh.draw();
    if (exactOutlines) {
        m_outlineMesh.draw();
    } else {
        m_boxMesh.draw();
    }
}

void City::destroy() {
    m_boxMesh.destroy();
    m_outlineMesh.destroy();
    m_rooftopMesh.destroy();
}
