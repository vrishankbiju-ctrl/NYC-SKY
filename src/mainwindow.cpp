#include "mainwindow.h"
#include "settings.h"
#include "postprocess/atmosphere.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QSettings>
#include <QLabel>
#include <QScrollArea>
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
    form->addRow("Glow Radius:", bindDouble(0, 4, 0.25, 2, settings.bloomRadius));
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
    form->addRow("Cool Shadows / Warm Lights:", bindDouble(0, 1, 0.1, 2, settings.gradeSplitTone));
    form->addRow("Vignette:", bindDouble(0, 1, 0.05, 2, settings.gradeVignette));
    return form;
}

QCheckBox *MainWindow::bindCheck(const QString &label, bool &value, std::function<void()> onChange) {
    QCheckBox *check = new QCheckBox(label);
    check->setChecked(value);
    connect(check, &QCheckBox::clicked, this, [this, check, &value, onChange] {
        value = check->isChecked();
        if (onChange) onChange();
        realtime->settingsChanged();
        realtime->setFocus();
    });
    return check;
}

QDoubleSpinBox *MainWindow::bindDouble(double min, double max, double step, int decimals, float &value) {
    QDoubleSpinBox *box = new QDoubleSpinBox();
    box->setDecimals(decimals);
    box->setRange(min, max);
    box->setSingleStep(step);
    box->setValue(value);
    box->setMinimumWidth(70);
    connect(box, &QDoubleSpinBox::valueChanged, this, [this, &value](double newValue) {
        value = newValue;
        realtime->settingsChanged();
    });
    return box;
}

QPushButton *MainWindow::makeButton(const QString &label, std::function<void()> onClick) {
    QPushButton *button = new QPushButton(label);
    connect(button, &QPushButton::clicked, this, [this, onClick] {
        onClick();
        realtime->setFocus();
    });
    return button;
}

QFormLayout *MainWindow::makeFogControls() {
    AtmosphereSettings &atmosphere = atmosphereSettings;
    QFormLayout *form = new QFormLayout();
    form->addRow(bindCheck("Enabled", atmosphere.fogEnabled));
    form->addRow(bindCheck("Linear falloff", atmosphere.fogLinear));
    form->addRow(bindCheck("Match sky color", atmosphere.fogMatchSky, [&atmosphere] {
        atmosphere.fogColor = atmosphere.fogMatchSky ? glm::vec3(0.35f, 0.22f, 0.17f) : glm::vec3(0.75f, 0.75f, 0.78f);
    }));
    form->addRow("Density:", bindDouble(0, 0.01, 0.00005, 5, atmosphere.fogDensity));
    form->addRow(bindCheck("Show depth buffer", atmosphere.showDepthView));
    return form;
}

QFormLayout *MainWindow::makeDepthOfFieldControls() {
    AtmosphereSettings &atmosphere = atmosphereSettings;
    QFormLayout *form = new QFormLayout();
    form->addRow(bindCheck("Enabled", atmosphere.dofEnabled));
    form->addRow("Focus Distance:", bindDouble(1, 40000, 100, 0, atmosphere.focusDistance));
    form->addRow("Focus Range:", bindDouble(1, 40000, 100, 0, atmosphere.focusRange));
    form->addRow("Max Blur (px):", bindDouble(0, 100, 2, 0, atmosphere.maxBlurRadius));
    return form;
}

QFormLayout *MainWindow::makeWeatherControls() {
    QFormLayout *form = new QFormLayout();
    form->addRow(bindCheck("Rain", settings.rain));
    form->addRow("Rain Intensity:", bindDouble(0, 1, 0.1, 2, settings.rainIntensity));
    form->addRow(bindCheck("Snow", settings.snow));
    form->addRow("Snow Intensity:", bindDouble(0, 1, 0.1, 2, settings.snowIntensity));
    form->addRow(bindCheck("Fireworks", settings.fireworks));
    form->addRow(makeButton("Launch Firework", [this] { realtime->launchFirework(); }));
    form->addRow(bindCheck("Show particles", settings.showParticles));
    form->addRow(bindCheck("Pause weather", settings.weatherPaused));
    form->addRow(makeButton("Reset Weather", [this] { realtime->resetWeather(); }));
    return form;
}

QFormLayout *MainWindow::makeWaterControls() {
    QFormLayout *form = new QFormLayout();
    form->addRow(bindCheck("Reflections", settings.reflections));
    form->addRow(bindCheck("Textures", settings.waterTextures));
    form->addRow(bindCheck("Normal maps", settings.waterNormals));
    form->addRow(bindCheck("Pause scrolling", settings.waterScrollPaused));
    form->addRow(makeButton("Reset Scrolling", [this] { realtime->resetWaterScroll(); }));
    return form;
}

QFormLayout *MainWindow::makeCameraPathControls() {
    QFormLayout *form = new QFormLayout();
    form->addRow(makeButton("Add Point Here", [this] { realtime->addPathPoint(); }));
    form->addRow(makeButton("Play / Pause", [this] { realtime->togglePathPlayback(); }));
    form->addRow(makeButton("Clear Path", [this] { realtime->clearPath(); }));
    form->addRow(bindCheck("Loop", settings.pathLooped));
    form->addRow("Speed (m/s):", bindDouble(1, 5000, 25, 0, settings.pathSpeed));
    return form;
}

QFormLayout *MainWindow::makeDebugControls() {
    QFormLayout *form = new QFormLayout();
    form->addRow(bindCheck("Instanced rendering", settings.instancing));
    form->addRow(makeButton("Run Benchmark", [this] { realtime->startBenchmark(); }));
    form->addRow(makeButton("Print Particle Count", [this] { realtime->printParticleCount(); }));
    return form;
}

void MainWindow::initialize() {
    realtime = new Realtime;
    aspectRatioWidget = new AspectRatioWidget(this);
    aspectRatioWidget->setAspectWidget(realtime, 3.f/4.f);
    QHBoxLayout *hLayout = new QHBoxLayout; // horizontal alignment
    QVBoxLayout *vLayout = new QVBoxLayout(); // vertical alignment
    vLayout->setAlignment(Qt::AlignTop);
    QWidget *sidebar = new QWidget();
    sidebar->setLayout(vLayout);
    QScrollArea *sidebarScroll = new QScrollArea();
    sidebarScroll->setWidget(sidebar);
    sidebarScroll->setWidgetResizable(true);
    sidebarScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sidebarScroll->setFrameShape(QFrame::NoFrame);
    sidebarScroll->setMinimumWidth(270);
    hLayout->addWidget(sidebarScroll);
    frameRateLabel = new QLabel("-- fps");
    frameRateLabel->setAlignment(Qt::AlignCenter);
    QVBoxLayout *viewLayout = new QVBoxLayout();
    viewLayout->addWidget(frameRateLabel);
    viewLayout->addWidget(aspectRatioWidget, 1);
    hLayout->addLayout(viewLayout, 1);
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

    frameRateTimer = new QTimer(this);
    connect(frameRateTimer, &QTimer::timeout, this, [this] {
        float framesPerSecond = realtime->framesPerSecond();
        frameRateLabel->setText(QString("%1 fps  (%2 ms per frame)")
                                    .arg(framesPerSecond, 0, 'f', 0)
                                    .arg(framesPerSecond > 0 ? 1000.f / framesPerSecond : 0.f, 0, 'f', 1));
    });
    frameRateTimer->start(500);

    vLayout->addWidget(makeHeading("City"));
    vLayout->addWidget(outlinesCheck);
    vLayout->addWidget(bindCheck("Rooftop detail", settings.rooftopDetail));
    vLayout->addWidget(bindCheck("Aircraft warning lights", settings.warningLights));
    vLayout->addLayout(windowForm);
    vLayout->addWidget(saveImage);
    auto *cityView = new QPushButton("Return to Manhattan");
    vLayout->addWidget(cityView);
    connect(cityView, &QPushButton::clicked, this, [this] { realtime->showCity(); realtime->setFocus(); });

    vLayout->addWidget(makeHeading("Bloom"));
    vLayout->addLayout(makeBloomControls());
    vLayout->addWidget(makeHeading("Color Grading"));
    vLayout->addLayout(makeColorGradingControls());
    vLayout->addWidget(makeHeading("Fog"));
    vLayout->addLayout(makeFogControls());
    vLayout->addWidget(makeHeading("Depth of Field"));
    vLayout->addLayout(makeDepthOfFieldControls());
    vLayout->addWidget(makeHeading("Weather"));
    vLayout->addLayout(makeWeatherControls());
    vLayout->addWidget(makeHeading("Water"));
    vLayout->addLayout(makeWaterControls());
    vLayout->addWidget(makeHeading("Camera Path"));
    vLayout->addLayout(makeCameraPathControls());
    vLayout->addWidget(makeHeading("Debug"));
    vLayout->addLayout(makeDebugControls());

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
