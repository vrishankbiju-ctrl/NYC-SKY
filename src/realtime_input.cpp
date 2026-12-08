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
    m_camera.move(forward, right, up, speed * deltaTime);
    if(m_cityMode && m_terrain.ready()){auto p=m_camera.getPos();float minY=m_terrain.ground(p.x,p.z)+5.f;if(p.y<minY)m_camera.move(0,0,1,minY-p.y); }

    update(); // asks for a PaintGL() call to occur
}
