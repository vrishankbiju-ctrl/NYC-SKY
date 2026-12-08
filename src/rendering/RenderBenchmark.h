#pragma once
#include <QElapsedTimer>
class RenderBenchmark {
public:
    void start();
    void cancel() { m_frames = 0; }
    bool isRunning() const { return m_frames > 0; }
    void beginFrame();
    void endFrame(bool instanced);
private:
    int m_frames = 0;
    double m_totalMs = 0.0;
    QElapsedTimer m_timer;
};
