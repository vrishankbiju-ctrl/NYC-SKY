#pragma once

#include <glm/glm.hpp>
#include "postprocess/postprocessor.h"

// here just has all the fog and depth of field settings in one place so while the keyboard changes these in realtime.cpp
struct AtmosphereSettings {
    float nearPlane = 0.1f;
    float farPlane = 100.f;
    bool showDepthView = false;
    bool fogEnabled = false;
    bool fogLinear = false; // here false is just the exponential and true is just linear
    float fogDensity = 0.15f;
    glm::vec3 fogColor = glm::vec3(0.12f, 0.14f, 0.2f); // dark blue night haze
    bool dofEnabled = false;
    float focusDistance = 5.f; // distance from the camera that is perfectly sharp
    float focusRange = 3.f; // how far from that distance until it is fully blurry
    float maxBlurRadius = 24.f; // biggest blur in pixels and the retina has 2x the pixels so this looks like 12
};

extern AtmosphereSettings atmosphereSettings;

// adds fog and depth of field pass to the post processing pipeline
void addAtmospherePass(PostProcessor &postProcessor);