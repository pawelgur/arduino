#pragma once

#include <stdint.h>
#include <stddef.h>

namespace strip {

    constexpr uint16_t unitsPerBeat = 60000;

    // Include the starting phase and the beat units in the elapsed partial minute.
    constexpr uint32_t advanceBeatUnits(uint16_t phase, uint32_t deltaMs, uint16_t bpm) {
        return phase + (deltaMs % unitsPerBeat) * bpm;
    }

    size_t oscillatingPosition(uint16_t phase, size_t travel);

    struct Playback {
        uint32_t elapsedMs = 0;
        uint32_t wholeBeats = 0;
        uint16_t phase = 0;  // One millisecond at one BPM advances one phase unit.

        void advance(uint32_t deltaMs, uint16_t bpm);
    };

}
