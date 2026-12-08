#pragma once

#include <QMainWindow>
#include <QCheckBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QPushButton>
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

    Realtime *realtime;
    AspectRatioWidget *aspectRatioWidget;

    QCheckBox *outlinesCheck;
    QDoubleSpinBox *litFractionBox;
    QDoubleSpinBox *windowBrightnessBox;
    QPushButton *saveImage;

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
