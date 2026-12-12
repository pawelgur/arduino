#pragma once

#include "../Pixel.h"
#include "../Playback.h"

namespace strip {

    enum class DoubleFadedLineMode : uint8_t { Steady, Blink };

    void renderDoubleFadedMovingLines(Pixel color, const Playback& playback, Pixel* pixels, size_t count,
                                    DoubleFadedLineMode mode = DoubleFadedLineMode::Steady, uint16_t flashPhase = 0);

}
