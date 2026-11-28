#pragma once

#include <stdint.h>

namespace strip {

    class Button {
    public:
        bool pressed(bool down, uint32_t nowMs);

    private:
        uint32_t changedAt = 0;
        bool lastSample = false;
        bool stable = false;
    };

    class TempoKnob {
    public:
        // Accept the initial sample, then require movement outside the ADC deadband.
        bool read(uint16_t sample, uint16_t limit, uint16_t& bpm);

    private:
        int16_t accepted = -1;
        uint16_t previousLimit = 0;
    };

}
