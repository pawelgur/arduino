#include "MovingLine.h"

namespace strip {

    // B:2 Oscillating line (Oscillating), B:6 Moving line (Forward), D:1 Blinking moving line (Blinking).
    void renderMovingLine(LineMotion motion, size_t width, Pixel color, const Playback& playback,
                          Pixel* pixels, size_t count) {
        if (width > count) {
            width = count;
        }

        size_t start;
        switch (motion) {
            case LineMotion::Oscillating:
                start = oscillatingPosition(playback.phase, count - width);
                break;
            case LineMotion::Blinking: {
                constexpr uint32_t sweepMs = 1000;
                start = (playback.elapsedMs % sweepMs) * count / sweepMs;
                if (playback.phase >= unitsPerBeat / 2) {
                    width = 0;
                }
                break;
            }
            case LineMotion::Forward:
                start = uint32_t(playback.phase) * count / unitsPerBeat;
                break;
        }
        constexpr Pixel black{0, 0, 0};
        for (size_t i = 0; i < count; ++i) {
            pixels[i] = i >= start && i - start < width ? color : black;
        }
    }

}
