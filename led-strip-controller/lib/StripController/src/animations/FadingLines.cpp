#include "FadingLines.h"
#include "../Playback.h"

namespace strip {

    namespace {

        Pixel tailColor(Pixel color, size_t distance, size_t width) {
            if (distance >= width) {
                return {0, 0, 0};
            }
            const uint32_t ramp = uint32_t(255) * (width - distance) / width;
            const uint8_t level = (ramp * ramp * ramp + 32512) / 65025;
            return scaleColor(color, level);
        }

    }

    // B:4 Fading lines (Forward, Reverse), B:5 Center fades (CenterOut), B:6 Center fades (CenterOscillation).
    void renderFadingLines(FadeMotion motion, Pixel color, uint16_t phase, Pixel* pixels, size_t count) {
        if (count == 0) {
            return;
        }
        if (motion == FadeMotion::Forward || motion == FadeMotion::Reverse) {
            constexpr uint8_t width = 6;
            constexpr uint8_t period = width + 8;
            const uint8_t head = uint32_t(phase) * period / unitsPerBeat;
            for (size_t i = 0; i < count; ++i) {
                const uint8_t distance = (head + period - (i % period)) % period;
                const size_t index = motion == FadeMotion::Forward ? i : count - 1 - i;
                pixels[index] = tailColor(color, distance, width);
            }
            return;
        }

        const size_t center = (count - 1) / 2;
        const size_t width = count >= 4 ? count / 4 : 1;
        const size_t head = motion == FadeMotion::CenterOscillation
            ? oscillatingPosition(phase, center)
            : (uint32_t(phase) * (center + 1)) / unitsPerBeat;
        for (size_t radius = 0; radius <= center; ++radius) {
            const Pixel pixel = radius <= head ? tailColor(color, head - radius, width) : Pixel{0, 0, 0};
            const size_t left = center - radius;
            pixels[left] = pixel;
            pixels[count - 1 - left] = pixel;
        }
    }

}
