#include "mainwindow.h"
#include "settings.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QSettings>
#include <QLabel>
#include <iostream>

static QLabel *makeHeading(const QString &text) {
    QFont font;
    font.setPointSize(12);
    font.setBold(true);
    QLabel *label = new QLabel(text);
    label->setFont(font);
    return label;
}

static QDoubleSpinBox *makeDoubleBox(double min, double max, double step, double value) {
    QDoubleSpinBox *box = new QDoubleSpinBox();
    box->setRange(min, max);
    box->setSingleStep(step);
    box->setValue(value);
    box->setMinimumWidth(70);
    return box;
}

static QSpinBox *makeIntBox(int min, int max, int value) {
    QSpinBox *box = new QSpinBox();
    box->setRange(min, max);
    box->setValue(value);
    return box;
}

QFormLayout *MainWindow::makeBloomControls() {
    bloomCheck = new QCheckBox("Enabled");
    bloomCheck->setChecked(settings.bloom);
    bloomThresholdBox = makeDoubleBox(0, 4, 0.05, settings.bloomThreshold);
    bloomIntensityBox = makeDoubleBox(0, 5, 0.1, settings.bloomIntensity);
    bloomIterationsBox = makeIntBox(0, 20, settings.bloomBlurIterations);

    QFormLayout *form = new QFormLayout();
    form->addRow(bloomCheck);
    form->addRow("Threshold:", bloomThresholdBox);
    form->addRow("Intensity:", bloomIntensityBox);
    form->addRow("Blur Iterations:", bloomIterationsBox);
    return form;
}

QFormLayout *MainWindow::makeColorGradingControls() {
    gradingCheck = new QCheckBox("Enabled");
    gradingCheck->setChecked(settings.colorGrading);
    exposureBox = makeDoubleBox(0, 4, 0.1, settings.gradeExposure);
    contrastBox = makeDoubleBox(0, 3, 0.1, settings.gradeContrast);
    saturationBox = makeDoubleBox(0, 3, 0.1, settings.gradeSaturation);
    temperatureBox = makeDoubleBox(-1, 1, 0.1, settings.gradeTemperature);

    QFormLayout *form = new QFormLayout();
    form->addRow(gradingCheck);
    form->addRow("Exposure:", exposureBox);
    form->addRow("Contrast:", contrastBox);
    form->addRow("Saturation:", saturationBox);
    form->addRow("Temperature:", temperatureBox);
    return form;
}

void MainWindow::initialize() {
    realtime = new Realtime;
    aspectRatioWidget = new AspectRatioWidget(this);
    aspectRatioWidget->setAspectWidget(realtime, 3.f/4.f);
    QHBoxLayout *hLayout = new QHBoxLayout; // horizontal alignment
    QVBoxLayout *vLayout = new QVBoxLayout(); // vertical alignment
    vLayout->setAlignment(Qt::AlignTop);
    hLayout->addLayout(vLayout);
    hLayout->addWidget(aspectRatioWidget, 1);
    this->setLayout(hLayout);

    outlinesCheck = new QCheckBox("Exact building outlines");
    outlinesCheck->setChecked(settings.cityExactOutlines);

    litFractionBox = makeDoubleBox(0, 1, 0.05, settings.windowLitFraction);
    windowBrightnessBox = makeDoubleBox(0, 8, 0.25, settings.windowBrightness);
    QFormLayout *windowForm = new QFormLayout();
    windowForm->addRow("Lit Windows:", litFractionBox);
    windowForm->addRow("Window Brightness:", windowBrightnessBox);

    saveImage = new QPushButton();
    saveImage->setText(QStringLiteral("Save Image"));

    vLayout->addWidget(makeHeading("City"));
    vLayout->addWidget(outlinesCheck);
    vLayout->addLayout(windowForm);
    vLayout->addWidget(saveImage);
    auto *cityView = new QPushButton("Return to Manhattan");
    vLayout->addWidget(cityView);
    connect(cityView, &QPushButton::clicked, this, [this] { realtime->showCity(); realtime->setFocus(); });

    vLayout->addWidget(makeHeading("Bloom"));
    vLayout->addLayout(makeBloomControls());
    vLayout->addWidget(makeHeading("Color Grading"));
    vLayout->addLayout(makeColorGradingControls());

    connectUIElements();
}

void MainWindow::finish() {
    realtime->finish();
    delete(realtime);
}

void MainWindow::connectUIElements() {
    connectCity();
    connectSaveImage();
    connectPostProcessing();
}


void MainWindow::connectCity() {
    connect(outlinesCheck, &QCheckBox::clicked, this, &MainWindow::onCityChanged);
    connect(litFractionBox, &QDoubleSpinBox::valueChanged, this, &MainWindow::onCityChanged);
    connect(windowBrightnessBox, &QDoubleSpinBox::valueChanged, this, &MainWindow::onCityChanged);
}

void MainWindow::connectSaveImage() {
    connect(saveImage, &QPushButton::clicked, this, &MainWindow::onSaveImage);
}

void MainWindow::connectPostProcessing() {
    for (QCheckBox *check : {bloomCheck, gradingCheck}) {
        connect(check, &QCheckBox::clicked, this, &MainWindow::onPostProcessingChanged);
    }
    for (QDoubleSpinBox *box : {bloomThresholdBox, bloomIntensityBox, exposureBox, contrastBox, saturationBox, temperatureBox}) {
        connect(box, &QDoubleSpinBox::valueChanged, this, &MainWindow::onPostProcessingChanged);
    }
    connect(bloomIterationsBox, &QSpinBox::valueChanged, this, &MainWindow::onPostProcessingChanged);
}

void MainWindow::onSaveImage() {
    QString filePath = QFileDialog::getSaveFileName(this, tr("Save Image"),
                                                    QDir::currentPath()
                                                        .append(QDir::separator())
                                                        .append("nyc_skyline"), tr("Image Files (*.png)"));
    if (filePath.isNull()) return;
    std::cout << "Saving image to: \"" << filePath.toStdString() << "\"." << std::endl;
    realtime->saveViewportImage(filePath.toStdString());
}

void MainWindow::onCityChanged() {
    settings.cityExactOutlines = outlinesCheck->isChecked();
    settings.windowLitFraction = litFractionBox->value();
    settings.windowBrightness = windowBrightnessBox->value();
    realtime->settingsChanged();
}

void MainWindow::onPostProcessingChanged() {
    settings.bloom = bloomCheck->isChecked();
    settings.bloomThreshold = bloomThresholdBox->value();
    settings.bloomIntensity = bloomIntensityBox->value();
    settings.bloomBlurIterations = bloomIterationsBox->value();

    settings.colorGrading = gradingCheck->isChecked();
    settings.gradeExposure = exposureBox->value();
    settings.gradeContrast = contrastBox->value();
    settings.gradeSaturation = saturationBox->value();
    settings.gradeTemperature = temperatureBox->value();

    realtime->settingsChanged();
}
