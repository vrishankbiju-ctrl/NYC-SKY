#include "roaddata.h"

#include <QByteArray>
#include <QFile>
#include <cstring>
#include <iostream>

using namespace std;
using namespace glm;

namespace {
const uint32_t FORMAT_VERSION = 1;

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

bool readRoad(Reader &reader, Road &road) {
    uint8_t kind;
    uint8_t travelLanes;
    uint8_t parkingLanes;
    uint8_t oneWay;
    uint16_t numPoints;
    if (!reader.read(road.roadId) || !reader.read(kind) || !reader.read(travelLanes) ||
        !reader.read(parkingLanes) || !reader.read(oneWay) || !reader.read(road.width) ||
        !reader.read(numPoints) || numPoints < 2) {
        return false;
    }
    road.kind = kind;
    road.travelLanes = travelLanes;
    road.parkingLanes = parkingLanes;
    road.oneWay = oneWay != 0;

    road.path.resize(numPoints);
    for (vec2 &point : road.path) {
        if (!reader.read(point.x) || !reader.read(point.y)) return false;
    }
    return true;
}

}

bool RoadData::load(const string &path, vector<Road> &roads) {
    roads.clear();

    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly)) {
        cerr << "RoadData: cannot open " << path << endl;
        return false;
    }
    QByteArray bytes = file.readAll();
    Reader reader(bytes);

    char magic[4];
    uint32_t version;
    uint32_t count;
    if (!reader.read(magic) || memcmp(magic, "NYCR", 4) != 0 || !reader.read(version) || !reader.read(count)) {
        cerr << "RoadData: " << path << " is not a baked road file" << endl;
        return false;
    }
    if (version != FORMAT_VERSION) {
        cerr << "RoadData: " << path << " is version " << version << ", expected " << FORMAT_VERSION
             << ". Re-run tools/bake_roads.py." << endl;
        return false;
    }

    roads.resize(count);
    for (Road &road : roads) {
        if (!readRoad(reader, road)) {
            cerr << "RoadData: " << path << " is truncated or corrupt" << endl;
            roads.clear();
            return false;
        }
    }
    if (!reader.atEnd()) {
        cerr << "RoadData: " << path << " has unexpected data after the last road" << endl;
        roads.clear();
        return false;
    }
    return true;
}
