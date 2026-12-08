#include "citydata.h"

#include <QByteArray>
#include <QFile>
#include <cstring>
#include <iostream>

using namespace std;
using namespace glm;

namespace {
const uint32_t FORMAT_VERSION = 2;

class Reader
{
public:
    Reader(const QByteArray &bytes) : m_bytes(bytes) {}

    template <typename T>
    bool read(T &value) {
        if (m_offset + qsizetype(sizeof(T)) > m_bytes.size()) return false;
        memcpy(&value, m_bytes.constData() + m_offset, sizeof(T));
        m_offset += sizeof(T);
        return true;
    }

    bool atEnd() const { return m_offset == m_bytes.size(); }

private:
    const QByteArray &m_bytes;
    qsizetype m_offset = 0;
};

bool readRing(Reader &reader, vector<vec2> &ring) {
    uint16_t numVertices;
    if (!reader.read(numVertices)) return false;

    ring.resize(numVertices);
    for (vec2 &point : ring) {
        if (!reader.read(point.x) || !reader.read(point.y)) return false;
    }
    return numVertices >= 3;
}

bool readBuilding(Reader &reader, Building &building) {
    uint8_t borough;
    uint16_t numRings;
    if (!reader.read(building.buildingId) || !reader.read(borough) || !reader.read(building.roofHeight) ||
        !reader.read(building.groundElevation) || !reader.read(numRings) || numRings == 0) {
        return false;
    }
    building.borough = borough;

    if (!readRing(reader, building.footprint)) return false;
    building.holes.resize(numRings - 1);
    for (vector<vec2> &hole : building.holes) {
        if (!readRing(reader, hole)) return false;
    }
    return true;
}

}

bool CityData::load(const string &path, vector<Building> &buildings) {
    buildings.clear();

    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly)) {
        cerr << "CityData: cannot open " << path << endl;
        return false;
    }
    QByteArray bytes = file.readAll();
    Reader reader(bytes);

    char magic[4];
    uint32_t version;
    uint32_t count;
    if (!reader.read(magic) || memcmp(magic, "NYCB", 4) != 0 || !reader.read(version) || !reader.read(count)) {
        cerr << "CityData: " << path << " is not a baked city file" << endl;
        return false;
    }
    if (version != FORMAT_VERSION) {
        cerr << "CityData: " << path << " is version " << version << ", expected " << FORMAT_VERSION
                  << ". Re-run tools/bake_footprints.py." << endl;
        return false;
    }

    buildings.resize(count);
    for (Building &building : buildings) {
        if (!readBuilding(reader, building)) {
            cerr << "CityData: " << path << " is truncated or corrupt" << endl;
            buildings.clear();
            return false;
        }
    }
    if (!reader.atEnd()) {
        cerr << "CityData: " << path << " has unexpected data after the last building" << endl;
        buildings.clear();
        return false;
    }
    return true;
}
