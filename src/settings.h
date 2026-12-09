#ifndef SETTINGS_H
#define SETTINGS_H

struct Settings {
    bool cityExactOutlines = true;
    float windowLitFraction = 0.32f;
    float windowBrightness = 2.4f;

    bool bloom = true;
    float bloomThreshold = 1.f;
    float bloomIntensity = 0.6f;
    int bloomBlurIterations = 5;

    bool colorGrading = true;
    float gradeExposure = 1.1f;
    float gradeContrast = 1.08f;
    float gradeSaturation = 1.1f;
    float gradeTemperature = 0.f;
    float gradeSplitTone = 0.7f; // cool shadows, warm highlights
    float gradeVignette = 0.35f; // how much the corners darken

    bool rain = false;
    bool snow = false;
    bool fireworks = false;
    float rainIntensity = 1.f;
    float snowIntensity = 1.f;
    bool weatherPaused = false;
    bool showParticles = true;

    bool reflections = true;
    bool waterTextures = true;
    bool waterNormals = true;
    bool waterScrollPaused = false;
    bool instancing = true;

    bool pathLooped = false;
    float pathSpeed = 150.f;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
