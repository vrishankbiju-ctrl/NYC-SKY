#include "realtime.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <glm/gtc/matrix_transform.hpp>
#include "realtimeconfig.h"
#include "settings.h"

using namespace RealtimeConfig;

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
    applySettings();
    m_benchmark.cancel(); update();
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
