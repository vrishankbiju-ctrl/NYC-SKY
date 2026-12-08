#ifndef SETTINGS_H
#define SETTINGS_H

struct Settings {
    bool cityExactOutlines = true;

    bool bloom = false;
    float bloomThreshold = 0.7f;
    float bloomIntensity = 1.f;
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
