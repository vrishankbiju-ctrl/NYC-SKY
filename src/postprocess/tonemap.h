#pragma once

#include "postprocess/postprocessor.h"

// Squeezes unbounded scene brightness into [0, 1) so bright lights keep their color.
// Add after bloom and before color grading.
void addTonemapPass(PostProcessor &postProcessor);
