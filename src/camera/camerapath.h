#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <algorithm>

// this is so we can have a smooth Catmull Rom curve through a list of points and this is just so we can  ask for a position by distance travelled which is what keeps the camera speed constant
class CameraPath {
public:
    bool addPoint(const glm::vec3 &point) { // it just skips points basically on top of the last one since those make the curve kink
        if (!m_points.empty() && glm::length(point - m_points.back()) < 0.5f) return false;
        m_points.push_back(point);
        m_tableBuilt = false;
        return true;
    }
    void clear() { m_points.clear(); m_tableBuilt = false; }
    void setLooped(bool looped) { m_looped = looped; m_tableBuilt = false; }
    bool isLooped() const { return m_looped; }
    int pointCount() const { return static_cast<int>(m_points.size()); }

    float totalLength() {
        buildLengthTable();
        return m_cumulativeLengths.empty() ? 0.f : m_cumulativeLengths.back();
    }

    // this is just where you are after travelling this far along the path
    glm::vec3 positionAtDistance(float distance) {
        buildLengthTable();
        if (m_points.empty()) return glm::vec3(0.f);
        if (m_points.size() == 1 || m_cumulativeLengths.back() <= 0.f) return m_points[0];

        distance = std::clamp(distance, 0.f, m_cumulativeLengths.back());
        auto upper = std::lower_bound(m_cumulativeLengths.begin(), m_cumulativeLengths.end(), distance); // this just finds which tiny piece of the table this distance lands in and then blend inside it
        int index = std::max(1, static_cast<int>(upper - m_cumulativeLengths.begin()));
        float pieceStart = m_cumulativeLengths[index - 1];
        float pieceLength = m_cumulativeLengths[index] - pieceStart;
        float blend = pieceLength > 0.f ? (distance - pieceStart) / pieceLength : 0.f;
        return positionAtParam((index - 1 + blend) / samplesPerSegment);
    }

private:
    static constexpr int samplesPerSegment = 64;
    std::vector<glm::vec3> m_points;
    std::vector<float> m_cumulativeLengths;
    bool m_looped = false;
    bool m_tableBuilt = false;

    int segmentCount() const {
        int pointTotal = static_cast<int>(m_points.size());
        if (pointTotal < 2) return 0;
        return m_looped ? pointTotal : pointTotal - 1;
    }

    glm::vec3 pointAt(int index) const { // this will just wrap around for loops and then repeats the first and last point for open paths
        int pointTotal = static_cast<int>(m_points.size());
        if (m_looped) return m_points[((index % pointTotal) + pointTotal) % pointTotal];
        return m_points[std::clamp(index, 0, pointTotal - 1)];
    }

    glm::vec3 positionAtParam(float splineParam) const {// the param goes 0 to segmentCount and then whole number part picks which segment
        int segment = std::min(static_cast<int>(splineParam), segmentCount() - 1);
        float t = splineParam - segment;
        glm::vec3 p0 = pointAt(segment - 1);
        glm::vec3 p1 = pointAt(segment);
        glm::vec3 p2 = pointAt(segment + 1);
        glm::vec3 p3 = pointAt(segment + 2);
        // this is just the Catmull-Rom formula which goes through p1 at t is 0 and p2 at t is 1
        return 0.5f * ((2.f * p1)
                       + (-p0 + p2) * t
                       + (2.f * p0 - 5.f * p1 + 4.f * p2 - p3) * t * t
                       + (-p0 + 3.f * p1 - 3.f * p2 + p3) * t * t * t);
    }

    void buildLengthTable() { // just walks the curve in tiny steps adding up distance so that we can look up position by distance
        if (m_tableBuilt) return;
        m_tableBuilt = true;
        m_cumulativeLengths.clear();
        int segments = segmentCount();
        if (segments == 0) return;
        m_cumulativeLengths.push_back(0.f);
        glm::vec3 previous = positionAtParam(0.f);
        for (int i = 1; i <= segments * samplesPerSegment; i++) {
            glm::vec3 current = positionAtParam(static_cast<float>(i) / samplesPerSegment);
            m_cumulativeLengths.push_back(m_cumulativeLengths.back() + glm::length(current - previous));
            previous = current;
        }
    }
};