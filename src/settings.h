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

    bool colorGrading = false;
    float gradeExposure = 1.f;
    float gradeContrast = 1.f;
    float gradeSaturation = 1.f;
    float gradeTemperature = 0.f;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
