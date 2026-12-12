#pragma once

#include "Playback.h"
#include "Pixel.h"
#include <stddef.h>

namespace strip {

    constexpr uint16_t minBpm = 10;
    constexpr uint16_t maxPulseBpm = 200;
    constexpr uint16_t maxBlinkBpm = 1000;
    constexpr uint16_t minFlashRate = 60;

    enum class Group : uint8_t { Background, PreDrop, PostDrop, Uncategorized, Count };

    struct Command {
        enum Type : uint8_t {
            PreviousGroup, NextGroup, SelectGroup,
            PreviousAnimation, NextAnimation, SelectAnimation, ToggleVariation,
            ToggleBlackout, ToggleBlackoutInstantly
        };

        Command() = default;
        constexpr Command(Type type, uint8_t selection = 0) : type(type), selection(selection) {}

        static constexpr Command forGroup(Group group) {
            return {SelectGroup, static_cast<uint8_t>(group)};
        }

        Type type;
        uint8_t selection;
    };

    class Controller {
    public:
        explicit Controller(uint32_t startMs = 0) : lastMs(startMs) {}

        void apply(Command command, uint32_t nowMs);
        uint16_t tempoLimit() const;
        void setTempo(uint16_t bpm, uint32_t nowMs);
        void setFlashRate(uint16_t flashesPerMinute, uint32_t nowMs);
        void render(uint32_t nowMs, Pixel* pixels, size_t count);

    private:
        static constexpr uint16_t defaultFlashRate = 600;

        struct GroupSelection {
            uint16_t bpm = 120;
            uint8_t animationIndex = 0;
        };

        void advanceTo(uint32_t nowMs);
        uint16_t clampTempo(uint16_t bpm) const;

        Playback playback;
        Playback blackoutFrame;
        uint32_t lastMs;
        uint16_t fadeRemainingMs = 0;
        uint16_t flashRate = defaultFlashRate;
        uint16_t flashPhase = 0;
        uint16_t blackoutFlashPhase = 0;
        uint8_t stutterRemainingMs = 0;
        uint8_t blackoutStutterRemainingMs = 0;
        uint8_t groupIndex = static_cast<uint8_t>(Group::Uncategorized);
        GroupSelection selections[static_cast<uint8_t>(Group::Count)]{};
        uint8_t variation = 0;
        bool off = false;
    };

}
