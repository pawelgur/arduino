#pragma once

#include "../Pixel.h"
#include "../Playback.h"
#include <stddef.h>

namespace strip {

    enum class LineMotion { Forward, Oscillating, Blinking };

    void renderMovingLine(LineMotion motion, size_t width, Pixel color, const Playback& playback,
                          Pixel* pixels, size_t count);

}
