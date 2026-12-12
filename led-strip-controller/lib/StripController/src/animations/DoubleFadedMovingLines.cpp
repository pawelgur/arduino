#include "DoubleFadedMovingLines.h"

namespace strip {

    namespace {

        // note: line + 2 gaps should be less than 100% otherwise there will be moment when only one line will be visible (doesn't look good)
        constexpr size_t lineWidthPercent = 28;
        constexpr size_t gapWidthPercent = 33;
        constexpr size_t fadeWidthDivisor = 6;  // Divide line width by this for each tip's fade length.
        constexpr size_t centerLineWidthPercent = 23;
        constexpr size_t initialCenterHalfWidthPercent = 3;
        constexpr size_t centerLineShorteningPercent = 40;

        size_t roundedPercentage(size_t count, size_t percent) {
            // Split the count before multiplying to keep the arithmetic in range.
            return (count / 100) * percent + ((count % 100) * percent + 50) / 100;
        }

        size_t lineWidth(size_t count, size_t percent) {
            const size_t width = roundedPercentage(count, percent);
            return width == 0 ? 1 : width;
        }

        size_t tipFadeLength(size_t width) {
            return (width + fadeWidthDivisor / 2) / fadeWidthDivisor;
        }

        Pixel fadedTipColor(Pixel color, size_t distance, size_t fadeLength) {
            if (distance < fadeLength) {
                const uint16_t ramp = uint32_t(255) * (distance + 1) / (fadeLength + 1);
                const uint8_t level = (ramp * ramp + 127u) / 255u;
                return scaleColor(color, level);
            }
            return color;
        }

        bool clearDuringBlink(DoubleFadedLineMode mode, uint16_t flashPhase, Pixel* pixels, size_t count) {
            if (mode != DoubleFadedLineMode::Blink || flashPhase < unitsPerBeat / 2) {
                return false;
            }
            for (size_t i = 0; i < count; ++i) {
                pixels[i] = {0, 0, 0};
            }
            return true;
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
        if (count == 0 || (stutterRemainingMs == 0 && clearDuringBlink(mode, flashPhase, pixels, count))) {
            return;
        }
        const size_t width = lineWidth(count, lineWidthPercent);
        const size_t gap = roundedPercentage(count, gapWidthPercent);
        const size_t fadeLength = tipFadeLength(width);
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
                pixel = fadedTipColor(color, distance, fadeLength);
            }
            pixels[i] = pixel;
            if (++offset == pitch) {
                offset = 0;
            }
        }
    }

    // B:2 Fading lines from center (steady, blink).
    void renderFadingLinesFromCenter(Pixel color, uint16_t phase, Pixel* pixels, size_t count,
                                    DoubleFadedLineMode mode, uint16_t flashPhase) {
        if (count == 0 || clearDuringBlink(mode, flashPhase, pixels, count)) {
            return;
        }

        const size_t center = (count - 1) / 2;
        const size_t width = lineWidth(count, centerLineWidthPercent);
        const size_t initialEnd = lineWidth(count, initialCenterHalfWidthPercent);
        const size_t maxShortening = roundedPercentage(width, centerLineShorteningPercent);
        const size_t edgeEnd = center + 1;
        const size_t exitEnd = edgeEnd + width - maxShortening;
        // Keep the inner edge at the center until each half reaches its full width.
        const size_t end = initialEnd + uint64_t(phase) * (exitEnd - initialEnd + 1) / unitsPerBeat;
        size_t start = 0;
        if (end > width) {
            start = end - width;
            size_t shortening = maxShortening;
            if (end < edgeEnd) {
                // Ease in the shortening by squaring progress from the split to the strip edge.
                const uint32_t progress = uint32_t(start) * 256 / (edgeEnd - width);
                shortening = (uint32_t(maxShortening) * progress * progress + 32768) / 65536;
            }
            start += shortening;
        }
        const size_t fullFadeLength = width / 3;
        // Leave at least one full-brightness pixel per side as the center grows.
        const size_t fadeLength = fullFadeLength < end ? fullFadeLength : end - 1;
        for (size_t radius = 0; radius <= center; ++radius) {
            const Pixel pixel = radius >= start && radius < end
                ? fadedTipColor(color, end - 1 - radius, fadeLength)
                : Pixel{0, 0, 0};
            const size_t left = center - radius;
            pixels[left] = pixel;
            pixels[count - 1 - left] = pixel;
        }
    }

}
