#pragma once

#include "../Pixel.h"
#include "../Playback.h"

namespace strip {

    enum class DoubleFadedLineMode : uint8_t { Steady, Blink };
    constexpr uint8_t doubleFadedLineStutterMs = 215;

    void renderDoubleFadedMovingLines(Pixel color, const Playback& playback, Pixel* pixels, size_t count,
                                    DoubleFadedLineMode mode = DoubleFadedLineMode::Steady, uint16_t flashPhase = 0,
                                    uint8_t stutterRemainingMs = 0);

    void renderFadingLinesFromCenter(Pixel color, uint16_t phase, Pixel* pixels, size_t count,
                                    DoubleFadedLineMode mode = DoubleFadedLineMode::Steady, uint16_t flashPhase = 0);

}
