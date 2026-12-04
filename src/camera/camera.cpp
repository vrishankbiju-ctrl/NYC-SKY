#include "camera.h"

using namespace glm;

void Camera::setData(const SceneCameraData &data) {
    m_pos = vec3(data.pos);
    m_look = vec3(data.look);
    m_up = vec3(data.up);
    m_heightAngle = data.heightAngle;
    updateView();
    updateProj();
}

void Camera::setAspectRatio(float aspectRatio) {
    m_aspectRatio = aspectRatio;
    updateProj();
}

void Camera::setClipPlanes(float nearPlane, float farPlane) {
    m_near = nearPlane;
    m_far = farPlane;
    updateProj();
}

static const vec3 WORLD_UP = vec3(0.f, 1.f, 0.f);

static mat3 rotationMatrix(vec3 axis, float angle) {
    vec3 u = normalize(axis);
    float c = cos(angle);
    float s = sin(angle);
    float t = 1.f - c;

    return transpose(mat3(c + u.x * u.x * t,       u.x * u.y * t - u.z * s, u.x * u.z * t + u.y * s,
                          u.y * u.x * t + u.z * s, c + u.y * u.y * t,       u.y * u.z * t - u.x * s,
                          u.z * u.x * t - u.y * s, u.z * u.y * t + u.x * s, c + u.z * u.z * t));
}

void Camera::move(float forward, float right, float up, float distance) {
    vec3 look = normalize(m_look);
    vec3 side = normalize(cross(look, m_up));

    vec3 dir = forward * look + right * side + up * WORLD_UP;
    if (length(dir) < 1e-6f) return;

    m_pos += normalize(dir) * distance;
    updateView();
}

void Camera::rotate(float angleX, float angleY) {
    vec3 side = normalize(cross(m_look, m_up));
    mat3 R = rotationMatrix(WORLD_UP, angleX) * rotationMatrix(side, angleY);

    m_look = R * m_look;
    m_up = R * m_up;
    updateView();
}

//world -> camera
void Camera::updateView() {
    vec3 w = -normalize(m_look);
    vec3 v = normalize(m_up - dot(m_up, w) * w);
    vec3 u = cross(v, w);

    //written row by row, transpose makes it column major
    mat4 R = transpose(mat4(u.x, u.y, u.z, 0.f,
                            v.x, v.y, v.z, 0.f,
                            w.x, w.y, w.z, 0.f,
                            0.f, 0.f, 0.f, 1.f));

    mat4 T = transpose(mat4(1.f, 0.f, 0.f, -m_pos.x,
                            0.f, 1.f, 0.f, -m_pos.y,
                            0.f, 0.f, 1.f, -m_pos.z,
                            0.f, 0.f, 0.f, 1.f));

    m_view = R * T;
}

void Camera::updateProj() {
    float tanH = tan(m_heightAngle / 2.f);
    float tanW = tanH * m_aspectRatio;
    float c = -m_near / m_far;

    //scale frustum to the canonical view volume
    mat4 scale = transpose(mat4(1.f / (m_far * tanW), 0.f, 0.f, 0.f,
                                0.f, 1.f / (m_far * tanH), 0.f, 0.f,
                                0.f, 0.f, 1.f / m_far, 0.f,
                                0.f, 0.f, 0.f, 1.f));

    //unhinge
    mat4 unhinge = transpose(mat4(1.f, 0.f, 0.f, 0.f,
                                  0.f, 1.f, 0.f, 0.f,
                                  0.f, 0.f, 1.f / (1.f + c), -c / (1.f + c),
                                  0.f, 0.f, -1.f, 0.f));

    //remap z from [0, -1] to opengl's [-1, 1]
    mat4 remap = transpose(mat4(1.f, 0.f, 0.f, 0.f,
                                0.f, 1.f, 0.f, 0.f,
                                0.f, 0.f, -2.f, -1.f,
                                0.f, 0.f, 0.f, 1.f));

    m_proj = remap * unhinge * scale;
}
