#pragma once

#include "Playback.h"
#include "Pixel.h"
#include <stddef.h>

namespace strip {

    constexpr uint16_t minBpm = 10;
    constexpr uint16_t maxPulseBpm = 200;
    constexpr uint16_t maxBlinkBpm = 1000;

    enum class Command { PreviousPreset, NextPreset, NextVariation };

    class Controller {
    public:
        explicit Controller(uint32_t startMs = 0) : lastMs(startMs) {}

        void apply(Command command, uint32_t nowMs);
        uint16_t tempoLimit() const;
        void setTempo(uint16_t bpm, uint32_t nowMs);
        void render(uint32_t nowMs, Pixel* pixels, size_t count);

    private:
        void advanceTo(uint32_t nowMs);

        Playback playback;
        uint32_t lastMs;
        uint16_t tempo = 120;
        uint8_t preset = 1;  // Start on Full-strip light, one step forward from Off.
        uint8_t variation = 0;
    };

}
