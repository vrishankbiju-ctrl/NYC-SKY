#pragma once

#include "postprocess/postprocessor.h"

// Adds glow onto whatever image reaches it, so passes added earlier (fog, depth of field) are kept.
void addBloomPasses(PostProcessor &postProcessor);
