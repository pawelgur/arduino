#include "StripController.h"
#include "animations/BeatFlashes.h"
#include "animations/FadingLines.h"
#include "animations/FullStripLight.h"
#include "animations/MovingLine.h"

namespace strip {

    namespace {

        enum class Animation { Off, FullStripLight, MovingLine, FadingLines, CenterFades, BlinkingSegments, RandomFlashes };

        struct Preset {
            Animation animation;
            uint8_t variationCount;
        };

        constexpr Brightness lightVariations[] = {
            Brightness::Steady, Brightness::Blink, Brightness::Pulse
        };
        constexpr LineMotion lineVariations[] = {
            LineMotion::Forward, LineMotion::Oscillating, LineMotion::Blinking
        };
        constexpr FadeMotion fadeVariations[] = {
            FadeMotion::Forward, FadeMotion::Reverse
        };
        constexpr FadeMotion centerVariations[] = {
            FadeMotion::CenterOut, FadeMotion::CenterOscillation
        };
        constexpr FlashPattern segmentVariations[] = {
            FlashPattern::Forward, FlashPattern::Reverse, FlashPattern::Alternating, FlashPattern::NarrowAlternating
        };
        constexpr FlashPattern randomVariations[] = {FlashPattern::Scattered, FlashPattern::RandomLines};
        constexpr uint32_t flashSeed = 0x76ac218bU;
        constexpr size_t lineLength = 18;
        constexpr Preset presets[] = {
            {Animation::Off, 1},
            {Animation::FullStripLight, sizeof(lightVariations) / sizeof(lightVariations[0])},
            {Animation::MovingLine, sizeof(lineVariations) / sizeof(lineVariations[0])},
            {Animation::FadingLines, sizeof(fadeVariations) / sizeof(fadeVariations[0])},
            {Animation::CenterFades, sizeof(centerVariations) / sizeof(centerVariations[0])},
            {Animation::BlinkingSegments, sizeof(segmentVariations) / sizeof(segmentVariations[0])},
            {Animation::RandomFlashes, sizeof(randomVariations) / sizeof(randomVariations[0])}
        };
        constexpr uint8_t presetCount = sizeof(presets) / sizeof(presets[0]);
        constexpr Pixel lightColor{96, 26, 0};

    }

    void Controller::advanceTo(uint32_t nowMs) {
        playback.advance(nowMs - lastMs, tempo);
        lastMs = nowMs;
    }

    void Controller::apply(Command command, uint32_t nowMs) {
        advanceTo(nowMs);
        if (command == Command::NextVariation) {
            variation = (variation + 1) % presets[preset].variationCount;
        } else {
            const uint8_t offset = command == Command::NextPreset ? 1 : presetCount - 1;
            preset = (preset + offset) % presetCount;
            variation = 0;
            playback = Playback{};
        }
        if (tempo > tempoLimit()) {
            tempo = tempoLimit();
        }
    }

    uint16_t Controller::tempoLimit() const {
        if (presets[preset].animation == Animation::FullStripLight &&
            lightVariations[variation] == Brightness::Blink) {
            return maxBlinkBpm;
        }
        if (presets[preset].animation == Animation::MovingLine &&
            lineVariations[variation] == LineMotion::Blinking) {
            return maxBlinkBpm;
        }
        if (presets[preset].animation == Animation::BlinkingSegments ||
            presets[preset].animation == Animation::RandomFlashes) {
            return maxBlinkBpm;
        }
        if (presets[preset].animation == Animation::FadingLines) {
            return 150;
        }
        return maxPulseBpm;
    }

    void Controller::setTempo(uint16_t bpm, uint32_t nowMs) {
        advanceTo(nowMs);
        if (bpm < minBpm) {
            bpm = minBpm;
        }
        if (bpm > tempoLimit()) {
            bpm = tempoLimit();
        }
        tempo = bpm;
    }

    void Controller::render(uint32_t nowMs, Pixel* pixels, size_t count) {
        advanceTo(nowMs);
        switch (presets[preset].animation) {
            case Animation::Off:
                renderFullStripLight(Brightness::Steady, {0, 0, 0}, playback.phase, pixels, count);
                break;
            case Animation::FullStripLight:
                renderFullStripLight(lightVariations[variation], lightColor, playback.phase, pixels, count);
                break;
            case Animation::MovingLine:
                renderMovingLine(lineVariations[variation], lineLength, lightColor, playback, pixels, count);
                break;
            case Animation::BlinkingSegments:
                renderBeatFlashes(segmentVariations[variation], lightColor, flashSeed, playback, pixels, count);
                break;
            case Animation::RandomFlashes:
                renderBeatFlashes(randomVariations[variation], lightColor, flashSeed, playback, pixels, count);
                break;
            case Animation::CenterFades:
                renderFadingLines(centerVariations[variation], lightColor, playback.phase, pixels, count);
                break;
            case Animation::FadingLines:
                renderFadingLines(fadeVariations[variation], lightColor, playback.phase, pixels, count);
                break;
        }
    }

}
