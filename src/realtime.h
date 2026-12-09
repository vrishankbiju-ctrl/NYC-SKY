#pragma once

// Defined before including GLEW to suppress deprecation messages on macOS
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#endif
#include <GL/glew.h>
#include <glm/glm.hpp>
#include "utils/shader.h"
#include "utils/scenedata.h"
#include "utils/sceneparser.h"
#include "camera/camera.h"
#include "camera/camerapath.h"
#include "city/city.h"
#include "city/beaconlights.h"
#include "roads/roads.h"
#include "terrain/Terrain.h"
#include "sky/sky.h"
#include "postprocess/postprocessor.h"
#include "rendering/InstanceRenderer.h"
#include "rendering/TextureRenderer.h"
#include "rendering/PhongShader.h"
#include "rendering/RenderBenchmark.h"
#include "particles/ParticleRenderer.h"

#include <unordered_map>
#include <QElapsedTimer>
#include <QOpenGLWidget>
#include <QTime>
#include <QTimer>

class Realtime : public QOpenGLWidget
{
public:
    Realtime(QWidget *parent = nullptr);
    void finish();                                      // Called on program exit
    bool loadTestScene(const std::string& path);
    void showCity();
    void settingsChanged();
    void saveViewportImage(std::string filePath);

    void launchFirework();
    void resetWeather();
    void resetWaterScroll();
    void startBenchmark();
    void printParticleCount();
    void addPathPoint();
    void clearPath();
    void togglePathPlayback();
    float framesPerSecond() const { return m_framesPerSecond; }

public slots:
    void tick(QTimerEvent* event);                      // Called once per tick of m_timer

protected:
    void initializeGL() override;                       // Called once at the start of the program
    void paintGL() override;                            // Called whenever the OpenGL context changes or by an update() request
    void resizeGL(int width, int height) override;      // Called when window size changes

private:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void timerEvent(QTimerEvent *event) override;
    float keyAxis(Qt::Key positive, Qt::Key negative);

    // Tick Related Variables
    int m_timer = 0;                                        // Stores timer which attempts to run ~60 times per second
    QElapsedTimer m_elapsedTimer;                       // Stores timer which keeps track of actual time between frames

    // Input Related Variables
    bool m_mouseDown = false;                           // Stores state of left mouse button
    glm::vec2 m_prev_mouse_pos;                         // Stores mouse position
    std::unordered_map<Qt::Key, bool> m_keyMap;         // Stores whether keys are pressed or not

    // Device Correction Variables
    double m_devicePixelRatio;

    //gl handles
    PhongShader m_phongShader;
    InstanceRenderer m_instanceRenderer;
    TextureRenderer m_textureRenderer;
    RenderBenchmark m_benchmark;
    ParticleSystem m_particles;
    ParticleRenderer m_particleRenderer;
    bool m_showParticles = true, m_texturesDirty = true, m_instancesDirty = true;
    bool m_enableInstancing = true, m_glReady = false, m_sceneLoaded = false;
    PostProcessor m_postProcessor;

    void drawCity();
    void countFrame();
    QElapsedTimer m_frameCountTimer;
    int m_framesCounted = 0;
    float m_framesPerSecond = 0.f;
    void applySettings();
    City m_city;
    BeaconLights m_beaconLights;
    float m_sceneTime = 0.f; // seconds since the program started
    Terrain m_terrain;
    Roads m_roads;
    bool m_reflectionsEnabled=true;
    Sky m_sky;
    Shader m_cityShader;
    bool m_cityMode = true;
    float m_weatherTime = 0.f;
    Camera m_camera;
    RenderData m_renderData{};

    // camera path stuff from project 6
    CameraPath m_cameraPath;
    bool m_pathPlaying = false;
    float m_pathDistance = 0.f; // how far along the path the camera is
    float m_pathSpeed = 150.f; // world units per second beacuse of how big the the city is
    void updateCameraOnPath(float deltaTime);
};
