#include "sky.h"

using namespace glm;

const vec3 Sky::HORIZON_COLOR = vec3(0.07f, 0.08f, 0.14f);
// color is via trial and error
static const vec3 ZENITH_COLOR = vec3(0.008f, 0.013f, 0.035f);
static const vec3 CITY_GLOW_COLOR = vec3(0.36f, 0.18f, 0.07f);
static const vec3 GROUND_COLOR = vec3(0.012f, 0.014f, 0.02f);

void Sky::init() {
    m_shader.load(":/resources/shaders/fullscreen.vert", ":/resources/shaders/sky.frag");
    glGenVertexArrays(1, &m_triangleVao);
}

void Sky::draw(const Camera &camera) const {
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    m_shader.use();
    m_shader.setMat4("inverse_view_proj", inverse(camera.getProjMatrix() * camera.getViewMatrix()));
    m_shader.setVec3("camera_pos", camera.getPos());
    m_shader.setVec3("zenith_color", ZENITH_COLOR);
    m_shader.setVec3("horizon_color", HORIZON_COLOR);
    m_shader.setVec3("city_glow_color", CITY_GLOW_COLOR);
    m_shader.setVec3("ground_color", GROUND_COLOR);

    glBindVertexArray(m_triangleVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
    m_shader.unuse();

    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void Sky::destroy() {
    m_shader.destroy();
    glDeleteVertexArrays(1, &m_triangleVao);
    m_triangleVao = 0;
}
