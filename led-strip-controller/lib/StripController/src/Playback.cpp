#include "Playback.h"

namespace strip {

    size_t oscillatingPosition(uint16_t phase, size_t travel) {
        constexpr uint16_t halfBeat = unitsPerBeat / 2;
        const uint16_t distance = phase < halfBeat ? phase : unitsPerBeat - phase;

        // Smoothstep eases into both ends of the round trip. Scale 0..256 inclusively.
        const uint32_t x = uint32_t(distance) * 256 / halfBeat;
        const uint32_t eased = (x * x * (768 - 2 * x) + 32768) / 65536;
        return (travel * eased + 128) / 256;
    }

    void Playback::advance(uint32_t deltaMs, uint16_t bpm) {
        elapsedMs += deltaMs;
        // Split large gaps into whole minutes before multiplying on 32-bit targets.
        wholeBeats += (deltaMs / unitsPerBeat) * bpm;
        const uint32_t units = phase + (deltaMs % unitsPerBeat) * bpm;
        wholeBeats += units / unitsPerBeat;
        phase = units % unitsPerBeat;
    }

}
