#include <animations/FullStripLight.h>
#include <animations/FadingLines.h>
#include <animations/MovingLine.h>
#include <InputFilters.h>
#include <StripController.h>
#include <unity.h>

namespace {

    using strip::Command;
    using strip::Controller;
    using strip::Pixel;

    constexpr size_t frameSize = 20;
    Pixel frame[frameSize];

    void assertColor(Pixel expected, Pixel actual) {
        TEST_ASSERT_EQUAL_UINT8(expected.red, actual.red);
        TEST_ASSERT_EQUAL_UINT8(expected.green, actual.green);
        TEST_ASSERT_EQUAL_UINT8(expected.blue, actual.blue);
    }

    constexpr Pixel orange{96, 26, 0};
    constexpr Pixel black{0, 0, 0};

    void assertFill(Controller& controller, uint32_t nowMs, Pixel expected) {
        controller.render(nowMs, frame, frameSize);
        for (const auto pixel : frame) {
            assertColor(expected, pixel);
        }
    }

    // Startup is steady, blink follows the current beat, and variations wrap to steady.
    void testFullStripVariations() {
        Controller controller;
        assertFill(controller, 0, orange);
        controller.apply(Command::NextVariation, 249);
        assertFill(controller, 249, orange);
        assertFill(controller, 250, black);
        assertFill(controller, 500, orange);
        controller.apply(Command::NextVariation, 500);
        assertFill(controller, 500, black);
        assertFill(controller, 625, {3, 1, 0});
        assertFill(controller, 750, orange);
        assertFill(controller, 875, {3, 1, 0});
        controller.apply(Command::NextVariation, 875);
        assertFill(controller, 1000, orange);
    }

    // Changing tempo halfway through the beat preserves phase and clamps both limits.
    void testLiveTempo() {
        Controller controller;
        controller.apply(Command::NextVariation, 0);
        controller.setTempo(60, 250);
        assertFill(controller, 749, black);
        assertFill(controller, 750, orange);
        controller.setTempo(0, 750);
        assertFill(controller, 3749, orange);
        assertFill(controller, 3750, black);
        controller.setTempo(2000, 3750);
        assertFill(controller, 3779, black);
        assertFill(controller, 3780, orange);
    }

    // At maximum blink tempo each on/off interval appears at the 25 ms frame cadence.
    void testFastBlink() {
        Controller controller;
        controller.apply(Command::NextVariation, 0);
        TEST_ASSERT_EQUAL_UINT16(1000, controller.tempoLimit());
        controller.setTempo(controller.tempoLimit(), 0);
        for (uint32_t beat = 0; beat < 5; ++beat) {
            const uint32_t start = beat * 60;
            const uint32_t firstOnFrame = ((start + 24) / 25) * 25;
            const uint32_t firstOffFrame = ((start + 30 + 24) / 25) * 25;
            assertFill(controller, firstOnFrame, orange);
            assertFill(controller, firstOffFrame, black);
        }
        controller.apply(Command::NextVariation, 300);
        TEST_ASSERT_EQUAL_UINT16(200, controller.tempoLimit());
        assertFill(controller, 450, orange);
    }

    // At 10 BPM the pulse stays black through the first eighth, then peaks at half a beat.
    void testSlowPulse() {
        Controller controller;
        controller.setTempo(10, 0);
        controller.apply(Command::NextVariation, 0);
        controller.apply(Command::NextVariation, 0);
        assertFill(controller, 750, black);
        assertFill(controller, 1500, {3, 1, 0});
        assertFill(controller, 3000, orange);
        assertFill(controller, 4500, {3, 1, 0});
        assertFill(controller, 5250, black);
    }

    void assertLine(const Pixel* pixels, size_t count, size_t first, size_t end) {
        for (size_t i = 0; i < count; ++i) {
            assertColor(i >= first && i < end ? orange : black, pixels[i]);
        }
    }

    // The new preset clips at the last pixel, follows tempo edits, and cycles through all variations.
    void testMovingLineControls() {
        Controller controller;
        controller.apply(Command::NextPreset, 100);
        controller.render(350, frame, frameSize);
        assertLine(frame, frameSize, 10, 20);
        controller.setTempo(60, 350);
        controller.render(849, frame, frameSize);
        assertLine(frame, frameSize, 19, 20);
        controller.render(850, frame, frameSize);
        assertLine(frame, frameSize, 0, 18);
        controller.apply(Command::NextVariation, 1350);
        controller.render(1350, frame, frameSize);
        assertLine(frame, frameSize, 2, 20);
        controller.apply(Command::NextVariation, 1350);
        TEST_ASSERT_EQUAL_UINT16(1000, controller.tempoLimit());
        assertFill(controller, 1350, black);
        controller.render(1850, frame, frameSize);
        assertLine(frame, frameSize, 15, 20);
        controller.apply(Command::NextVariation, 1850);
        TEST_ASSERT_EQUAL_UINT16(200, controller.tempoLimit());
        controller.render(1850, frame, frameSize);
        assertLine(frame, frameSize, 0, 18);
    }

    // The documented eight-pixel sweep continues moving through the dark half of the beat.
    void testBlinkingSweepFrames() {
        strip::Playback time;
        Pixel pixels[8];
        const uint32_t times[] = {0, 125, 250, 500};
        const size_t starts[] = {0, 1, 0, 4};
        const size_t ends[] = {2, 3, 0, 6};
        for (size_t i = 0; i < 4; ++i) {
            time.advance(times[i] - time.elapsedMs, 120);
            strip::renderMovingLine(strip::LineMotion::Blinking, 2, orange, time, pixels, 8);
            assertLine(pixels, 8, starts[i], ends[i]);
        }
    }

    // Oscillation eases at the ends, fits oversized lines to the strip, and accepts empty views.
    void testOscillatingLineBounds() {
        strip::Playback time;
        const uint16_t phases[] = {0, 7500, 15000, 30000, 45000, 52500};
        const size_t starts[] = {0, 3, 8, 16, 8, 3};
        for (size_t i = 0; i < 6; ++i) {
            time.phase = phases[i];
            strip::renderMovingLine(strip::LineMotion::Oscillating, 4, orange, time, frame, frameSize);
            assertLine(frame, frameSize, starts[i], starts[i] + 4);
        }
        strip::renderMovingLine(strip::LineMotion::Oscillating, 18, orange, time, frame, 1);
        assertColor(orange, frame[0]);
        strip::renderMovingLine(strip::LineMotion::Oscillating, 0, orange, time, frame, frameSize);
        assertLine(frame, frameSize, 0, 0);
        strip::renderMovingLine(strip::LineMotion::Oscillating, 18, orange, time, nullptr, 0);
    }

    // Preset navigation wraps, resets local time and variation, and retains live tempo.
    void testPresetNavigation() {
        Controller controller;
        controller.setTempo(60, 0);
        controller.apply(Command::NextVariation, 0);
        controller.apply(Command::PreviousPreset, 875);
        assertFill(controller, 875, black);
        controller.apply(Command::NextVariation, 880);
        assertFill(controller, 880, black);
        // Moving backward from Off wraps through the four presets above Moving line.
        for (int i = 0; i < 5; ++i) {
            controller.apply(Command::PreviousPreset, 900);
        }
        controller.render(950, frame, frameSize);
        assertColor(black, frame[0]);
        assertColor(orange, frame[1]);
        assertColor(orange, frame[18]);
        assertColor(black, frame[19]);
        for (int i = 0; i < 5; ++i) {
            controller.apply(Command::NextPreset, 950);
        }
        assertFill(controller, 950, black);
        controller.apply(Command::NextPreset, 1000);
        assertFill(controller, 1500, orange);
        controller.apply(Command::NextVariation, 1500);
        assertFill(controller, 1999, black);
        assertFill(controller, 2000, orange);
    }

    // Two repeating heads advance one pitch per beat, with cubic tails mirrored in reverse.
    void testFadingSegments() {
        strip::Pixel pixels[28];
        const uint8_t tail[] = {255, 147, 76, 32, 9, 1};
        const strip::FadeMotion directions[] = {strip::FadeMotion::Forward, strip::FadeMotion::Reverse};
        for (auto direction : directions) {
            strip::renderFadingLines(direction, {255, 255, 255}, 30000, pixels, 28);
            for (size_t i = 0; i < 28; ++i) {
                const size_t distance = (7 + 14 - i % 14) % 14;
                const uint8_t level = distance < 6 ? tail[distance] : 0;
                const size_t index = direction == strip::FadeMotion::Forward ? i : 27 - i;
                assertColor({level, level, level}, pixels[index]);
            }
        }
        strip::renderFadingLines(strip::FadeMotion::Forward, orange, 0, pixels, 28);
        assertColor(orange, pixels[0]);
        assertColor(orange, pixels[14]);
        assertColor({55, 15, 0}, pixels[13]);
    }

    // Mirrored heads share a center on odd strips, split on even strips and reach both ends.
    void testCenterFades() {
        Pixel pixels[9];
        for (size_t count = 8; count <= 9; ++count) {
            strip::renderFadingLines(strip::FadeMotion::CenterOut, orange, 0, pixels, count);
            assertLine(pixels, count, (count - 1) / 2, count / 2 + 1);
            strip::renderFadingLines(strip::FadeMotion::CenterOut, orange, 59999, pixels, count);
            for (size_t i = 0; i < count; ++i) {
                assertColor(pixels[i], pixels[count - 1 - i]);
            }
            assertColor(orange, pixels[0]);
            assertColor({12, 3, 0}, pixels[1]);
            assertColor(black, pixels[2]);
        }
        strip::renderFadingLines(strip::FadeMotion::CenterOscillation, orange, 30000, pixels, 1);
        assertColor(orange, pixels[0]);
        strip::renderFadingLines(strip::FadeMotion::CenterOut, orange, 0, nullptr, 0);
    }

    // D10 wraps within each fading preset, and entering Center fades restarts in center-out.
    void testFadingLineControls() {
        Controller controller;
        controller.apply(Command::NextPreset, 0);
        controller.apply(Command::NextPreset, 0);
        controller.setTempo(60, 0);
        controller.render(500, frame, frameSize);
        TEST_ASSERT_EQUAL_UINT16(150, controller.tempoLimit());
        assertColor(orange, frame[7]);
        controller.apply(Command::NextVariation, 500);
        controller.render(500, frame, frameSize);
        assertColor(orange, frame[12]);
        controller.apply(Command::NextVariation, 500);
        controller.render(500, frame, frameSize);
        assertColor(orange, frame[7]);
        controller.apply(Command::NextPreset, 500);
        controller.render(500, frame, frameSize);
        assertLine(frame, frameSize, 9, 11);
        TEST_ASSERT_EQUAL_UINT16(200, controller.tempoLimit());
        controller.render(1000, frame, frameSize);
        assertColor(orange, frame[4]);
        controller.apply(Command::NextVariation, 1000);
        controller.render(1000, frame, frameSize);
        assertColor(orange, frame[0]);
        controller.apply(Command::NextVariation, 1000);
        controller.render(1000, frame, frameSize);
        assertColor(orange, frame[4]);
    }

    // Rollover and sparse sampling yield the same phase as frequent updates.
    void testClockRolloverAndSkippedFrames() {
        const uint32_t start = UINT32_MAX - 99;
        Controller controller(start);
        controller.apply(Command::NextVariation, start);
        assertFill(controller, 150, black);
        assertFill(controller, 400, orange);

        strip::Playback sparse;
        strip::Playback frequent;
        sparse.advance(60001, 119);
        for (unsigned i = 0; i < 60001; ++i) {
            frequent.advance(1, 119);
        }
        TEST_ASSERT_EQUAL_UINT32(119, sparse.wholeBeats);
        TEST_ASSERT_EQUAL_UINT16(119, sparse.phase);
        TEST_ASSERT_EQUAL_UINT32(sparse.wholeBeats, frequent.wholeBeats);
        TEST_ASSERT_EQUAL_UINT16(sparse.phase, frequent.phase);
        TEST_ASSERT_EQUAL_UINT32(sparse.elapsedMs, frequent.elapsedMs);
    }

    // Only pixels inside the supplied view change, including for empty and one-pixel views.
    void testRenderBoundsAndColor() {
        Pixel pixels[] = {orange, orange, orange};
        strip::renderFullStripLight(strip::Brightness::Pulse, {255, 0, 128}, 15000, pixels + 1, 1);
        assertColor(orange, pixels[0]);
        assertColor({7, 0, 4}, pixels[1]);
        assertColor(orange, pixels[2]);
        Controller controller;
        controller.render(0, nullptr, 0);
    }

    // A held or bouncing switch emits one press until a debounced release.
    void testButtonDebounce() {
        strip::Button button;
        TEST_ASSERT_FALSE(button.pressed(true, 0));
        TEST_ASSERT_FALSE(button.pressed(false, 5));
        TEST_ASSERT_FALSE(button.pressed(true, 8));
        TEST_ASSERT_FALSE(button.pressed(true, 27));
        TEST_ASSERT_TRUE(button.pressed(true, 28));
        TEST_ASSERT_FALSE(button.pressed(true, 500));
        TEST_ASSERT_FALSE(button.pressed(false, 501));
        TEST_ASSERT_FALSE(button.pressed(false, 521));
        TEST_ASSERT_FALSE(button.pressed(true, 525));
        TEST_ASSERT_TRUE(button.pressed(true, 545));
    }

    // The legacy remote maps only Left, Right, and OK at its NEC address.
    void testRemoteButtonMapping() {
        Command command;
        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x08, command));
        TEST_ASSERT_TRUE(command == Command::PreviousPreset);
        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x5A, command));
        TEST_ASSERT_TRUE(command == Command::NextPreset);
        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x1C, command));
        TEST_ASSERT_TRUE(command == Command::NextVariation);
        TEST_ASSERT_FALSE(strip::mapRemoteButton(0x00, 0x18, command));
        TEST_ASSERT_FALSE(strip::mapRemoteButton(0x01, 0x08, command));
    }

    // The knob accepts its initial position, filters jitter and reaches both endpoints.
    void testKnobMapping() {
        strip::TempoKnob knob;
        uint16_t bpm = 0;
        TEST_ASSERT_TRUE(knob.read(512, strip::maxPulseBpm, bpm));
        TEST_ASSERT_EQUAL_UINT16(105, bpm);
        TEST_ASSERT_FALSE(knob.read(514, strip::maxPulseBpm, bpm));
        TEST_ASSERT_TRUE(knob.read(1022, strip::maxPulseBpm, bpm));
        TEST_ASSERT_TRUE(knob.read(1023, strip::maxPulseBpm, bpm));
        TEST_ASSERT_EQUAL_UINT16(200, bpm);
        TEST_ASSERT_TRUE(knob.read(1023, strip::maxBlinkBpm, bpm));
        TEST_ASSERT_EQUAL_UINT16(1000, bpm);
        TEST_ASSERT_TRUE(knob.read(0, strip::maxPulseBpm, bpm));
        TEST_ASSERT_EQUAL_UINT16(10, bpm);
    }

}

void setUp() {}
void tearDown() {}

int main() {
    UNITY_BEGIN();
    RUN_TEST(testFullStripVariations);
    RUN_TEST(testLiveTempo);
    RUN_TEST(testFastBlink);
    RUN_TEST(testSlowPulse);
    RUN_TEST(testPresetNavigation);
    RUN_TEST(testFadingSegments);
    RUN_TEST(testCenterFades);
    RUN_TEST(testFadingLineControls);
    RUN_TEST(testMovingLineControls);
    RUN_TEST(testBlinkingSweepFrames);
    RUN_TEST(testOscillatingLineBounds);
    RUN_TEST(testClockRolloverAndSkippedFrames);
    RUN_TEST(testRenderBoundsAndColor);
    RUN_TEST(testButtonDebounce);
    RUN_TEST(testRemoteButtonMapping);
    RUN_TEST(testKnobMapping);
    return UNITY_END();
}
