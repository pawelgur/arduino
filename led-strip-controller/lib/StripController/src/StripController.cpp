#include "StripController.h"
#include "animations/BeatFlashes.h"
#include "animations/DoubleFadedMovingLines.h"
#include "animations/FadingLines.h"
#include "animations/FullStripLight.h"
#include "animations/MovingLine.h"

namespace strip {

    namespace {

        enum class Renderer : uint8_t {
            MovingLine, FadingLines, BeatFlashes, FullStrip, DoubleFadedMovingLines, FadingLinesFromCenter
        };

        struct Animation {
            Renderer renderer;
            uint8_t firstMode;
            uint8_t variationCount;
            uint16_t maxBpm;
        };

        template<typename Mode>
        constexpr uint8_t mode(Mode value) {
            return static_cast<uint8_t>(value);
        }

        // Persistent variations occupy consecutive modes. B:1 also has a momentary # action.
        constexpr Animation background[] = {
            {Renderer::DoubleFadedMovingLines, mode(DoubleFadedLineMode::Steady), 2, maxPulseBpm},
            {Renderer::FadingLinesFromCenter, mode(DoubleFadedLineMode::Steady), 2, maxPulseBpm},
            {Renderer::MovingLine, mode(LineMotion::Oscillating), 1, maxPulseBpm},
            {Renderer::FadingLines, mode(FadeMotion::Forward), 2, 150},
            {Renderer::FadingLines, mode(FadeMotion::CenterOut), 1, maxPulseBpm},
            {Renderer::FadingLines, mode(FadeMotion::CenterOscillation), 1, maxPulseBpm},
            {Renderer::MovingLine, mode(LineMotion::Forward), 1, maxPulseBpm}
        };
        constexpr Animation preDrop[] = {
            {Renderer::BeatFlashes, mode(FlashPattern::Alternating), 2, maxBlinkBpm},
            {Renderer::BeatFlashes, mode(FlashPattern::Scattered), 1, maxBlinkBpm},
            {Renderer::BeatFlashes, mode(FlashPattern::RandomLines), 1, maxBlinkBpm}
        };
        constexpr Animation postDrop[] = {
            {Renderer::MovingLine, mode(LineMotion::Blinking), 1, maxBlinkBpm},
            {Renderer::BeatFlashes, mode(FlashPattern::Forward), 2, maxBlinkBpm}
        };
        constexpr Animation uncategorized[] = {
            {Renderer::FullStrip, mode(Brightness::Steady), 1, maxPulseBpm},
            {Renderer::FullStrip, mode(Brightness::Blink), 1, maxBlinkBpm},
            {Renderer::FullStrip, mode(Brightness::Pulse), 1, maxPulseBpm}
        };

        struct AnimationGroup {
            const Animation* animations;
            uint8_t count;
        };

        template<size_t N>
        constexpr AnimationGroup animationGroup(const Animation (&animations)[N]) {
            return {animations, N};
        }

        // Group enum order defines the remote's navigation order.
        constexpr AnimationGroup groups[] = {
            animationGroup(background), animationGroup(preDrop), animationGroup(postDrop),
            animationGroup(uncategorized)
        };
        constexpr uint8_t groupCount = sizeof(groups) / sizeof(groups[0]);
        static_assert(groupCount == static_cast<uint8_t>(Group::Count), "Each group needs a catalog entry");
        constexpr uint32_t flashSeed = 0x76ac218bU;
        constexpr size_t lineLength = 18;
        constexpr Pixel lightColor{96, 26, 0};
        constexpr Pixel lineBlinkColor{2 * lightColor.red, 2 * lightColor.green, 2 * lightColor.blue};
        constexpr uint16_t blackoutFadeMs = 500;

    }

    void Controller::advanceTo(uint32_t nowMs) {
        const uint32_t elapsedMs = nowMs - lastMs;
        if (elapsedMs == 0) {
            return;
        }
        playback.advance(elapsedMs, clampTempo(selections[groupIndex].bpm));
        flashPhase = advanceBeatUnits(flashPhase, elapsedMs, flashRate) % unitsPerBeat;
        fadeRemainingMs = elapsedMs < fadeRemainingMs ? fadeRemainingMs - elapsedMs : 0;
        stutterRemainingMs = elapsedMs < stutterRemainingMs ? stutterRemainingMs - elapsedMs : 0;
        lastMs = nowMs;
    }

    void Controller::apply(Command command, uint32_t nowMs) {
        advanceTo(nowMs);
        const auto& group = groups[groupIndex];
        auto& animationIndex = selections[groupIndex].animationIndex;
        switch (command.type) {
            case Command::PreviousGroup:
                groupIndex = (groupIndex + groupCount - 1) % groupCount;
                break;
            case Command::NextGroup:
                groupIndex = (groupIndex + 1) % groupCount;
                break;
            case Command::SelectGroup:
                if (command.selection >= groupCount) {
                    return;
                }
                groupIndex = command.selection;
                break;
            case Command::PreviousAnimation:
                animationIndex = (animationIndex + group.count - 1) % group.count;
                break;
            case Command::NextAnimation:
                animationIndex = (animationIndex + 1) % group.count;
                break;
            case Command::SelectAnimation:
                if (command.selection == 0 || command.selection > group.count) {
                    return;
                }
                animationIndex = command.selection - 1;
                break;
            case Command::ToggleVariation: {
                const uint8_t requested = command.selection;
                const auto& animation = group.animations[animationIndex];
                if (off || requested == 0) {
                    return;
                }
                if (animation.renderer == Renderer::DoubleFadedMovingLines && requested == 2) {
                    stutterRemainingMs = doubleFadedLineStutterMs;
                } else if (requested < animation.variationCount) {
                    variation = variation == requested ? 0 : requested;
                }
                return;
            }
            case Command::ToggleBlackout:
            case Command::ToggleBlackoutInstantly:
                off = !off;
                if (off && command.type == Command::ToggleBlackout) {
                    blackoutFrame = playback;
                    blackoutFlashPhase = flashPhase;
                    blackoutStutterRemainingMs = stutterRemainingMs;
                    fadeRemainingMs = blackoutFadeMs;
                } else {
                    fadeRemainingMs = 0;
                }
                stutterRemainingMs = 0;
                return;
        }
        variation = 0;
        off = false;
        fadeRemainingMs = 0;
        playback = Playback{};
        flashPhase = 0;
        stutterRemainingMs = 0;
    }

    uint16_t Controller::tempoLimit() const {
        return groups[groupIndex].animations[selections[groupIndex].animationIndex].maxBpm;
    }

    uint16_t Controller::clampTempo(uint16_t bpm) const {
        if (bpm < minBpm) {
            return minBpm;
        }
        const uint16_t limit = tempoLimit();
        return bpm > limit ? limit : bpm;
    }

    void Controller::setTempo(uint16_t bpm, uint32_t nowMs) {
        advanceTo(nowMs);
        selections[groupIndex].bpm = clampTempo(bpm);
    }

    void Controller::setFlashRate(uint16_t flashesPerMinute, uint32_t nowMs) {
        advanceTo(nowMs);
        if (flashesPerMinute < minFlashRate) {
            flashesPerMinute = minFlashRate;
        }
        flashRate = flashesPerMinute > maxBlinkBpm ? maxBlinkBpm : flashesPerMinute;
    }

    void Controller::render(uint32_t nowMs, Pixel* pixels, size_t count) {
        advanceTo(nowMs);
        if (off && fadeRemainingMs == 0) {
            renderFullStripLight(Brightness::Steady, {0, 0, 0}, playback.phase, pixels, count);
            return;
        }
        const auto& time = off ? blackoutFrame : playback;
        const auto& animation = groups[groupIndex].animations[selections[groupIndex].animationIndex];
        const uint8_t selectedMode = animation.firstMode + variation;
        switch (animation.renderer) {
            case Renderer::FullStrip:
                renderFullStripLight(static_cast<Brightness>(selectedMode), lightColor, time.phase, pixels, count);
                break;
            case Renderer::MovingLine:
                renderMovingLine(static_cast<LineMotion>(selectedMode), lineLength, lightColor, time, pixels, count);
                break;
            case Renderer::BeatFlashes:
                renderBeatFlashes(static_cast<FlashPattern>(selectedMode), lightColor, flashSeed, time, pixels, count);
                break;
            case Renderer::FadingLines:
                renderFadingLines(static_cast<FadeMotion>(selectedMode), lightColor, time.phase, pixels, count);
                break;
            case Renderer::FadingLinesFromCenter:
            case Renderer::DoubleFadedMovingLines: {
                const auto lineMode = static_cast<DoubleFadedLineMode>(selectedMode);
                const Pixel color = lineMode == DoubleFadedLineMode::Blink ? lineBlinkColor : lightColor;
                const uint16_t visibilityPhase = off ? blackoutFlashPhase : flashPhase;
                if (animation.renderer == Renderer::FadingLinesFromCenter) {
                    renderFadingLinesFromCenter(color, time.phase, pixels, count, lineMode, visibilityPhase);
                } else {
                    const uint8_t stutterMs = off ? blackoutStutterRemainingMs : stutterRemainingMs;
                    renderDoubleFadedMovingLines(color, time, pixels, count, lineMode, visibilityPhase, stutterMs);
                }
                break;
            }
        }
        if (off) {
            const uint8_t level = (uint32_t(fadeRemainingMs) * 255 + blackoutFadeMs / 2) / blackoutFadeMs;
            for (size_t i = 0; i < count; ++i) {
                pixels[i] = scaleColor(pixels[i], level);
            }
        }
    }

}
