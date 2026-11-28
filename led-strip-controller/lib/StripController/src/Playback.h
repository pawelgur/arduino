#pragma once

#include <stdint.h>
#include <stddef.h>

namespace strip {

    constexpr uint16_t unitsPerBeat = 60000;

    size_t oscillatingPosition(uint16_t phase, size_t travel);

    struct Playback {
        uint32_t elapsedMs = 0;
        uint32_t wholeBeats = 0;
        uint16_t phase = 0;  // One millisecond at one BPM advances one phase unit.

        void advance(uint32_t deltaMs, uint16_t bpm);
    };

}
