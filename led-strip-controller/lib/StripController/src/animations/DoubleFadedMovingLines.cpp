#include "DoubleFadedMovingLines.h"

namespace strip {

    namespace {

        // note: line + 2 gaps should be less than 100% otherwise there will be moment when only one line will be visible (doesn't look good)
        constexpr size_t lineWidthPercent = 28;
        constexpr size_t gapWidthPercent = 33;
        constexpr size_t fadeWidthDivisor = 6;  // Divide line width by this for each tip's fade length.

        size_t roundedPercentage(size_t count, size_t percent) {
            // Split the count before multiplying to keep the arithmetic in range.
            return (count / 100) * percent + ((count % 100) * percent + 50) / 100;
        }

        uint16_t stutterPhase(uint16_t phase, uint8_t remainingMs) {
            const int16_t elapsedMs = doubleFadedLineStutterMs - remainingMs;
            // Jump ahead, kick back, then snap onto the live beat for the final hit.
            if (elapsedMs < 65) {
                return (uint32_t(phase) + unitsPerBeat / 6) % unitsPerBeat;
            }
            if (elapsedMs < 155) {
                return (uint32_t(phase) + unitsPerBeat - unitsPerBeat / 8) % unitsPerBeat;
            }
            return phase;
        }

    }

    // B:1 Double-faded moving lines (steady, blink, momentary stutter).
    void renderDoubleFadedMovingLines(Pixel color, const Playback& playback, Pixel* pixels, size_t count,
                                    DoubleFadedLineMode mode, uint16_t flashPhase, uint8_t stutterRemainingMs) {
        if (count == 0) {
            return;
        }
        if (mode == DoubleFadedLineMode::Blink && flashPhase >= unitsPerBeat / 2 && stutterRemainingMs == 0) {
            for (size_t i = 0; i < count; ++i) {
                pixels[i] = {0, 0, 0};
            }
            return;
        }
        const size_t roundedWidth = roundedPercentage(count, lineWidthPercent);
        const size_t width = roundedWidth == 0 ? 1 : roundedWidth;
        const size_t gap = roundedPercentage(count, gapWidthPercent);
        const size_t fadeLength = (width + fadeWidthDivisor / 2) / fadeWidthDivisor;
        const size_t pitch = width + gap;
        // Move one line and gap per beat so a new tip enters at phase zero.
        const uint16_t phase = stutterRemainingMs == 0 ? playback.phase : stutterPhase(playback.phase, stutterRemainingMs);
        const size_t advance = uint64_t(phase) * pitch / unitsPerBeat;
        // Start with a leading tip at pixel zero and crop the repeating pattern to the strip.
        const size_t tip = width - 1;
        size_t offset = advance <= tip ? tip - advance : pitch - (advance - tip);
        for (size_t i = 0; i < count; ++i) {
            Pixel pixel{0, 0, 0};
            if (offset < width) {
                const size_t fromTip = width - 1 - offset;
                const size_t distance = offset < fromTip ? offset : fromTip;
                pixel = color;
                if (distance < fadeLength) {
                    const uint16_t ramp = uint32_t(255) * (distance + 1) / (fadeLength + 1);
                    const uint8_t level = (ramp * ramp + 127u) / 255u;
                    pixel = scaleColor(color, level);
                }
            }
            pixels[i] = pixel;
            if (++offset == pitch) {
                offset = 0;
            }
        }
    }

}
