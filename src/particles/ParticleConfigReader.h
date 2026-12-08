#pragma once
#include "ParticleSystem.h"
#include <QJsonValue>
// Missing configuration is valid and leaves all automatic emitters disabled.
bool readParticleConfig(const QJsonValue& value, ParticleConfig& config);
