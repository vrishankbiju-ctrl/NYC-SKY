#pragma once

#include <QMainWindow>
#include <QCheckBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <functional>
#include "realtime.h"
#include "utils/aspectratiowidget/aspectratiowidget.hpp"

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    void initialize();
    void finish();

private:
    void connectUIElements();
    void connectCity();
    void connectSaveImage();
    void connectPostProcessing();
    QFormLayout *makeBloomControls();
    QFormLayout *makeColorGradingControls();
    QFormLayout *makeFogControls();
    QFormLayout *makeDepthOfFieldControls();
    QFormLayout *makeWeatherControls();
    QFormLayout *makeWaterControls();
    QFormLayout *makeCameraPathControls();
    QFormLayout *makeDebugControls();

    QCheckBox *bindCheck(const QString &label, bool &value, std::function<void()> onChange = {});
    QDoubleSpinBox *bindDouble(double min, double max, double step, int decimals, float &value);
    QPushButton *makeButton(const QString &label, std::function<void()> onClick);

    Realtime *realtime;
    AspectRatioWidget *aspectRatioWidget;

    QCheckBox *outlinesCheck;
    QDoubleSpinBox *litFractionBox;
    QDoubleSpinBox *windowBrightnessBox;
    QPushButton *saveImage;
    QLabel *frameRateLabel;
    QTimer *frameRateTimer;

    QCheckBox *bloomCheck;
    QDoubleSpinBox *bloomThresholdBox;
    QDoubleSpinBox *bloomIntensityBox;
    QSpinBox *bloomIterationsBox;

    QCheckBox *gradingCheck;
    QDoubleSpinBox *exposureBox;
    QDoubleSpinBox *contrastBox;
    QDoubleSpinBox *saturationBox;
    QDoubleSpinBox *temperatureBox;

private slots:
    void onSaveImage();
    void onPostProcessingChanged();
    void onCityChanged();
};
