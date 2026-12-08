#include "particles/ParticleSystem.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
void check(bool condition,const char* message) { if(!condition) throw std::runtime_error(message); }
void advance(ParticleSystem& s,int frames,float dt) { for(int i=0;i<frames;++i) s.update(dt); }
int main() {
    ParticleConfig c; c.gravity=4; c.rocketLifetime=1; c.burstCount=100; c.sparkLifetime=1; c.capacity=200;
    ParticleSystem s; s.reset(c); check(!s.update(.1f),"disabled emitters");
    s.launch(); auto p=s.particles().front(); advance(s,30,1.f/120);
    auto q=s.particles().front(); check(std::abs(q.position.y-(p.position.y+p.velocity.y*.25f-2*.25f*.25f))<.001f,"gravity trajectory");
    advance(s,91,1.f/120); check(s.particles().size()==100,"burst count");
    for(auto& x:s.particles()) check(x.kind==ParticleKind::Spark,"rocket replacement");
    advance(s,130,1.f/120); check(s.particles().empty(),"spark expiration");
    c.capacity=10; s.reset(c); s.launch(); advance(s,121,1.f/120); check(s.particles().size()==10,"capacity limit");
    c.capacity=0; s.reset(c); s.launch(); check(s.particles().empty(),"zero capacity");
    c.capacity=10000; c.snow=true; c.snowRate=120; c.snowExtent={4,8,4}; c.wind=1;
    ParticleSystem a,b; a.reset(c); b.reset(c); advance(a,30,1.f/30); advance(b,120,1.f/120);
    check(a.particles().size()==120 && a.particles().size()==b.particles().size(),"rate and fixed step");
    for(size_t i=0;i<a.particles().size();++i) check(glm::length(a.particles()[i].position-b.particles()[i].position)<.0001f,"same seed and elapsed time");
    auto before=a.particles().front(); a.togglePaused(); check(!a.update(.2f),"pause return"); check(a.particles().front().position==before.position,"pause position");
    a.reset(c); advance(a,30,1.f/30); check(a.particles().front().position==b.particles().front().position,"reset reproducibility");
    for(auto& x:a.particles()) check(x.velocity.y<0 && x.velocity.x>0,"snow wind and descent");
    a.toggleSnow(); advance(a,1200,1.f/120); check(a.particles().empty(),"snow expiration");
    // Manhattan GPU precipitation keeps CPU weather allocation at zero.
    ParticleConfig cityWeather; cityWeather.rain=true; cityWeather.snow=true;
    cityWeather.rainRate=cityWeather.snowRate=0.f;
    ParticleSystem city; city.reset(cityWeather); advance(city,240,1.f/120);
    check(city.particles().empty(),"GPU weather has no CPU particles");
    city.launch(); check(!city.particles().empty(),"GPU weather preserves CPU fireworks");
    ParticleConfig show; show.cityFireworks=true; show.fireworks=true;
    show.fireworkSites={{100,20,100},{900,50,100},{1800,80,100}};
    show.cityLaunchMin=show.cityLaunchMax=.8f; show.maxActiveFireworks=2;
    show.rocketLifetime=2.5f; show.sparkLifetime=3.f; show.burstCount=250; show.capacity=500;
    city.reset(show); city.update(1.f/120);
    check(city.particles().size()==1,"city first launch");
    const auto first=city.particles().front().position;
    for(int i=0;i<100;++i) city.launch();
    check(city.particles().size()==1,"city manual spam blocked");
    advance(city,110,1.f/120);
    check(city.particles().size()==2,"city staggered second launch");
    check(city.particles().back().position.x!=first.x,"city distinct sites");
    advance(city,120,1.f/120);
    check(city.particles().size()==2,"city concurrent cap");
    for(int i=0;i<2400;++i) { city.update(1.f/120); check(city.particles().size()<=500,"city budget"); }
    city.toggleFireworks(); advance(city,800,1.f/120);
    check(city.particles().empty(),"city toggle drains existing fireworks");
    show.fireworkSites.clear(); city.reset(show); advance(city,120,1.f/120);
    check(city.particles().empty(),"city no sites safe fallback");
    std::cout<<"PASS: city stagger, distinct sites, manual cooldown, concurrency, capacity, toggle, missing sites\n";
    // Independent emitter, raised ground, and expiration at the configured plane.
    ParticleConfig ground; ground.snow=true; ground.snowRate=120;
    ground.origin={100,50,100}; ground.snowOrigin={0,5,0};
    ground.snowExtent={1,8,1}; ground.snowGroundY=2; ground.snowSpeed=3;
    a.reset(ground); advance(a,1,1.f/120); check(a.particles().size()==1,"one snowflake");
    auto flake=a.particles().front();
    check(std::abs(flake.position.x)<2 && std::abs(flake.position.z)<2,"independent snow origin");
    check(std::abs(flake.lifetime*(-flake.velocity.y)-11.f)<.001f,"lifetime to ground");
    a.toggleSnow();
    bool nearGround=false;
    for(int i=0;i<1200 && !a.particles().empty();++i) {
        auto y=a.particles().front().position.y;
        check(y>=ground.snowGroundY,"no snow below ground");
        nearGround |= y-ground.snowGroundY<.05f;
        a.update(1.f/120);
    }
    check(nearGround && a.particles().empty(),"snow reaches ground and expires");
    ground.snowGroundY=13; a.reset(ground); advance(a,120,1.f/120);
    check(a.particles().empty(),"spawn plane equal to ground");
    ground.snowGroundY=14; a.reset(ground); advance(a,120,1.f/120);
    check(a.particles().empty(),"spawn plane below ground");
    c.snow=false; c.fireworks=true; c.launchInterval=.5f; c.capacity=1000; a.reset(c); advance(a,180,1.f/120); bool rocket=false,spark=false; for(auto& x:a.particles()){rocket|=x.kind==ParticleKind::Rocket;spark|=x.kind==ParticleKind::Spark;} check(rocket&&spark,"automatic overlapping fireworks");
    ParticleConfig rain; rain.rain=true; rain.rainRate=120; rain.rainSpeed=12;
    rain.rainWind=4; rain.rainExtent={2,12,2}; rain.rainGroundY=2;
    a.reset(rain); b.reset(rain); advance(a,15,1.f/30); advance(b,60,1.f/120);
    check(a.particles().size()==60 && a.particles().size()==b.particles().size(),"rain emission and fixed step");
    for(size_t i=0;i<a.particles().size();++i) {
        const auto& x=a.particles()[i];
        check(x.kind==ParticleKind::Rain && x.velocity.y<0 && x.velocity.x>0,"rain kind and wind");
        check(glm::length(x.position-b.particles()[i].position)<.0001f,"rain deterministic fixed step");
        check(std::abs(x.lifetime*(-x.velocity.y)-10.f)<.001f,"rain lifetime to ground");
    }
    a.toggleRain(); bool rainNearGround=false;
    for(int i=0;i<240 && !a.particles().empty();++i) {
        for(const auto& x:a.particles()) {check(x.position.y>=2,"no rain below ground"); rainNearGround |= x.position.y-2<.12f;}
        a.update(1.f/120);
    }
    check(rainNearGround && a.particles().empty(),"rain reaches ground and expires");
    rain.capacity=5; a.reset(rain); advance(a,60,1.f/120); check(a.particles().size()==5,"rain capacity");
    rain.capacity=0; a.reset(rain); advance(a,60,1.f/120); check(a.particles().empty(),"rain zero capacity");
    rain.capacity=1000; rain.rainGroundY=12; a.reset(rain); advance(a,60,1.f/120); check(a.particles().empty(),"rain invalid spawn height");
    rain.rainGroundY=0; rain.rainRate=0; a.reset(rain); advance(a,60,1.f/120); check(a.particles().empty(),"rain zero rate");
    rain.rainRate=120; rain.snow=true; rain.fireworks=true; rain.rocketLifetime=.2f; rain.burstCount=10;
    a.reset(rain); advance(a,60,1.f/120); bool hasRain=false,hasSnow=false,hasSpark=false;
    for(const auto& x:a.particles()) {hasRain|=x.kind==ParticleKind::Rain;hasSnow|=x.kind==ParticleKind::Snow;hasSpark|=x.kind==ParticleKind::Spark;}
    check(hasRain&&hasSnow&&hasSpark,"mixed particle kinds");
    // No particles expire in the first second with this tall emission region.
    ParticleConfig intensity;
    intensity.rain=true; intensity.snow=true;
    intensity.rainRate=240; intensity.snowRate=120;
    intensity.rainExtent={2,100,2}; intensity.snowExtent={2,100,2};
    auto countKind=[](const ParticleSystem& system, ParticleKind kind) {
        size_t count=0;
        for (const auto& p:system.particles()) if (p.kind==kind) ++count;
        return count;
    };
    for (float level : {0.f,.1f,.5f,1.f}) {
        intensity.rainIntensity=level; intensity.snowIntensity=level;
        a.reset(intensity); advance(a,120,1.f/120);
        check(countKind(a,ParticleKind::Rain)==static_cast<size_t>(240*level),"rain intensity count");
        check(countKind(a,ParticleKind::Snow)==static_cast<size_t>(120*level),"snow intensity count");
    }
    intensity.rainIntensity=1; intensity.snowIntensity=.5f;
    a.reset(intensity); advance(a,120,1.f/120);
    check(countKind(a,ParticleKind::Rain)==240 && countKind(a,ParticleKind::Snow)==60,"independent intensities");
    a.setRainIntensity(0); a.setSnowIntensity(1); advance(a,120,1.f/120);
    check(countKind(a,ParticleKind::Rain)==240 && countKind(a,ParticleKind::Snow)==180,"live intensity change preserves existing particles");
    a.setRainIntensity(2); a.setSnowIntensity(-1);
    check(a.config().rainIntensity==1 && a.config().snowIntensity==0,"runtime intensity clamp");
    a.reset(intensity); check(a.config().rainIntensity==1 && a.config().snowIntensity==.5f,"reset intensity");
    intensity.capacity=7; a.reset(intensity); advance(a,120,1.f/120);
    check(a.particles().size()==7,"intensity respects shared capacity");
    std::cout<<"PASS: precipitation intensity endpoints, light, medium, independence, live adjustment, clamp, reset, capacity\n";
    std::cout<<"PASS: rain emission, wind, fixed step, seed, ground, capacity, invalid spawn, zero rate, mixed kinds\n";
    std::cout<<"PASS: idle, gravity, burst, expiration, capacity, zero capacity, fixed step, seed, pause, reset, snow wind, snow expiration, automatic fireworks, independent snow origin, ground expiration, invalid spawn plane\n";
}
