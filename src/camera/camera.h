#pragma once

#include <glm/glm.hpp>
#include "utils/scenedata.h"

class Camera
{
public:
    void setData(const SceneCameraData &data);
    void setAspectRatio(float aspectRatio);
    void setClipPlanes(float nearPlane, float farPlane);

    //forward, right, up = -1, 0 or 1
    void move(float forward, float right, float up, float distance);
    // angleX is about world up
    // angleY is about the camera's right axis
    void rotate(float angleX, float angleY);

    const glm::vec3 &getPos() const { return m_pos; }
    void setPose(const glm::vec3 &pos, const glm::vec3 &look, const glm::vec3 &up) { m_pos = pos; m_look = look; m_up = up; updateView(); } // camera paths so it is just set where it is and where it faces without touching the field of view
    const glm::vec3 &getLook() const { return m_look; }
    const glm::mat4 &getViewMatrix() const { return m_view; }
    const glm::mat4 &getProjMatrix() const { return m_proj; }

private:
    void updateView();
    void updateProj();

    glm::vec3 m_pos = glm::vec3(0.f, 0.f, 1.f);
    glm::vec3 m_look = glm::vec3(0.f, 0.f, -1.f);
    glm::vec3 m_up = glm::vec3(0.f, 1.f, 0.f);

    float m_heightAngle = glm::radians(45.f);
    float m_aspectRatio = 1.f;
    float m_near = 0.1f;
    float m_far = 100.f;

    glm::mat4 m_view = glm::mat4(1.f);
    glm::mat4 m_proj = glm::mat4(1.f);
};
