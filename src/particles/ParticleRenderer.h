#pragma once
#include <GL/glew.h>
#include "ParticleSystem.h"
#include "camera/camera.h"
#include <array>
class ParticleRenderer {
public:
    void initialize();
    void render(const ParticleSystem& system,const Camera& camera,float nearPlane,float farPlane);
    void destroy();
    void renderCityWeather(const ParticleSystem&, const Camera&, float elapsed, GLuint heightTexture=0);
private:
    using Instance = std::array<float,11>; // position, RGBA, width, projected velocity XY, length (0 for round particles)
    void draw(const std::vector<Instance>& batch);
    GLuint m_program=0,m_vao=0,m_quad=0,m_instances=0;
    GLuint m_citySnowProgram=0, m_citySnowVao=0;
    size_t m_capacity=0;
    std::vector<Instance> m_sparks,m_snow;
};
