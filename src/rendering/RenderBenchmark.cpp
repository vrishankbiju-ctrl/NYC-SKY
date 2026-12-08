#include "RenderBenchmark.h"
#include <GL/glew.h>
#include <iostream>
void RenderBenchmark::start() { m_frames = 130; m_totalMs = 0.0; }
void RenderBenchmark::beginFrame() { if (isRunning()) { glFinish(); m_timer.start(); } }
void RenderBenchmark::endFrame(bool instanced) {
    if (!isRunning()) return;
    glFinish();
    if (m_frames <= 120) m_totalMs += m_timer.nsecsElapsed() / 1e6;
    if (--m_frames == 0) std::cout << "Benchmark (" << (instanced ? "instanced" : "ordinary")
        << "): mean synchronized render time = " << m_totalMs / 120.0 << " ms (120 frames)" << std::endl;
}

