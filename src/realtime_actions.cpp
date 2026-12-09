#include "realtime.h"

#include <iostream>
#include "settings.h"

using namespace std;

void Realtime::applySettings() {
    m_particles.setRain(settings.rain);
    m_particles.setSnow(settings.snow);
    m_particles.setFireworks(settings.fireworks);
    m_particles.setRainIntensity(settings.rainIntensity);
    m_particles.setSnowIntensity(settings.snowIntensity);
    m_particles.setPaused(settings.weatherPaused);
    m_showParticles = settings.showParticles;

    m_reflectionsEnabled = settings.reflections;
    m_textureRenderer.setEnabled(settings.waterTextures);
    m_textureRenderer.setNormals(settings.waterNormals);
    m_textureRenderer.setPaused(settings.waterScrollPaused);
    m_enableInstancing = settings.instancing;

    if (m_cameraPath.isLooped() != settings.pathLooped) m_cameraPath.setLooped(settings.pathLooped);
    m_pathSpeed = settings.pathSpeed;
}

void Realtime::launchFirework() {
    if (!m_sceneLoaded) return;
    m_particles.launch();
    update();
}

void Realtime::resetWeather() {
    if (!m_sceneLoaded) return;
    m_weatherTime = 0.f;
    m_snowCover = 0.f;
    m_particles.reset(m_renderData.particleConfig);
    applySettings();
    update();
}

void Realtime::resetWaterScroll() {
    m_textureRenderer.resetTime();
    update();
}

void Realtime::startBenchmark() {
    if (!m_sceneLoaded) return;
    m_benchmark.start();
    update();
}

void Realtime::printParticleCount() {
    cout << "Active CPU particles: " << m_particles.particles().size()
         << (m_cityMode ? " (city rain and snow generated on GPU)" : "") << endl;
}

void Realtime::addPathPoint() {
    glm::vec3 position = m_camera.getPos();
    if (m_cameraPath.addPoint(position)) {
        cout << "Path point " << m_cameraPath.pointCount() << " at ("
             << position.x << ", " << position.y << ", " << position.z << ")" << endl;
    } else {
        cout << "Too close to the last point, skipped it" << endl;
    }
}

void Realtime::clearPath() {
    m_cameraPath.clear();
    m_pathPlaying = false;
    m_pathDistance = 0.f;
    cout << "Camera path cleared" << endl;
}

void Realtime::togglePathPlayback() {
    if (m_cameraPath.totalLength() <= 0.f) {
        cout << "Need at least 2 different points to play a path" << endl;
        return;
    }
    m_pathPlaying = !m_pathPlaying;
    if (m_pathPlaying && m_pathDistance >= m_cameraPath.totalLength()) m_pathDistance = 0.f;
    cout << "Camera path " << (m_pathPlaying ? "playing" : "paused") << endl;
}

void Realtime::countFrame() {
    const int updateIntervalMs = 500;
    if (!m_frameCountTimer.isValid()) m_frameCountTimer.start();
    m_framesCounted++;
    qint64 elapsedMs = m_frameCountTimer.elapsed();
    if (elapsedMs < updateIntervalMs) return;
    m_framesPerSecond = m_framesCounted * 1000.f / elapsedMs;
    m_framesCounted = 0;
    m_frameCountTimer.restart();
}
