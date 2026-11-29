#include "StripController.h"
#include "animations/BeatFlashes.h"
#include "animations/FadingLines.h"
#include "animations/FullStripLight.h"
#include "animations/MovingLine.h"

namespace strip {

    namespace {

        enum class Renderer : uint8_t { MovingLine, FadingLines, BeatFlashes, FullStrip };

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

        // Variations of an animation occupy consecutive modes in the renderer's enum.
        constexpr Animation background[] = {
            {Renderer::MovingLine, mode(LineMotion::Forward), 1, maxPulseBpm},
            {Renderer::MovingLine, mode(LineMotion::Oscillating), 1, maxPulseBpm},
            {Renderer::FadingLines, mode(FadeMotion::Forward), 2, 150},
            {Renderer::FadingLines, mode(FadeMotion::CenterOut), 1, maxPulseBpm},
            {Renderer::FadingLines, mode(FadeMotion::CenterOscillation), 1, maxPulseBpm}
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

    }

    void Controller::advanceTo(uint32_t nowMs) {
        playback.advance(nowMs - lastMs, tempo);
        lastMs = nowMs;
    }

    void Controller::apply(Command command, uint32_t nowMs) {
        advanceTo(nowMs);
        const auto& group = groups[groupIndex];
        auto& animationIndex = selectedAnimations[groupIndex];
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
            case Command::NextVariation:
                if (!off) {
                    variation = (variation + 1) % group.animations[animationIndex].variationCount;
                }
                return;
            case Command::ToggleBlackout:
                off = !off;
                return;
        }
        variation = 0;
        off = false;
        playback = Playback{};
        if (tempo > tempoLimit()) {
            tempo = tempoLimit();
        }
    }

    uint16_t Controller::tempoLimit() const {
        return groups[groupIndex].animations[selectedAnimations[groupIndex]].maxBpm;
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
        if (off) {
            renderFullStripLight(Brightness::Steady, {0, 0, 0}, playback.phase, pixels, count);
            return;
        }
        const auto& animation = groups[groupIndex].animations[selectedAnimations[groupIndex]];
        const uint8_t selectedMode = animation.firstMode + variation;
        switch (animation.renderer) {
            case Renderer::FullStrip:
                renderFullStripLight(static_cast<Brightness>(selectedMode), lightColor, playback.phase, pixels, count);
                break;
            case Renderer::MovingLine:
                renderMovingLine(static_cast<LineMotion>(selectedMode), lineLength, lightColor, playback, pixels, count);
                break;
            case Renderer::BeatFlashes:
                renderBeatFlashes(static_cast<FlashPattern>(selectedMode), lightColor, flashSeed, playback, pixels, count);
                break;
            case Renderer::FadingLines:
                renderFadingLines(static_cast<FadeMotion>(selectedMode), lightColor, playback.phase, pixels, count);
                break;
        }
    }

}
