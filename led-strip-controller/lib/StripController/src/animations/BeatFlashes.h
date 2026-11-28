#pragma once

#include "../Pixel.h"
#include "../Playback.h"
#include <stddef.h>

namespace strip {

    enum class FlashPattern { Forward, Reverse, Alternating, NarrowAlternating, Scattered, RandomLines };

    void renderBeatFlashes(FlashPattern pattern, Pixel color, uint32_t seed, const Playback& playback,
                           Pixel* pixels, size_t count);

}
