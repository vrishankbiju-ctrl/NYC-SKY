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
    glm::vec3 fogColor = glm::vec3(0.35f, 0.22f, 0.17f); // warm city haze that matches the horizon glow
    // NEW: when true the fog takes the sky's color in the direction you're looking (same math as sky.frag)
    // so far buildings fade into exactly the sky behind them, and when false it uses fogColor above
    bool fogMatchSky = true;
    // NEW: height fog, fogDensity is how thick it is at fogBaseHeight and it halves every ln(2)/fogHeightFalloff units up
    float fogHeightFalloff = 0.003f; // about every 230 units in the city
    float fogBaseHeight = 0.f; // water level
    // NEW: the camera, so the shader can turn each pixel's depth back into a world position and view direction
    glm::mat4 inverseViewProjection = glm::mat4(1.f);
    glm::vec3 cameraPosition = glm::vec3(0.f);
    bool dofEnabled = false;
    float focusDistance = 5.f; // distance from the camera that is perfectly sharp
    float focusRange = 3.f; // how far from that distance until it is fully blurry
    float maxBlurRadius = 24.f; // biggest blur in pixels and the retina has 2x the pixels so this looks like 12
};

extern AtmosphereSettings atmosphereSettings;

// adds fog and depth of field pass to the post processing pipeline
void addAtmospherePass(PostProcessor &postProcessor);