#include "beaconlights.h"

using namespace std;

void BeaconLights::init(const vector<Beacon> &beacons) {
    vector<float> data;
    data.reserve(beacons.size() * 4);
    for (const Beacon &beacon : beacons) {
        data.insert(data.end(), {beacon.position.x, beacon.position.y, beacon.position.z, beacon.phase});
    }
    m_points.setData(data, {3, 1});
    m_shader.load(":/resources/shaders/beacon.vert", ":/resources/shaders/beacon.frag");
}

void BeaconLights::draw(const Camera &camera, float timeSeconds, float viewportHeight) const {
    if (m_points.numVertices() == 0) return;

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDepthMask(GL_FALSE);

    m_shader.use();
    m_shader.setMat4("view_matrix", camera.getViewMatrix());
    m_shader.setMat4("proj_matrix", camera.getProjMatrix());
    m_shader.setFloat("time", timeSeconds);
    m_shader.setFloat("viewport_height", viewportHeight);
    glBindVertexArray(m_points.vao());
    glDrawArrays(GL_POINTS, 0, m_points.numVertices());
    glBindVertexArray(0);
    m_shader.unuse();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_PROGRAM_POINT_SIZE);
}

void BeaconLights::destroy() {
    m_points.destroy();
    m_shader.destroy();
}
