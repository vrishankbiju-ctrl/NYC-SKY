#include "tonemap.h"

static int alwaysOnce() {
    return 1;
}

void addTonemapPass(PostProcessor &postProcessor) {
    postProcessor.addPass(":/resources/shaders/tonemap.frag", alwaysOnce);
}
