#include "ParticleSystem.h"
#include <algorithm>
#include <cmath>

float ParticleSystem::random(float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(m_rng);
}
namespace {
float boundedIntensity(float value) {
    return std::isfinite(value) ? std::clamp(value, 0.f, 1.f) : 0.f;
}
}
void ParticleSystem::setRainIntensity(float intensity) {
    m_config.rainIntensity = boundedIntensity(intensity);
    if (m_config.rainIntensity == 0.f) m_rainCredit = 0;
}
void ParticleSystem::setSnowIntensity(float intensity) {
    m_config.snowIntensity = boundedIntensity(intensity);
    if (m_config.snowIntensity == 0.f) m_snowCredit = 0;
}
void ParticleSystem::reset(const ParticleConfig& config) {
    m_config = config;
    setRainIntensity(config.rainIntensity);
    setSnowIntensity(config.snowIntensity);
    m_particles.clear(); m_particles.reserve(config.capacity);
    m_bursts.clear(); m_bursts.reserve(config.capacity);
    m_rng.seed(config.seed);
    m_siteOrder = config.fireworkSites;
    std::shuffle(m_siteOrder.begin(), m_siteOrder.end(), m_rng);
    m_nextSite = 0; m_cityCooldown = 0.f; m_activeShows.clear();
    m_accumulator = m_snowCredit = m_rainCredit = 0;
    m_launchTime = config.launchInterval; // first launch immediately
    m_paused = false;
}
void ParticleSystem::add(const Particle& p) {
    if (m_particles.size() < m_config.capacity) m_particles.push_back(p);
}
void ParticleSystem::launch() {
    if (m_particles.size() >= m_config.capacity) return;
    glm::vec3 pos;
    if (m_config.cityFireworks) {
        if (m_paused || m_siteOrder.empty() || m_cityCooldown > 0.f ||
            m_activeShows.size() >= m_config.maxActiveFireworks) return;
        if (m_nextSite == m_siteOrder.size()) {
            const auto previous = m_siteOrder.back();
            std::shuffle(m_siteOrder.begin(), m_siteOrder.end(), m_rng);
            if (m_siteOrder.size()>1 && m_siteOrder.front()==previous)
                std::swap(m_siteOrder.front(),m_siteOrder.back());
            m_nextSite=0;
        }
        pos=m_siteOrder[m_nextSite++];
        m_activeShows.push_back(m_config.rocketLifetime+m_config.sparkLifetime);
        m_cityCooldown=random(m_config.cityLaunchMin,m_config.cityLaunchMax);
    } else {
        pos = m_config.origin + glm::vec3(random(-2,2),0,random(-1,1));
    }
    glm::vec3 color = m_config.fireworkBrightness * glm::vec3(random(.4f,1), random(.4f,1), random(.4f,1));
    add({ParticleKind::Rocket,pos,{0,m_config.launchSpeed,0},{0,-m_config.gravity,0},color,0,m_config.rocketLifetime,.15f*m_config.fireworkSizeScale});
}
void ParticleSystem::burst(const Particle& rocket) {
    for (unsigned i=0; i<m_config.burstCount && m_particles.size()<m_config.capacity; ++i) {
        // Uniform directions on a sphere: uniform y and azimuth.
        float y=random(-1,1), phi=random(0,6.2831853f), r=std::sqrt(std::max(0.f,1-y*y));
        glm::vec3 direction(r*std::cos(phi),y,r*std::sin(phi));
        glm::vec3 velocity=direction * (m_config.sparkSpeed*random(.55f,1.f));
        add({ParticleKind::Spark,rocket.position,velocity,{0,-m_config.gravity,0},rocket.color,0,
             m_config.sparkLifetime*random(.7f,1.f),random(.07f,.16f)*m_config.fireworkSizeScale});
    }
}
void ParticleSystem::spawnSnow() {
    if (m_particles.size() >= m_config.capacity) return;
    auto e=m_config.snowExtent;
    glm::vec3 p=m_config.snowOrigin+glm::vec3(random(-e.x,e.x),e.y,random(-e.z,e.z));
    // Do not emit snow if the spawn plane is at or below the ground.
    if (p.y <= m_config.snowGroundY) return;
    float speed=m_config.snowSpeed*random(.65f,1.35f);
    float lifetime=(p.y-m_config.snowGroundY)/speed;
    add({ParticleKind::Snow,p,{m_config.wind+random(-.3f,.3f),-speed,random(-.25f,.25f)},
         {0,0,0},{.85f,.92f,1.f},0,lifetime,random(.045f,.12f)*m_config.snowSizeScale});
}
void ParticleSystem::spawnRain() {
    if (m_particles.size() >= m_config.capacity) return;
    const auto e = m_config.rainExtent;
    if (m_config.rainOrigin.y + e.y <= m_config.rainGroundY || m_config.rainSpeed <= 0) return;
    const auto p = m_config.rainOrigin + glm::vec3(random(-e.x,e.x),e.y,random(-e.z,e.z));
    const float speed = m_config.rainSpeed * random(.85f,1.15f);
    add({ParticleKind::Rain,p,{m_config.rainWind+random(-.15f,.15f),-speed,random(-.1f,.1f)},
         {0,0,0},{.65f,.78f,.95f},0,(p.y-m_config.rainGroundY)/speed,m_config.rainWidth*random(.8f,1.2f)});
}
void ParticleSystem::step(float dt) {
    if (m_config.cityFireworks) {
        m_cityCooldown=std::max(0.f,m_cityCooldown-dt);
        for (auto& time:m_activeShows) time-=dt;
        m_activeShows.erase(std::remove_if(m_activeShows.begin(),m_activeShows.end(),
            [](float t){return t<=0.f;}),m_activeShows.end());
        if (m_config.fireworks) launch();
    } else if (m_config.fireworks) {
        m_launchTime += dt;
        while (m_launchTime >= m_config.launchInterval) { launch(); m_launchTime -= m_config.launchInterval; }
    }
    if (m_config.snow) {
        m_snowCredit += m_config.snowRate*m_config.snowIntensity*dt;
        unsigned n=static_cast<unsigned>(m_snowCredit); m_snowCredit-=n;
        for (unsigned i=0;i<n && m_particles.size()<m_config.capacity;++i) spawnSnow();
    }
    if (m_config.rain) {
        m_rainCredit += m_config.rainRate*m_config.rainIntensity*dt;
        unsigned n=static_cast<unsigned>(m_rainCredit); m_rainCredit-=n;
        for (unsigned i=0;i<n && m_particles.size()<m_config.capacity;++i) spawnRain();
    }
    // Compact in place; collect expired rockets before creating new sparks.
    m_bursts.clear();
    size_t live=0;
    for (auto p : m_particles) {
        float h=std::min(dt,p.lifetime-p.age);
        p.position += p.velocity*h + .5f*p.acceleration*h*h;
        p.velocity += p.acceleration*h;
        p.age += h;
        if (p.age >= p.lifetime) {
            if (p.kind==ParticleKind::Rocket) m_bursts.push_back(p);
        } else m_particles[live++]=p;
    }
    m_particles.resize(live);
    for (const auto& rocket : m_bursts) burst(rocket);
}
bool ParticleSystem::update(float dt) {
    if (m_paused || (!m_config.fireworks && !m_config.snow && !m_config.rain && m_particles.empty() && m_cityCooldown<=0.f && m_activeShows.empty())) return false;
    // Fixed simulation step; discard unusually long stalls to avoid a catch-up spiral.
    m_accumulator += std::clamp(dt,0.f,.25f);
    constexpr double stepTime=1.0/120.0;
    while (m_accumulator+1e-9 >= stepTime) { step(static_cast<float>(stepTime)); m_accumulator-=stepTime; }
    return true;
}

void ParticleSystem::followWeather(const glm::vec3& camera) {
    const glm::vec3 center(camera.x, std::max(0.f,camera.y), camera.z);
    m_config.rainOrigin = m_config.snowOrigin = center;
    m_config.rainGroundY = m_config.snowGroundY = std::max(0.f,center.y-100.f);
}
