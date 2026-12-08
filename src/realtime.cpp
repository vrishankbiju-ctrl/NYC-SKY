#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include <algorithm>
#include <map>
#include <cmath>
#include <QFocusEvent>
#include "settings.h"
#include "postprocess/bloom.h"
#include "postprocess/colorgrading.h"
#include "postprocess/tonemap.h"
#include "postprocess/atmosphere.h"
#include <glm/gtc/matrix_transform.hpp>
static const float NEAR_PLANE = 1.f;
static const float FAR_PLANE = 40000.f;
static const float MOVE_SPEED = 300.f;
static const float BOOST = 4.f;

// Use actual building footprints, not a rectangular land approximation.
static bool insideRing(glm::vec2 p, const std::vector<glm::vec2>& ring) {
    bool inside=false;
    if (ring.size()<3) return false;
    for (size_t i=0,j=ring.size()-1;i<ring.size();j=i++) {
        const auto a=ring[i], b=ring[j];
        if ((a.y>p.y)!=(b.y>p.y) && p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x)
            inside=!inside;
    }
    return inside;
}
static std::vector<glm::vec3> cityFireworkSites(const City& city) {
    std::map<std::pair<int,int>,glm::vec3> cells;
    const auto& buildings=city.buildings(); const auto& boxes=city.boxes();
    for (size_t i=0;i<buildings.size() && i<boxes.size();++i) {
        const auto& b=buildings[i]; const auto& box=boxes[i];
        const auto p=box.center;
        if (b.borough!=1 || !std::isfinite(p.x) || !std::isfinite(p.y) ||
            !std::isfinite(box.roofY) || !insideRing(p,b.footprint)) continue;
        bool hole=false;
        for (const auto& ring:b.holes) if (insideRing(p,ring)) {hole=true;break;}
        if (hole) continue;
        auto key=std::make_pair(int(std::floor(p.x/750.f)),int(std::floor(p.y/750.f)));
        auto it=cells.find(key);
        glm::vec3 site(p.x,box.roofY+5.f,p.y);
        if (it==cells.end() || site.y>it->second.y) cells[key]=site;
    }
    std::vector<glm::vec3> sites;
    for (const auto& entry:cells) sites.push_back(entry.second);
    return sites;
}

static SceneCameraData cameraAcrossEastRiver() {
    glm::vec3 pos = glm::vec3(300.f, 140.f, 3300.f);
    glm::vec3 target = glm::vec3(300.f, 230.f, 0.f);

    SceneCameraData camera;
    camera.pos = glm::vec4(pos, 1.f);
    camera.look = glm::vec4(glm::normalize(target - pos), 0.f);
    camera.up = glm::vec4(0.f, 1.f, 0.f, 0.f);
    camera.heightAngle = glm::radians(40.f);
    camera.aperture = 0.f;
    camera.focalLength = 0.f;
    return camera;
}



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
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Space]   = false;
    m_keyMap[Qt::Key_Shift] = false;

    // If you must use this function, do not edit anything above this
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here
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

void Realtime::showCity() {
    m_cityMode = true;
    m_renderData = RenderData{};
    m_renderData.globalData.ka = .45f;
    m_renderData.globalData.kd = .45f;
    m_renderData.globalData.ks = .7f;
    SceneLightData moon{};
    moon.type = LightType::LIGHT_DIRECTIONAL;
    moon.dir = glm::vec4(.35f,-.8f,-.5f,0.f);
    moon.color = glm::vec4(.35f,.45f,.65f,1.f);
    m_renderData.lights.push_back(moon);
    // Flat land base. A geographic water mask restricts the water surface above it.
    ScenePrimitive land{}; land.type=PrimitiveType::PRIMITIVE_CUBE;
    land.material.clear();
    land.material.cAmbient=glm::vec4(.10f,.12f,.11f,1.f);
    land.material.cDiffuse=glm::vec4(.14f,.16f,.14f,1.f);
    if(!m_terrain.ready()) m_renderData.shapes.push_back({land,glm::translate(glm::mat4(1.f),glm::vec3(5000.f,-1.4f,0.f))*glm::scale(glm::mat4(1.f),glm::vec3(26000.f,2.f,16000.f))});
    // Water is visible only where the baked mask identifies a waterbody.
    ScenePrimitive water{};
    water.type = PrimitiveType::PRIMITIVE_CUBE;
    auto& mat = water.material;
    mat.clear();
    mat.cAmbient = glm::vec4(.045f,.065f,.11f,1.f);
    mat.cDiffuse = glm::vec4(.09f,.14f,.21f,1.f);
    mat.cSpecular = glm::vec4(.65f,.75f,.95f,1.f);
    mat.shininess = 48.f;
    mat.textureMap.isUsed = true;
    mat.textureMap.filename = ":/scenefiles/textures/scroll_water.png";
    mat.textureMap.repeatU = 180.f; mat.textureMap.repeatV = 180.f;
    mat.blend = .12f; mat.textureScroll = {.035f,.015f};
    mat.textureScroll2 = {-.02f,.028f}; mat.textureLayerMix = .5f;
    mat.normalMap.isUsed = true;
    mat.normalMap.filename = ":/scenefiles/textures/normal_ripples.png";
    mat.normalMap.repeatU = 180.f; mat.normalMap.repeatV = 180.f;
    mat.normalScroll = {.04f,.018f}; mat.normalScroll2 = {-.025f,.03f};
    mat.normalLayerMix = .5f; mat.normalStrength = .65f;
    m_renderData.shapes.push_back({water, glm::translate(glm::mat4(1.f),glm::vec3(5000.f,-1.f,0.f)) * glm::scale(glm::mat4(1.f),glm::vec3(26000.f,2.f,16000.f))});
    auto& cfg = m_renderData.particleConfig;
    cfg.capacity = 1500; cfg.burstCount = 250;
    cfg.cityFireworks = true;
    cfg.fireworkSites = cityFireworkSites(m_city);
    std::cout << "City firework launch sites: " << cfg.fireworkSites.size() << std::endl;
    cfg.launchSpeed = 180.f; cfg.rocketLifetime = 2.5f;
    cfg.gravity = 14.f; cfg.sparkSpeed = 55.f; cfg.sparkLifetime = 3.f;
    cfg.fireworkSizeScale = 35.f; cfg.fireworkBrightness = 5.f;
    cfg.snowSizeScale = 3.f; cfg.snowRate = 0.f; cfg.snowSpeed = 4.f; cfg.snowExtent = {120.f,85.f,120.f};
    cfg.rainRate = 0.f; cfg.rainSpeed = 32.f; cfg.rainExtent = {120.f,85.f,120.f};
    cfg.rainWidth = .12f; cfg.rainLength = 3.f;
    m_camera.setData(cameraAcrossEastRiver());
    m_camera.setClipPlanes(NEAR_PLANE,FAR_PLANE);
    m_weatherTime=0.f;
    m_snowCover=0.f;
    m_particles.reset(cfg);
    m_textureRenderer.resetTime(); m_showParticles = true;
    m_sceneLoaded = true; m_texturesDirty = m_instancesDirty = true;
    m_benchmark.cancel(); update();
}

void Realtime::resizeGL(int w, int h) {
    m_benchmark.cancel();
    m_devicePixelRatio = devicePixelRatioF();
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Resize the shared HDR targets.
    m_postProcessor.resize(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
    m_camera.setAspectRatio(float(std::max(1,w)) / float(std::max(1,h)));
}

bool Realtime::loadTestScene(const std::string& path) {
    RenderData data{};
    if (!SceneParser::parse(path, data)) {
        std::cout << "Failed to parse scene: " << path << std::endl;
        return false;
    }

    m_cityMode = false;
    m_camera.setClipPlanes(0.1f, 1000.f);
    m_renderData = std::move(data);
    m_particles.reset(m_renderData.particleConfig);
    m_showParticles = true;
    m_texturesDirty = m_instancesDirty = true;
    m_textureRenderer.resetTime();
    m_benchmark.cancel();
    m_sceneLoaded = true;
    m_camera.setData(m_renderData.cameraData);

    update();
    return true;
}

void Realtime::settingsChanged() {
    m_benchmark.cancel();
    if (!m_glReady || !isValid()) return;

    update(); // asks for a PaintGL() call to occur
}

// ================== Camera Movement!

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
    const float speed = (m_cityMode ? MOVE_SPEED : 5.f) * (m_keyMap[Qt::Key_Shift] ? BOOST : 1.f);
    float forward = keyAxis(Qt::Key_W, Qt::Key_S);
    float right = keyAxis(Qt::Key_D, Qt::Key_A);
    float up = keyAxis(Qt::Key_Space, Qt::Key_Control);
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

// DO NOT EDIT
void Realtime::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int fixedWidth = viewport[2];
    int fixedHeight = viewport[3];

    // Create Frame Buffer
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Create a color attachment texture
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fixedWidth, fixedHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Optional: Create a depth buffer if your rendering uses depth testing
    GLuint rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, fixedWidth, fixedHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    // Render to the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fixedWidth, fixedHeight);

    // Clear and render your scene here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintGL();

    // Read pixels from framebuffer
    std::vector<unsigned char> pixels(fixedWidth * fixedHeight * 3);
    GLint packAlignment;
    glGetIntegerv(GL_PACK_ALIGNMENT, &packAlignment);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glPixelStorei(GL_PACK_ALIGNMENT, packAlignment);

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, fixedWidth * 3, QImage::Format_RGB888);
    QImage flippedImage = image.mirrored(); // Flip the image vertically

    // Save to file using Qt
    QString qFilePath = QString::fromStdString(filePath);
    if (!flippedImage.save(qFilePath)) {
        std::cerr << "Failed to save image to " << filePath << std::endl;
    }

    // Clean up
    glDeleteTextures(1, &texture);
    glDeleteRenderbuffers(1, &rbo);
    glDeleteFramebuffers(1, &fbo);
}