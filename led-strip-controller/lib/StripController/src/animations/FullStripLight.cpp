#include "FullStripLight.h"
#include "../Playback.h"

namespace strip {

    namespace {

        uint8_t intensity(Brightness brightness, uint16_t phase) {
            constexpr uint16_t halfBeat = unitsPerBeat / 2;
            if (brightness == Brightness::Blink) {
                return phase < halfBeat ? 255 : 0;
            }
            if (brightness == Brightness::Pulse) {
                // Sample the legacy sine pulse with its exponential ease-in at 1/32-beat intervals.
                // Mirror the rising half and interpolate to keep slow pulses smooth.
                constexpr uint8_t levels[] = {0, 0, 0, 0, 0, 1, 2, 4, 7, 15, 30, 54, 92, 142, 195, 238, 255};
                const uint16_t distance = phase < halfBeat ? phase : unitsPerBeat - phase;
                constexpr uint16_t segmentWidth = halfBeat / 16;
                const uint8_t index = distance / segmentWidth;
                if (index == 16) {
                    return levels[index];
                }
                const uint16_t offset = distance % segmentWidth;
                const uint8_t rise = levels[index + 1] - levels[index];
                return levels[index] + (uint32_t(rise) * offset) / segmentWidth;
            }
            return 255;
        }

    }

    // U:1 Full strip (Steady), U:2 Full strip blink (Blink), U:3 Full strip pulse (Pulse).
    void renderFullStripLight(Brightness brightness, Pixel color, uint16_t phase,
                              Pixel* pixels, size_t count) {
        const uint8_t level = intensity(brightness, phase);
        const Pixel output = scaleColor(color, level);
        for (size_t i = 0; i < count; ++i) {
            pixels[i] = output;
        }
    }

}
