#pragma once

#include "StripController.h"
#include <stdint.h>

namespace strip {

    bool mapRemoteButton(uint16_t address, uint16_t button, Command& command);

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
        constexpr explicit TempoKnob(uint16_t minimum = minBpm) : minimum(minimum) {}

        // Accept the initial sample, then require knob movement even if the limit changes.
        bool read(uint16_t sample, uint16_t limit, uint16_t& bpm);

    private:
        uint16_t minimum;
        int16_t accepted = -1;
    };

}
