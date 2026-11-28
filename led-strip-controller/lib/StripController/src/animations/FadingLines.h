#pragma once

#include "../Pixel.h"
#include <stddef.h>

namespace strip {

    enum class FadeMotion { Forward, Reverse, CenterOut, CenterOscillation };

    void renderFadingLines(FadeMotion motion, Pixel color, uint16_t phase, Pixel* pixels, size_t count);

}
