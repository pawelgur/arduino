#include <animations/BeatFlashes.h>
#include <StripController.h>
#include <unity.h>

namespace {

    using strip::FlashPattern;
    using strip::Pixel;
    constexpr Pixel color{11, 22, 33};

    template<size_t N>
    void assertFrame(FlashPattern pattern, uint32_t beat, uint16_t phase, const char (&mask)[N]) {
        strip::Playback time;
        time.wholeBeats = beat;
        time.phase = phase;
        Pixel pixels[N - 1];
        strip::renderBeatFlashes(pattern, color, 123, time, pixels, N - 1);
        for (size_t i = 0; i < N - 1; ++i) {
            const Pixel expected = mask[i] == '#' ? color : Pixel{0, 0, 0};
            TEST_ASSERT_EQUAL_UINT8(expected.red, pixels[i].red);
            TEST_ASSERT_EQUAL_UINT8(expected.green, pixels[i].green);
            TEST_ASSERT_EQUAL_UINT8(expected.blue, pixels[i].blue);
        }
    }

    // Segment steps wrap at each end of a repeat and the flash closes exactly at mid-beat.
    void testSegmentSteps() {
        assertFrame(FlashPattern::Forward, 0, 0, "#######......##");
        assertFrame(FlashPattern::Forward, 1, 29999, ".#######......#");
        assertFrame(FlashPattern::Forward, 1, 30000, "...............");
        assertFrame(FlashPattern::Reverse, 1, 0, "######......###");
        assertFrame(FlashPattern::Reverse, 13, 0, "#######......##");
    }

    // Both alternating layouts switch positions each beat, including on a one-pixel strip.
    void testAlternatingPositions() {
        assertFrame(FlashPattern::Alternating, 0, 0, "##..##..##..##..");
        assertFrame(FlashPattern::Alternating, 1, 0, "..##..##..##..##");
        assertFrame(FlashPattern::Alternating, 2, 0, "##..##..##..##..");
        assertFrame(FlashPattern::NarrowAlternating, 0, 0, "####........####");
        assertFrame(FlashPattern::NarrowAlternating, 1, 0, "......####......");
        assertFrame(FlashPattern::Alternating, 0, 0, "#");
        assertFrame(FlashPattern::Alternating, 1, 0, ".");
        strip::renderBeatFlashes(FlashPattern::Alternating, color, 123, strip::Playback{}, nullptr, 0);
    }

    // A seed reproduces each scattered mask even after skipped frames or a jump back in time.
    void testScatteredFlashes() {
        assertFrame(FlashPattern::Scattered, 0, 0, ".#.......#.#..###...#...");
        assertFrame(FlashPattern::Scattered, 37, 0, "#..#...#....#.#####..#..");
        assertFrame(FlashPattern::Scattered, 0, 29999, ".#.......#.#..###...#...");
        assertFrame(FlashPattern::Scattered, 0, 30000, "........................");
    }

    // Random lines share one offset per beat, keeping eight lit pixels and ten dark per repeat.
    void testRandomLineOffsets() {
        assertFrame(FlashPattern::RandomLines, 0, 29999, "##..........########....");
        assertFrame(FlashPattern::RandomLines, 0, 30000, "........................");
        assertFrame(FlashPattern::RandomLines, 1, 0, "#..........########.....");
    }

    // Physical preset and variation commands expose both flash presets at the fast blink limit.
    void testFlashControls() {
        strip::Controller controller;
        for (int i = 0; i < 4; ++i) {
            controller.apply(strip::Command::NextPreset, 0);
        }
        Pixel pixels[24];
        TEST_ASSERT_EQUAL_UINT16(1000, controller.tempoLimit());
        controller.setTempo(1000, 0);
        controller.render(30, pixels, 24);
        for (auto pixel : pixels) {
            TEST_ASSERT_EQUAL_UINT8(0, pixel.red);
        }
        const uint8_t firstLit[] = {1, 0, 3, 6, 1};
        for (auto expected : firstLit) {
            controller.render(60, pixels, 24);
            size_t i = 0;
            while (i < 24 && pixels[i].red == 0) {
                ++i;
            }
            TEST_ASSERT_EQUAL_UINT32(expected, i);
            controller.apply(strip::Command::NextVariation, 60);
        }
        controller.apply(strip::Command::NextPreset, 60);
        TEST_ASSERT_EQUAL_UINT16(1000, controller.tempoLimit());
        Pixel scattered[24];
        controller.render(60, scattered, 24);
        controller.apply(strip::Command::NextVariation, 60);
        controller.render(60, pixels, 24);
        size_t lit = 0;
        for (size_t i = 0; i < 18; ++i) {
            lit += pixels[i].red != 0;
        }
        TEST_ASSERT_EQUAL_UINT32(8, lit);
        controller.apply(strip::Command::NextVariation, 60);
        controller.render(60, pixels, 24);
        TEST_ASSERT_EQUAL_MEMORY(scattered, pixels, sizeof(pixels));
    }

}

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(testSegmentSteps);
    RUN_TEST(testAlternatingPositions);
    RUN_TEST(testScatteredFlashes);
    RUN_TEST(testRandomLineOffsets);
    RUN_TEST(testFlashControls);
    return UNITY_END();
}
