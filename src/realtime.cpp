#include "realtime.h"

#include <QCoreApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <iostream>
#include "settings.h"
#include "postprocess/bloom.h"
#include "postprocess/colorgrading.h"
#include "postprocess/tonemap.h"

static const float NEAR_PLANE = 2.f;
static const float FAR_PLANE = 40000.f;
static const float MOVE_SPEED = 300.f;
static const float BOOST = 4.f;

static SceneCameraData cameraAcrossEastRiver() {
    glm::vec3 pos = glm::vec3(300.f, 140.f, 3300.f);
    glm::vec3 target = glm::vec3(300.f, 230.f, 0.f);

    SceneCameraData camera;
    camera.pos = glm::vec4(pos, 1.f);
    camera.look = glm::vec4(glm::normalize(target - pos), 0.f);
    camera.up = glm::vec4(0.f, 1.f, 0.f, 0.f);
    camera.heightAngle = glm::radians(40.f);
    camera.aperture = 0.f;
    camera.focalLength = 0.f;
    return camera;
}

// ================== Rendering the Scene!

Realtime::Realtime(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_prev_mouse_pos = glm::vec2(size().width()/2, size().height()/2);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_keyMap[Qt::Key_W]       = false;
    m_keyMap[Qt::Key_A]       = false;
    m_keyMap[Qt::Key_S]       = false;
    m_keyMap[Qt::Key_D]       = false;
    m_keyMap[Qt::Key_Control] = false;
    m_keyMap[Qt::Key_Space]   = false;
    m_keyMap[Qt::Key_Shift]   = false;

    // If you must use this function, do not edit anything above this
}

void Realtime::finish() {
    killTimer(m_timer);
    this->makeCurrent();

    // Students: anything requiring OpenGL calls when the program exits should be done here
    m_sky.destroy();
    m_city.destroy();
    m_cityShader.destroy();
    m_postProcessor.destroy();

    this->doneCurrent();
}

void Realtime::initializeGL() {
    m_devicePixelRatio = this->devicePixelRatio();

    m_timer = startTimer(1000/60);
    m_elapsedTimer.start();

    // Initializing GL.
    // GLEW (GL Extension Wrangler) provides access to OpenGL functions.
    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Error while initializing GL: " << glewGetErrorString(err) << std::endl;
    }
    std::cout << "Initialized GL: Version " << glewGetString(GLEW_VERSION) << std::endl;

    // Allows OpenGL to draw objects appropriately on top of one another
    glEnable(GL_DEPTH_TEST);
    // Tells OpenGL to only draw the front face
    glEnable(GL_CULL_FACE);
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    m_postProcessor.init(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
    addBloomPasses(m_postProcessor);
    addTonemapPass(m_postProcessor);
    addColorGradingPass(m_postProcessor);

    m_sky.init();

    m_cityShader.load(":/resources/shaders/city.vert", ":/resources/shaders/city.frag");
    m_city.load(":/resources/city/manhattan.bin");

    m_camera.setAspectRatio(float(size().width()) / float(size().height()));
    m_camera.setData(cameraAcrossEastRiver());
    m_camera.setClipPlanes(NEAR_PLANE, FAR_PLANE);
}

void Realtime::paintGL() {
    // Students: anything requiring OpenGL calls every frame should be done here
    GLint outputFbo;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &outputFbo);

    m_postProcessor.beginScene();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_sky.draw(m_camera);
    drawCity();

    m_postProcessor.present(outputFbo);
}

void Realtime::drawCity() {
    m_cityShader.use();
    m_cityShader.setMat4("view_matrix", m_camera.getViewMatrix());
    m_cityShader.setMat4("proj_matrix", m_camera.getProjMatrix());
    m_cityShader.setFloat("lit_fraction", settings.windowLitFraction);
    m_cityShader.setFloat("window_brightness", settings.windowBrightness);
    m_city.draw(settings.cityExactOutlines);
    m_cityShader.unuse();
}

void Realtime::resizeGL(int w, int h) {
    // Tells OpenGL how big the screen is
    glViewport(0, 0, size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);

    // Students: anything requiring OpenGL calls when the program starts should be done here
    m_postProcessor.resize(size().width() * m_devicePixelRatio, size().height() * m_devicePixelRatio);
    m_camera.setAspectRatio(float(w) / float(h));
}

void Realtime::settingsChanged() {
    if (!isValid()) return;

    update(); // asks for a PaintGL() call to occur
}

// ================== Camera Movement!

void Realtime::keyPressEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = true;
}

void Realtime::keyReleaseEvent(QKeyEvent *event) {
    m_keyMap[Qt::Key(event->key())] = false;
}

void Realtime::mousePressEvent(QMouseEvent *event) {
    if (event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = true;
        m_prev_mouse_pos = glm::vec2(event->position().x(), event->position().y());
    }
}

void Realtime::mouseReleaseEvent(QMouseEvent *event) {
    if (!event->buttons().testFlag(Qt::LeftButton)) {
        m_mouseDown = false;
    }
}

void Realtime::mouseMoveEvent(QMouseEvent *event) {
    if (m_mouseDown) {
        int posX = event->position().x();
        int posY = event->position().y();
        int deltaX = posX - m_prev_mouse_pos.x;
        int deltaY = posY - m_prev_mouse_pos.y;
        m_prev_mouse_pos = glm::vec2(posX, posY);

        // Use deltaX and deltaY here to rotate
        const float sensitivity = 0.005f;
        m_camera.rotate(-deltaX * sensitivity, -deltaY * sensitivity);

        update(); // asks for a PaintGL() call to occur
    }
}

//1 if only positive is held, -1 if only negative, else 0
float Realtime::keyAxis(Qt::Key positive, Qt::Key negative) {
    if (m_keyMap[positive] == m_keyMap[negative]) return 0.f;
    return m_keyMap[positive] ? 1.f : -1.f;
}

void Realtime::timerEvent(QTimerEvent *event) {
    int elapsedms   = m_elapsedTimer.elapsed();
    float deltaTime = elapsedms * 0.001f;
    m_elapsedTimer.restart();

    // Use deltaTime and m_keyMap here to move around
    float speed = m_keyMap[Qt::Key_Shift] ? MOVE_SPEED * BOOST : MOVE_SPEED;
    float forward = keyAxis(Qt::Key_W, Qt::Key_S);
    float right = keyAxis(Qt::Key_D, Qt::Key_A);
    float up = keyAxis(Qt::Key_Space, Qt::Key_Control);
    m_camera.move(forward, right, up, speed * deltaTime);

    update(); // asks for a PaintGL() call to occur
}

// DO NOT EDIT
void Realtime::saveViewportImage(std::string filePath) {
    // Make sure we have the right context and everything has been drawn
    makeCurrent();

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int fixedWidth = viewport[2];
    int fixedHeight = viewport[3];

    // Create Frame Buffer
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    // Create a color attachment texture
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fixedWidth, fixedHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    // Optional: Create a depth buffer if your rendering uses depth testing
    GLuint rbo;
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, fixedWidth, fixedHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Error: Framebuffer is not complete!" << std::endl;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    // Render to the FBO
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fixedWidth, fixedHeight);

    // Clear and render your scene here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    paintGL();

    // Read pixels from framebuffer
    std::vector<unsigned char> pixels(fixedWidth * fixedHeight * 3);
    glReadPixels(0, 0, fixedWidth, fixedHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // Unbind the framebuffer to return to default rendering to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Convert to QImage
    QImage image(pixels.data(), fixedWidth, fixedHeight, QImage::Format_RGB888);
    QImage flippedImage = image.mirrored(); // Flip the image vertically

    // Save to file using Qt
    QString qFilePath = QString::fromStdString(filePath);
    if (!flippedImage.save(qFilePath)) {
        std::cerr << "Failed to save image to " << filePath << std::endl;
    }

    // Clean up
    glDeleteTextures(1, &texture);
    glDeleteRenderbuffers(1, &rbo);
    glDeleteFramebuffers(1, &fbo);
}
