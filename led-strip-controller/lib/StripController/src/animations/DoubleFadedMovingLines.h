#pragma once

#include "../Pixel.h"
#include "../Playback.h"

namespace strip {

    void renderDoubleFadedMovingLines(Pixel color, const Playback& playback, Pixel* pixels, size_t count);

}
