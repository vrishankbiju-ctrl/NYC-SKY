#include "realtime.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <algorithm>
#include <cmath>
#include <iostream>
#include "realtimeconfig.h"
#include "settings.h"

using namespace RealtimeConfig;

void Realtime::keyPressEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) return;
    const Qt::Key key = static_cast<Qt::Key>(event->key());
    auto it = m_keyMap.find(key);
    if (it != m_keyMap.end()) {
        it->second = true;
        event->accept();
    } else {
        QOpenGLWidget::keyPressEvent(event);
    }
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) return;
    const Qt::Key key = static_cast<Qt::Key>(event->key());
    auto it = m_keyMap.find(key);
    if (it != m_keyMap.end()) {
        it->second = false;
        event->accept();
    } else {
        QOpenGLWidget::keyReleaseEvent(event);
    }
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton)) {
        setFocus(Qt::MouseFocusReason);
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown) {
        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        // Use deltaX and deltaY here to rotate
        const float sensitivity = 0.005f;
        m_camera.rotate(-deltaX * sensitivity, -deltaY * sensitivity);

        update(); // asks for a PaintGL() call to occur
    }
}

//1 if only positive is held, -1 if only negative, else 0
float Realtime::keyAxis(Qt::Key positive, Qt::Key negative) {
    if (m_keyMap[positive] == m_keyMap[negative]) return 0.f;
    return m_keyMap[positive] ? 1.f : -1.f;
}

void Realtime::focusOutEvent(QFocusEvent *event) {
    for (auto& [key, pressed] : m_keyMap) pressed = false;
    m_mouseDown = false;
    QOpenGLWidget::focusOutEvent(event);
}

void Realtime::timerEvent(QTimerEvent *event) {
    if (event->timerId() != m_timer) { QOpenGLWidget::timerEvent(event); return; }
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();
    if (m_sceneLoaded) {
        m_textureRenderer.update(deltaTime);
        if (m_cityMode && !m_particles.paused()) { m_weatherTime += std::min(deltaTime,.1f); const auto& cfg=m_particles.config(); m_snowCover=std::clamp(m_snowCover+deltaTime*(cfg.snow?.025f*cfg.snowIntensity:-.004f),0.f,1.f); }
        m_particles.update(deltaTime);
    }

    // Use deltaTime and m_keyMap here to move around
    const float speed = (m_cityMode ? MOVE_SPEED : 5.f) * (m_keyMap[Qt::Key_Q] ? BOOST : 1.f);
    float forward = keyAxis(Qt::Key_W, Qt::Key_S);
    float right = keyAxis(Qt::Key_D, Qt::Key_A);
    float up = keyAxis(Qt::Key_Space, Qt::Key_Shift);
    if (m_pathPlaying) {
        updateCameraOnPath(deltaTime); // the path drives the camera instead of WASD
    } else {
        m_camera.move(forward, right, up, speed * deltaTime);
    }
    if(m_cityMode && m_terrain.ready()){auto p=m_camera.getPos();float minY=m_terrain.ground(p.x,p.z)+5.f;if(p.y<minY)m_camera.move(0,0,1,minY-p.y); }

    update(); // asks for a PaintGL() call to occur
}

// this is need so that we can move the camera along the path at a steady speed and points it the way it is going
void Realtime::updateCameraOnPath(float deltaTime) {
    float pathLength = m_cameraPath.totalLength();
    m_pathDistance += m_pathSpeed * deltaTime;
    if (m_pathDistance >= pathLength) {
        if (m_cameraPath.isLooped()) {
            m_pathDistance = std::fmod(m_pathDistance, pathLength);
        } else {
            m_pathDistance = pathLength;
            m_pathPlaying = false;
            std::cout << "Camera path finished" << std::endl;
        }
    }

    glm::vec3 position = m_cameraPath.positionAtDistance(m_pathDistance);
    float lookStep = 30.f; // look from a bit behind to a bit ahead so the camera faces where its travelling (bigger than project 6 since the city is huge)
    float aheadDistance = m_pathDistance + lookStep;
    float behindDistance = m_pathDistance - lookStep;
    if (m_cameraPath.isLooped()) {
        aheadDistance = std::fmod(aheadDistance, pathLength);
        behindDistance = std::fmod(behindDistance + pathLength, pathLength);
    }
    glm::vec3 lookDirection = m_cameraPath.positionAtDistance(aheadDistance) - m_cameraPath.positionAtDistance(behindDistance);
    if (glm::length(lookDirection) < 0.0001f) return;
    lookDirection = glm::normalize(lookDirection);
    // this just turns toward the new direction a bit each frame instead of snapping so it doesnt whip around
    glm::vec3 smoothedLook = glm::mix(glm::normalize(m_camera.getLook()), lookDirection, std::min(1.f, deltaTime * 4.f));
    if (glm::length(smoothedLook) > 0.0001f) lookDirection = glm::normalize(smoothedLook);
    glm::vec3 upDirection(0.f, 1.f, 0.f); // just world up breaks if we are looking straight up or down and so we can switch to a different up there
    if (std::abs(glm::dot(lookDirection, upDirection)) > 0.99f) upDirection = glm::vec3(0.f, 0.f, -1.f);
    m_camera.setPose(position, lookDirection, upDirection); // was setCameraData in project 6, setPose keeps the field of view
}
