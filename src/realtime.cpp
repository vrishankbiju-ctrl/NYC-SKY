#include "realtime.h"

#include <QCoreApplication>
#include <algorithm>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "realtimeconfig.h"
#include "settings.h"
#include "postprocess/bloom.h"
#include "postprocess/colorgrading.h"
#include "postprocess/tonemap.h"
#include "postprocess/atmosphere.h"

using namespace RealtimeConfig;

// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Q]       = false;
    m_keyMap[Qt::Key_Space]   = false;
    m_keyMap[Qt::Key_Shift] = false;

    // If you must use this function, do not edit anything above this
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here
    m_roads.destroy();
    m_terrain.destroy();
    m_sky.destroy();
    m_city.destroy();
    m_cityShader.destroy();
    m_particleRenderer.destroy();
    m_textureRenderer.destroy();
    m_instanceRenderer.destroy();
    m_phongShader.destroy();
    m_glReady = false;
    m_postProcessor.destroy();

    this->doneCurrent();
}

void Realtime::initializeGL() {
    m_devicePixelRatio = this->devicePixelRatio();

    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }
    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    m_benchmark.cancel();
    m_devicePixelRatio = devicePixelRatioF();
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Initialize the shared HDR targets and geometry renderers.
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    //compiles link vertex/frag
    m_phongShader.initialize();
    m_particleRenderer.initialize();
    m_glReady = true;
    m_postProcessor.init(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
    addBloomPasses(m_postProcessor);
    // my fog + depth of field pass (old note: "goes first so bloom glows on top of it")
    // CHANGED: moved after bloom because bloom_combine.frag adds the glow onto `scene` (the untouched render),
    // not onto `image`, so anything my pass drew before it got thrown away whenever bloom was on.
    // It still runs before tonemapping, so the fog and blur happen on the HDR colors and fog dims the glow too.
    addAtmospherePass(m_postProcessor);
    addTonemapPass(m_postProcessor);
    addColorGradingPass(m_postProcessor);
    // the city is way bigger than the project 6 scenes so my fog and focus start at city sized values
    // CHANGED from 0.0003: exp(-0.0002 * 3300) keeps about half the skyline color across the river,
    // the far buildings around 6000 units fade about 70% into the glow, and the water up close stays clear
    // CHANGED again to 0.0003 for height fog: this is now the density at water level and it thins going up,
    // so at the camera's height (~140) it's about 0.0002 again, the street level gets thicker haze and tower tops stay clearer
    atmosphereSettings.fogDensity = 0.0003f;
    atmosphereSettings.focusDistance = 3300.f; // about how far the skyline is from where the camera starts
    atmosphereSettings.focusRange = 1500.f;

    m_sky.init();
    m_cityShader.load(":/resources/shaders/city.vert", ":/resources/shaders/city.frag");
    m_city.load(":/resources/city/manhattan.bin");
    m_terrain.init();
    m_roads.load(":/resources/city/roads.bin", [this](float x, float z) { return m_terrain.ground(x, z); });

    m_instanceRenderer.rebuildMeshes(4, 16);
    m_instancesDirty = true;

    m_camera.setAspectRatio(float(std::max(1,size().width())) / float(std::max(1,size().height())));
    showCity();
}

void Realtime::paintGL() {
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glDisable(GL_BLEND);
    if (!m_glReady || !m_sceneLoaded) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        return;
    }
    if (m_texturesDirty) {
        m_textureRenderer.rebuild(m_renderData);
        m_texturesDirty = false;
        m_instancesDirty = true;
    }
    if (m_instancesDirty) {
        m_instanceRenderer.rebuild(m_renderData, m_textureRenderer.textures(), m_textureRenderer.count());
        m_instancesDirty = false;
    }
    GLint outputFbo;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &outputFbo);
    m_benchmark.beginFrame();
    if(m_cityMode && m_reflectionsEnabled && m_terrain.reflection() && m_camera.getPos().y>0.f) {
        m_terrain.beginReflection();
        m_cityShader.use();
        m_cityShader.setInt("reflectionPass",1);
        m_cityShader.setMat4("view_matrix",m_camera.getViewMatrix()*glm::scale(glm::mat4(1.f),glm::vec3(1,-1,1)));
        m_cityShader.setMat4("proj_matrix",m_camera.getProjMatrix());
        m_cityShader.setFloat("lit_fraction",settings.windowLitFraction);
        m_cityShader.setFloat("window_brightness",settings.windowBrightness);
        m_cityShader.setFloat("snow_cover",m_snowCover);
        glFrontFace(GL_CW); m_city.draw(false); glFrontFace(GL_CCW);
        m_cityShader.unuse(); m_terrain.endReflection();
    }
    m_postProcessor.beginScene();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (m_cityMode) {
        m_sky.draw(m_camera);
        drawCity();
        m_terrain.draw(m_camera,m_snowCover);
        m_roads.draw(m_camera, m_snowCover);
    }
    m_phongShader.bind();
    m_phongShader.setFrame(m_camera, m_renderData, m_cityMode ? NEAR_PLANE : 0.1f, m_cityMode ? FAR_PLANE : 1000.f);
    m_phongShader.setInstancing(m_enableInstancing);
    m_textureRenderer.prepare(m_phongShader);
    m_textureRenderer.setReflection(m_cityMode && m_reflectionsEnabled && m_camera.getPos().y>0.f ? m_terrain.reflection():0);
    if (m_enableInstancing) m_instanceRenderer.render();
    m_textureRenderer.render(m_renderData, m_instanceRenderer, m_phongShader, m_enableInstancing);
    m_phongShader.unbind();
    if (m_showParticles) m_particleRenderer.render(m_particles, m_camera, m_cityMode ? NEAR_PLANE : 0.1f, m_cityMode ? FAR_PLANE : 1000.f);
    if (m_cityMode && m_showParticles) m_particleRenderer.renderCityWeather(m_particles,m_camera,m_weatherTime,m_terrain.heightTexture());
    // my fog and depth of field need the same near and far planes the camera is using right now
    atmosphereSettings.nearPlane = m_cityMode ? NEAR_PLANE : 0.1f;
    atmosphereSettings.farPlane = m_cityMode ? FAR_PLANE : 1000.f;
    // NEW: the height fog needs to know where each pixel is in the world, so it gets the camera too
    atmosphereSettings.inverseViewProjection = glm::inverse(m_camera.getProjMatrix() * m_camera.getViewMatrix());
    atmosphereSettings.cameraPosition = m_camera.getPos();
    m_postProcessor.present(outputFbo);
    m_benchmark.endFrame(m_enableInstancing);
}

void Realtime::drawCity() {
    m_cityShader.use();
    m_cityShader.setInt("reflectionPass",0);
    m_cityShader.setMat4("view_matrix", m_camera.getViewMatrix());
    m_cityShader.setMat4("proj_matrix", m_camera.getProjMatrix());
    m_cityShader.setFloat("snow_cover",m_snowCover);
    m_cityShader.setFloat("lit_fraction", settings.windowLitFraction);
    m_cityShader.setFloat("window_brightness", settings.windowBrightness);
    m_city.draw(settings.cityExactOutlines);
    m_cityShader.unuse();
}

void Realtime::resizeGL(int w, int h) {
    m_benchmark.cancel();
    m_devicePixelRatio = devicePixelRatioF();
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Resize the shared HDR targets.
    m_postProcessor.resize(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
    m_camera.setAspectRatio(float(std::max(1,w)) / float(std::max(1,h)));
}

void Realtime::settingsChanged() {
    m_benchmark.cancel();
    if (!m_glReady || !isValid()) return;

    update(); // asks for a PaintGL() call to occur
}
