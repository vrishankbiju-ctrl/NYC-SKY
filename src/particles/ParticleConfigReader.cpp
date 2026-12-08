#include "ParticleConfigReader.h"
#include <QJsonObject>
#include <QJsonArray>
#include <cmath>
#include <iostream>
bool readParticleConfig(const QJsonValue& value, ParticleConfig& config) {
    config = ParticleConfig{};
    if (value.isUndefined()) return true;
    if (!value.isObject()) return false;
    auto o=value.toObject();
    bool valid=true;
    auto boolean=[&](const char* key,bool& v) { if (!o.contains(key)) return; auto x=o.value(key); if (!x.isBool()) valid=false; else v=x.toBool(); };
    auto number=[&](const char* key,float& v,float lo,float hi) { if (!o.contains(key)) return; auto x=o.value(key); double d=x.toDouble(); if (!x.isDouble() || !std::isfinite(d) || d<lo || d>hi) valid=false; else v=static_cast<float>(d); };
    auto integer=[&](const char* key,unsigned& v,unsigned lo,unsigned hi) { if (!o.contains(key)) return; auto x=o.value(key); double d=x.toDouble(); if (!x.isDouble() || !std::isfinite(d) || d<lo || d>hi || std::floor(d)!=d) valid=false; else v=static_cast<unsigned>(d); };
    auto vec=[&](const char* key,glm::vec3& v,float lo,float hi) { if (!o.contains(key)) return; auto a=o.value(key).toArray(); if (a.size()!=3) { valid=false; return; } for (int i=0;i<3;++i) { double d=a[i].toDouble(); if (!a[i].isDouble() || !std::isfinite(d) || d<lo || d>hi) valid=false; else v[i]=static_cast<float>(d); } };
    boolean("fireworks",config.fireworks); boolean("snow",config.snow);
    integer("capacity",config.capacity,0,100000); integer("burstCount",config.burstCount,0,100000); integer("seed",config.seed,0,2147483647u);
    number("launchInterval",config.launchInterval,.05f,1000); number("launchSpeed",config.launchSpeed,0,100);
    number("rocketLifetime",config.rocketLifetime,.01f,30); number("sparkSpeed",config.sparkSpeed,0,100);
    number("sparkLifetime",config.sparkLifetime,.01f,60); number("gravity",config.gravity,0,100);
    number("snowIntensity",config.snowIntensity,0,1);
    number("rainIntensity",config.rainIntensity,0,1);
    number("snowRate",config.snowRate,0,100000); number("snowSpeed",config.snowSpeed,.01f,100); number("wind",config.wind,-100,100);
    vec("origin",config.origin,-10000,10000); vec("snowExtent",config.snowExtent,.01f,1000);
    vec("snowOrigin",config.snowOrigin,-10000,10000);
    number("snowGroundY",config.snowGroundY,-10000,10000);
    boolean("rain",config.rain);
    number("rainRate",config.rainRate,0,100000); number("rainSpeed",config.rainSpeed,.01f,100);
    number("rainWind",config.rainWind,-100,100); number("rainGroundY",config.rainGroundY,-10000,10000);
    number("rainWidth",config.rainWidth,.001f,2); number("rainLength",config.rainLength,.001f,10);
    vec("rainOrigin",config.rainOrigin,-10000,10000); vec("rainExtent",config.rainExtent,.01f,1000);
    if (!valid) std::cerr << "Invalid particleSystem configuration\n";
    return valid;
}
