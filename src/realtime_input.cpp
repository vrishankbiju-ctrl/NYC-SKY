#include "realtime.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <algorithm>
#include <cmath>
#include <iostream>
#include "realtimeconfig.h"
#include "settings.h"
#include "postprocess/atmosphere.h"

using namespace RealtimeConfig;

void Realtime::keyPressEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) return;
    const Qt::Key key = static_cast<Qt::Key>(event->key());
    // Independent precipitation intensity presets (emitters stay enabled/disabled).
    if(key==Qt::Key_V){m_reflectionsEnabled=!m_reflectionsEnabled;update();event->accept();return;}
    if (key == Qt::Key_C) { showCity(); event->accept(); return; }
    if (m_sceneLoaded && key >= Qt::Key_1 && key <= Qt::Key_8) {
        const float levels[] = {0.f, .1f, .5f, 1.f};
        const int index = static_cast<int>(key) - static_cast<int>(Qt::Key_1);
        if (index < 4) m_particles.setRainIntensity(levels[index]);
        else m_particles.setSnowIntensity(levels[index - 4]);
        const auto& config = m_particles.config();
        std::cout << "Rain intensity: " << config.rainIntensity
                  << "; snow intensity: " << config.snowIntensity
                  << (m_cityMode ? " (GPU weather)" : " (CPU weather)") << std::endl;
        m_benchmark.cancel(); update(); event->accept(); return;
    }
    if (m_sceneLoaded && (key == Qt::Key_F || key == Qt::Key_Y || key == Qt::Key_N || key == Qt::Key_G || key == Qt::Key_H || key == Qt::Key_J || key == Qt::Key_K || key == Qt::Key_L)) {
        if (key == Qt::Key_F && (!m_cityMode || !event->isAutoRepeat())) m_particles.launch();
        if (key == Qt::Key_Y) m_particles.toggleRain();
        if (key == Qt::Key_N) m_particles.toggleSnow();
        if (key == Qt::Key_G && !event->isAutoRepeat()) m_particles.toggleFireworks();
        if (key == Qt::Key_H) m_particles.togglePaused();
        if (key == Qt::Key_J) {
            m_weatherTime=0.f;
            m_snowCover=0.f;
            m_particles.reset(m_renderData.particleConfig);
        }
        if (key == Qt::Key_K) m_showParticles = !m_showParticles;
        if (key == Qt::Key_L) std::cout << "Active CPU particles: " << m_particles.particles().size() << (m_cityMode ? " (city rain and snow generated on GPU)" : "") << std::endl;
        m_benchmark.cancel(); update(); event->accept(); return;
    }
    if (key == Qt::Key_P || key == Qt::Key_R || key == Qt::Key_T || key == Qt::Key_M) {
        if (key == Qt::Key_P) m_textureRenderer.togglePaused();
        if (key == Qt::Key_R) m_textureRenderer.resetTime();
        if (key == Qt::Key_T) m_textureRenderer.toggleEnabled();
        if (key == Qt::Key_M) m_textureRenderer.toggleNormals();
        m_benchmark.cancel();
        update();
        event->accept();
        return;
    }
    if (key == Qt::Key_I) {
        m_enableInstancing = !m_enableInstancing;
        m_benchmark.cancel();
        std::cout << "Instancing " << (m_enableInstancing ? "ON" : "OFF") << std::endl;
        update();
        event->accept();
        return;
    }
    if (key == Qt::Key_B && m_sceneLoaded) {
        m_benchmark.start();
        update();
        event->accept();
        return;
    }

    // my fog, depth of field and camera path keys, picked so they don't clash with the particle and texture keys above
    AtmosphereSettings &atmosphere = atmosphereSettings; // just a shorter name
    bool isMyKey = true;
    bool printFog = false;
    bool printDof = false;
    switch (key) {
    // / toggles the depth debug view
    case Qt::Key_Slash:
        atmosphere.showDepthView = !atmosphere.showDepthView;
        std::cout << "Depth view " << (atmosphere.showDepthView ? "on" : "off") << std::endl;
        break;

    // fog: X on/off, ; linear/exponential, ' color, [ ] density (25% each press since the city is huge)
    case Qt::Key_X: atmosphere.fogEnabled = !atmosphere.fogEnabled; printFog = true; break;
    case Qt::Key_Semicolon: atmosphere.fogLinear = !atmosphere.fogLinear; printFog = true; break;
    case Qt::Key_Apostrophe: {
        // CHANGED: now switches between the sky-matched haze and a fixed light gray fog
        bool isGray = !atmosphere.fogMatchSky;
        atmosphere.fogMatchSky = isGray;
        atmosphere.fogColor = isGray ? glm::vec3(0.35f, 0.22f, 0.17f) : glm::vec3(0.75f, 0.75f, 0.78f); // warm city haze or light gray
        printFog = true;
        break;
    }
    case Qt::Key_BracketLeft: atmosphere.fogDensity /= 1.25f; printFog = true; break;
    case Qt::Key_BracketRight: atmosphere.fogDensity *= 1.25f; printFog = true; break;

    // depth of field: Z on/off, , . focus closer/farther, 9 0 narrower/wider in focus range, - = blur strength
    // focus and range change by 10% each press since city distances are in the thousands
    case Qt::Key_Z: atmosphere.dofEnabled = !atmosphere.dofEnabled; printDof = true; break;
    case Qt::Key_Comma: atmosphere.focusDistance /= 1.1f; printDof = true; break;
    case Qt::Key_Period: atmosphere.focusDistance *= 1.1f; printDof = true; break;
    case Qt::Key_9: atmosphere.focusRange /= 1.1f; printDof = true; break;
    case Qt::Key_0: atmosphere.focusRange *= 1.1f; printDof = true; break;
    case Qt::Key_Minus: atmosphere.maxBlurRadius = std::max(0.f, atmosphere.maxBlurRadius - 2.f); printDof = true; break;
    case Qt::Key_Equal: atmosphere.maxBlurRadius += 2.f; printDof = true; break;

    // camera path: E adds a point where the camera is, O clears, Enter play/pause, \ loop, up/down arrows change speed
    case Qt::Key_E: {
        glm::vec3 cameraPosition = m_camera.getPos();
        if (m_cameraPath.addPoint(cameraPosition)) {
            std::cout << "Path point " << m_cameraPath.pointCount() << " at ("
                      << cameraPosition.x << ", " << cameraPosition.y << ", " << cameraPosition.z << ")" << std::endl;
        } else {
            std::cout << "Too close to the last point, skipped it" << std::endl;
        }
        break;
    }
    case Qt::Key_O:
        m_cameraPath.clear();
        m_pathPlaying = false;
        m_pathDistance = 0.f;
        std::cout << "Camera path cleared" << std::endl;
        break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_cameraPath.totalLength() <= 0.f) {
            std::cout << "Need at least 2 different points to play a path" << std::endl;
        } else {
            m_pathPlaying = !m_pathPlaying;
            if (m_pathPlaying && m_pathDistance >= m_cameraPath.totalLength()) m_pathDistance = 0.f; // just restarts if it already finished
            std::cout << "Camera path " << (m_pathPlaying ? "playing" : "paused") << std::endl;
        }
        break;
    case Qt::Key_Backslash:
        m_cameraPath.setLooped(!m_cameraPath.isLooped());
        std::cout << "Path loop " << (m_cameraPath.isLooped() ? "on" : "off") << std::endl;
        break;
    case Qt::Key_Up: m_pathSpeed *= 1.25f; std::cout << "Path speed " << m_pathSpeed << std::endl; break;
    case Qt::Key_Down: m_pathSpeed /= 1.25f; std::cout << "Path speed " << m_pathSpeed << std::endl; break;

    default:
        isMyKey = false;
        break;
    }
    if (printFog) {
        std::cout << "Fog " << (atmosphere.fogEnabled ? "on" : "off")
        << " | " << (atmosphere.fogLinear ? "linear" : "exponential")
        << " | density " << atmosphere.fogDensity
        << " | color " << (atmosphere.fogMatchSky ? "matches sky" : "gray") << std::endl;
    }
    if (printDof) {
        std::cout << "DoF " << (atmosphere.dofEnabled ? "on" : "off")
        << " | focus " << atmosphere.focusDistance
        << " | range " << atmosphere.focusRange
        << " | max blur " << atmosphere.maxBlurRadius << "px" << std::endl;
    }
    if (isMyKey) {
        update();
        event->accept();
        return;
    }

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
