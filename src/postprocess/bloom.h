#pragma once

#include "postprocess/postprocessor.h"

// Must be the first passes added: the combine step adds the glow onto the untouched scene.
void addBloomPasses(PostProcessor &postProcessor);
