#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <random>
#include <cstdint>

enum class ParticleKind { Rocket, Spark, Snow, Rain };
struct Particle {
    ParticleKind kind;
    glm::vec3 position, velocity, acceleration;
    glm::vec3 color;
    float age, lifetime, size;
};
struct ParticleConfig {
    bool fireworks = false, snow = false, rain = false;
    unsigned capacity = 12000, burstCount = 350, seed = 1230;
    float fireworkSizeScale = 1.f, fireworkBrightness = 1.f, snowSizeScale = 1.f;
    float launchInterval = 2.5f, launchSpeed = 12.f, rocketLifetime = 1.2f;
    float sparkSpeed = 6.f, sparkLifetime = 2.f, gravity = 5.f;
    float snowRate = 500.f, snowSpeed = 1.5f, wind = 0.4f;
    float snowIntensity = 1.f, rainIntensity = 1.f; // multiplier in [0, 1]
    float rainRate = 1800.f, rainSpeed = 14.f, rainWind = 1.f;
    float rainGroundY = 0.f, rainWidth = .065f, rainLength = 1.8f;
    glm::vec3 rainOrigin{0.f}, rainExtent{16.f, 18.f, 16.f};
    glm::vec3 origin{0.f, 0.f, 0.f};
    bool cityFireworks = false;
    std::vector<glm::vec3> fireworkSites;
    float cityLaunchMin = .8f, cityLaunchMax = 1.8f;
    unsigned maxActiveFireworks = 6;
    glm::vec3 snowOrigin{0.f, 0.f, 0.f};
    float snowGroundY = 0.f;
    glm::vec3 snowExtent{16.f, 12.f, 16.f}; // half width, height, half depth
};
class ParticleSystem {
public:
    void reset(const ParticleConfig& config);
    bool update(float dt);
    void launch();
    void followWeather(const glm::vec3& camera);
    void setRainIntensity(float intensity);
    void setSnowIntensity(float intensity);
    void toggleRain() { m_config.rain = !m_config.rain; }
    void toggleSnow() { m_config.snow = !m_config.snow; }
    void toggleFireworks() { m_config.fireworks = !m_config.fireworks; }
    void togglePaused() { m_paused = !m_paused; }
    void setRain(bool on) { m_config.rain = on; }
    void setSnow(bool on) { m_config.snow = on; }
    void setFireworks(bool on) { m_config.fireworks = on; }
    void setPaused(bool paused) { m_paused = paused; }
    const std::vector<Particle>& particles() const { return m_particles; }
    const ParticleConfig& config() const { return m_config; }
    bool paused() const { return m_paused; }
private:
    void step(float dt);
    void burst(const Particle& rocket);
    void spawnSnow();
    void spawnRain();
    void add(const Particle& p);
    float random(float lo, float hi);
    ParticleConfig m_config;
    std::vector<Particle> m_particles;
    std::vector<Particle> m_bursts;
    std::mt19937 m_rng{1230};
    double m_accumulator = 0, m_launchTime = 0, m_snowCredit = 0, m_rainCredit = 0;
    std::vector<glm::vec3> m_siteOrder;
    std::vector<float> m_activeShows;
    size_t m_nextSite = 0;
    float m_cityCooldown = 0.f;
    bool m_paused = false;
};
