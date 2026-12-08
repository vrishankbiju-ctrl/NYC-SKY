#include "roads.h"

#include <iostream>
#include "roads/roadconfig.h"

using namespace std;
using namespace RoadConfig;

bool Roads::load(const string &path, const GroundHeight &groundHeight) {
    if (!RoadData::load(path, m_roads)) return false;

    vector<float> data;
    appendRoads(data, m_roads, groundHeight);
    m_mesh.setData(data, VERTEX_LAYOUT);
    m_shader.load(":/resources/shaders/road.vert", ":/resources/shaders/road.frag");

    cout << "Roads: " << m_roads.size() << " roads, " << m_mesh.numVertices() / 3 << " triangles." << endl;
    return true;
}

void Roads::draw(const Camera &camera, float snowCover) const {
    if (m_roads.empty()) return;

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-2.f, -2.f);

    m_shader.use();
    m_shader.setMat4("view_matrix", camera.getViewMatrix());
    m_shader.setMat4("proj_matrix", camera.getProjMatrix());
    m_shader.setVec3("camera_pos", camera.getPos());
    m_shader.setFloat("snow_cover", snowCover);
    m_mesh.draw();
    m_shader.unuse();

    glDisable(GL_POLYGON_OFFSET_FILL);
}

void Roads::destroy() {
    m_mesh.destroy();
    m_shader.destroy();
    m_roads.clear();
}
