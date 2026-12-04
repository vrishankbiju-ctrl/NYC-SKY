#pragma once

#include <QMainWindow>
#include <QCheckBox>
#include <QSlider>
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
    void connectParam1();
    void connectParam2();
    void connectNear();
    void connectFar();

    void connectUploadFile();
    void connectSaveImage();
    void connectPostProcessing();
    QFormLayout *makeBloomControls();
    QFormLayout *makeColorGradingControls();

    Realtime *realtime;
    AspectRatioWidget *aspectRatioWidget;

    QPushButton *uploadFile;
    QPushButton *saveImage;
    QSlider *p1Slider;
    QSlider *p2Slider;
    QSpinBox *p1Box;
    QSpinBox *p2Box;
    QSlider *nearSlider;
    QSlider *farSlider;
    QDoubleSpinBox *nearBox;
    QDoubleSpinBox *farBox;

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
    void onUploadFile();
    void onSaveImage();
    void onValChangeP1(int newValue);
    void onValChangeP2(int newValue);
    void onValChangeNearSlider(int newValue);
    void onValChangeFarSlider(int newValue);
    void onValChangeNearBox(double newValue);
    void onValChangeFarBox(double newValue);
    void onPostProcessingChanged();
};
