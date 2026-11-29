#include "BeatFlashes.h"

namespace strip {

    namespace {

        constexpr Pixel black{0, 0, 0};

        uint32_t beatSeed(uint32_t seed, uint32_t beat) {
            // Mix the beat once so adjacent beats start unrelated random sequences.
            uint32_t value = seed + beat;
            value ^= value >> 16;
            value *= 0x85ebca6bU;
            value ^= value >> 13;
            value *= 0xc2b2ae35U;
            value ^= value >> 16;
            return value == 0 ? 1 : value;
        }

        void renderSegments(size_t width, size_t period, size_t offset, Pixel color,
                            Pixel* pixels, size_t count) {
            size_t position = offset == 0 ? 0 : period - offset;
            for (size_t i = 0; i < count; ++i) {
                pixels[i] = position < width ? color : black;
                if (++position == period) {
                    position = 0;
                }
            }
        }

    }

    // P:1 Blinking segments (alternating) uses Alternating and NarrowAlternating.
    // P:2 Random flash pixels uses Scattered. P:3 Random flash segments uses RandomLines.
    // D:2 Blinking segments (moving) uses Forward and Reverse.
    void renderBeatFlashes(FlashPattern pattern, Pixel color, uint32_t seed, const Playback& playback,
                           Pixel* pixels, size_t count) {
        if (playback.phase >= unitsPerBeat / 2) {
            for (size_t i = 0; i < count; ++i) {
                pixels[i] = black;
            }
            return;
        }

        const uint32_t beat = playback.wholeBeats;
        switch (pattern) {
            case FlashPattern::Forward:
                renderSegments(7, 13, beat % 13, color, pixels, count);
                break;
            case FlashPattern::Reverse:
                renderSegments(7, 13, (13 - beat % 13) % 13, color, pixels, count);
                break;
            case FlashPattern::Alternating: {
                const size_t width = count >= 8 ? count / 8 : 1;
                renderSegments(width, 2 * width, (beat % 2) * width, color, pixels, count);
                break;
            }
            case FlashPattern::NarrowAlternating:
                renderSegments(4, 12, (beat % 2) * 6, color, pixels, count);
                break;
            case FlashPattern::RandomLines:
                renderSegments(8, 18, beatSeed(seed, beat) % 18, color, pixels, count);
                break;
            case FlashPattern::Scattered: {
                uint32_t state = beatSeed(seed, beat);
                for (size_t i = 0; i < count; ++i) {
                    // xorshift32 draws one sample per pixel. Restarting from the beat seed
                    // reproduces the same mask regardless of how often frames are rendered.
                    state ^= state << 13;
                    state ^= state >> 17;
                    state ^= state << 5;
                    pixels[i] = state < UINT32_MAX / 3 ? color : black;
                }
                break;
            }
        }
    }

}
