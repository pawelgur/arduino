#include <animations/DoubleFadedMovingLines.h>
#include <animations/FadingLines.h>
#include <animations/FullStripLight.h>
#include <animations/MovingLine.h>
#include <InputFilters.h>
#include <StripController.h>
#include <unity.h>

namespace {

    using strip::Command;
    using strip::Controller;
    using strip::Group;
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

    // Steady and blink are distinct animations, and * leaves their playback alone.
    void testFullStripSelection() {
        Controller controller;
        assertFill(controller, 0, orange);
        controller.apply({Command::ToggleVariation, 1}, 200);
        assertFill(controller, 300, orange);
        controller.apply({Command::SelectAnimation, 2}, 300);
        assertFill(controller, 549, orange);
        controller.apply({Command::ToggleVariation, 1}, 550);
        assertFill(controller, 550, black);
        assertFill(controller, 800, orange);
        controller.apply(Command::PreviousAnimation, 1000);
        assertFill(controller, 1300, orange);
    }

    // Changing tempo halfway through the beat preserves phase and clamps both limits.
    void testLiveTempo() {
        Controller controller;
        controller.apply({Command::SelectAnimation, 2}, 0);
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
        controller.apply({Command::SelectAnimation, 2}, 0);
        TEST_ASSERT_EQUAL_UINT16(1000, controller.tempoLimit());
        controller.setTempo(controller.tempoLimit(), 0);
        for (uint32_t beat = 0; beat < 5; ++beat) {
            const uint32_t start = beat * 60;
            const uint32_t firstOnFrame = ((start + 24) / 25) * 25;
            const uint32_t firstOffFrame = ((start + 30 + 24) / 25) * 25;
            assertFill(controller, firstOnFrame, orange);
            assertFill(controller, firstOffFrame, black);
        }
        controller.apply({Command::SelectAnimation, 3}, 300);
        TEST_ASSERT_EQUAL_UINT16(200, controller.tempoLimit());
        assertFill(controller, 450, orange);
    }

    // A lower playback limit leaves the saved group BPM available to faster animations.
    void testGroupTempoLimit() {
        Controller controller;
        controller.apply({Command::SelectAnimation, 2}, 0);
        controller.setTempo(600, 0);
        controller.apply({Command::SelectAnimation, 3}, 100);
        assertFill(controller, 250, orange);
        controller.apply({Command::SelectAnimation, 2}, 400);
        assertFill(controller, 449, orange);
        assertFill(controller, 450, black);
        assertFill(controller, 500, orange);
    }

    // Uncategorized animation 3 stays dark through the first eighth of a beat and peaks halfway.
    void testFullStripPulse() {
        Controller controller;
        controller.apply({Command::SelectAnimation, 3}, 0);
        controller.setTempo(10, 0);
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

    // Background lines share their BPM and the first Post-drop selection starts at 120 BPM.
    void testMovingLineControls() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 100);
        controller.apply({Command::SelectAnimation, 7}, 100);
        controller.render(350, frame, frameSize);
        assertLine(frame, frameSize, 10, 20);
        controller.setTempo(60, 350);
        controller.render(849, frame, frameSize);
        assertLine(frame, frameSize, 19, 20);
        controller.render(850, frame, frameSize);
        assertLine(frame, frameSize, 0, 18);
        controller.apply({Command::SelectAnimation, 3}, 850);
        controller.render(1350, frame, frameSize);
        assertLine(frame, frameSize, 2, 20);
        controller.apply(Command::forGroup(Group::PostDrop), 1350);
        TEST_ASSERT_EQUAL_UINT16(1000, controller.tempoLimit());
        assertFill(controller, 1600, black);
        controller.render(1850, frame, frameSize);
        assertLine(frame, frameSize, 10, 20);
    }

    // At a beat boundary the pattern shifts forward and starts a new tip at pixel zero.
    void testDoubleFadedLineMovement() {
        constexpr size_t count = 60;
        constexpr Pixel white{255, 255, 255};
        Pixel pixels[count];
        Pixel previous[count];
        const uint32_t boundaries[] = {500, 1000, 1500};
        for (const uint32_t boundary : boundaries) {
            strip::Playback time;
            time.advance(boundary - 1, 120);
            strip::renderDoubleFadedMovingLines(white, time, previous, count);
            time.advance(1, 120);
            strip::renderDoubleFadedMovingLines(white, time, pixels, count);
            for (size_t i = 1; i < count; ++i) {
                assertColor(previous[i - 1], pixels[i]);
            }
        }
        assertColor(black, previous[0]);
        assertColor({16, 16, 16}, pixels[0]);

        strip::Playback time;
        const uint32_t exitTimes[] = {474, 487, 500, 514, 528};
        const uint8_t exitLevels[] = {255, 143, 63, 16, 0};
        for (size_t i = 0; i < sizeof(exitLevels); ++i) {
            time.advance(exitTimes[i] - time.elapsedMs, 120);
            strip::renderDoubleFadedMovingLines(white, time, pixels, count);
            const uint8_t level = exitLevels[i];
            assertColor({level, level, level}, pixels[count - 1]);
        }
    }

    // A new tip enters once per beat throughout the 10–200 BPM range.
    void testDoubleFadedLineBeatEntry() {
        constexpr size_t count = 60;
        Pixel pixels[count];
        const uint16_t tempos[] = {strip::minBpm, 120, strip::maxPulseBpm};
        for (const uint16_t bpm : tempos) {
            Controller controller;
            controller.apply(Command::forGroup(Group::Background), 0);
            controller.setTempo(bpm, 0);
            const uint32_t beatMs = 60000UL / bpm;
            for (uint32_t start = 0; start <= beatMs; start += beatMs) {
                controller.render(start, pixels, count);
                assertColor({6, 2, 0}, pixels[0]);
                controller.render(start + beatMs / 2, pixels, count);
                assertColor(black, pixels[0]);
                controller.render(start + beatMs - 1, pixels, count);
                assertColor(black, pixels[0]);
            }
        }
    }

    // The 60-pixel strip has 17-pixel lines, 20-pixel gaps and three faded pixels per tip.
    void testDoubleFadedLineProfile() {
        constexpr Pixel white{255, 255, 255};
        constexpr size_t count = 60;
        constexpr size_t width = 17;
        constexpr size_t first = 21;
        const uint8_t tip[] = {16, 63, 143};
        Pixel pixels[count];
        strip::renderDoubleFadedMovingLines(white, {}, pixels, count);
        assertColor({16, 16, 16}, pixels[0]);
        for (size_t i = 1; i < first; ++i) {
            assertColor(black, pixels[i]);
        }
        for (size_t i = 0; i < (width + 1) / 2; ++i) {
            const uint8_t level = i < 3 ? tip[i] : 255;
            assertColor({level, level, level}, pixels[first + i]);
            assertColor({level, level, level}, pixels[first + width - 1 - i]);
        }
        assertColor(black, pixels[first + width]);
    }

    // A 26-pixel strip rounds the line width to seven pixels and the gap to nine.
    void testDoubleFadedLineStripSizes() {
        constexpr size_t count = 26;
        Pixel pixels[count];
        strip::renderDoubleFadedMovingLines(orange, {}, pixels, count);
        assertColor({24, 6, 0}, pixels[0]);
        for (size_t i = 1; i <= 9; ++i) {
            assertColor(black, pixels[i]);
        }
        assertColor({24, 6, 0}, pixels[10]);
        assertColor(orange, pixels[14]);
        assertColor({24, 6, 0}, pixels[16]);
        assertColor(black, pixels[17]);
        strip::renderDoubleFadedMovingLines(orange, {}, pixels, 1);
        assertColor(orange, pixels[0]);
        strip::renderDoubleFadedMovingLines(orange, {}, nullptr, 0);
    }

    // B:1 preserves phase on a tempo edit and clamps the standard 10–200 BPM range.
    void testDoubleFadedLineTempo() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        TEST_ASSERT_EQUAL_UINT16(200, controller.tempoLimit());
        controller.setTempo(60, 100);
        controller.render(130, frame, frameSize);
        assertColor({24, 6, 0}, frame[2]);
        assertColor(black, frame[3]);
        controller.render(131, frame, frameSize);
        assertColor({24, 6, 0}, frame[3]);
        assertColor(black, frame[4]);

        controller.setTempo(500, 150);
        controller.render(175, frame, frameSize);
        assertColor({24, 6, 0}, frame[4]);
        assertColor(black, frame[5]);
        controller.setTempo(0, 175);
        controller.render(944, frame, frameSize);
        assertColor({24, 6, 0}, frame[5]);
        assertColor(black, frame[6]);
        controller.render(945, frame, frameSize);
        assertColor({24, 6, 0}, frame[6]);
        assertColor(black, frame[7]);
    }

    // Remote digits select B:1, B:2 and B:7, and B:2 restarts each beat.
    void testBackgroundRemoteNavigation() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        Command command;
        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x07, command));  // 7
        controller.apply(command, 100);
        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x0D, command));  // #
        controller.apply(command, 100);
        controller.render(100, frame, frameSize);
        assertLine(frame, frameSize, 0, 18);

        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x46, command));  // 2
        controller.apply(command, 200);
        controller.render(200, frame, frameSize);
        assertLine(frame, frameSize, 9, 11);
        controller.render(450, frame, frameSize);
        assertColor(black, frame[9]);
        controller.render(700, frame, frameSize);
        assertLine(frame, frameSize, 9, 11);

        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x45, command));  // 1
        controller.apply(command, 700);
        controller.render(700, frame, frameSize);
        assertColor({24, 6, 0}, frame[0]);
        assertColor(black, frame[1]);

        controller.render(900, frame, frameSize);
        assertColor({24, 6, 0}, frame[5]);
        assertColor(black, frame[6]);
    }

    // Blackout fades a held B:1 frame while live playback continues underneath.
    void testDoubleFadedLineBlackout() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        controller.apply(Command::ToggleBlackout, 100);
        controller.render(350, frame, frameSize);
        assertColor({12, 3, 0}, frame[2]);
        assertColor(black, frame[3]);
        controller.apply(Command::ToggleBlackout, 350);
        controller.render(350, frame, frameSize);
        assertColor({24, 6, 0}, frame[9]);
        assertColor(black, frame[10]);
    }

    // Both line blinks use A1 for 60–1,000 flashes per minute while motion follows A0.
    void testBackgroundLineBlink() {
        constexpr uint16_t bpm = 120;
        constexpr Pixel flashOrange{192, 52, 0};
        strip::TempoKnob flashRateKnob{strip::minFlashRate};
        uint16_t flashRate;
        TEST_ASSERT_TRUE(flashRateKnob.read(0, strip::maxBlinkBpm, flashRate));
        TEST_ASSERT_EQUAL_UINT16(60, flashRate);
        TEST_ASSERT_TRUE(flashRateKnob.read(512, strip::maxBlinkBpm, flashRate));
        TEST_ASSERT_EQUAL_UINT16(530, flashRate);
        TEST_ASSERT_TRUE(flashRateKnob.read(1023, strip::maxBlinkBpm, flashRate));
        Command star;
        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x16, star));
        for (uint8_t number = 1; number <= 2; ++number) {
            Controller blinking;
            blinking.apply(Command::forGroup(Group::Background), 0);
            blinking.apply({Command::SelectAnimation, number}, 0);
            blinking.setTempo(bpm, 0);
            blinking.setFlashRate(flashRate, 0);

            const auto assertFrame = [&](uint32_t now, Pixel color) {
                strip::Playback time;
                time.advance(now, bpm);
                Pixel expected[frameSize];
                if (number == 1) {
                    strip::renderDoubleFadedMovingLines(color, time, expected, frameSize);
                } else {
                    strip::renderFadingLinesFromCenter(color, time.phase, expected, frameSize);
                }
                blinking.render(now, frame, frameSize);
                for (size_t i = 0; i < frameSize; ++i) {
                    assertColor(expected[i], frame[i]);
                }
            };

            blinking.apply(star, 35);
            assertFill(blinking, 45, black);
            for (uint32_t start = 60; start <= 300; start += 60) {
                assertFrame(start, flashOrange);
                assertFrame(start + 29, flashOrange);
                assertFill(blinking, start + 30, black);
            }

            blinking.apply(star, 350);
            assertFrame(350, orange);
        }
    }

    // One # press makes three unevenly spaced hits and rejoins the beat across clock rollover.
    void testDoubleFadedLineStutter() {
        constexpr size_t count = 60;
        constexpr uint32_t start = UINT32_MAX - 74;
        const uint16_t tempos[] = {strip::minBpm, strip::maxPulseBpm};
        const struct {
            uint32_t timeMs;
            int16_t phaseOffset;
        } samples[] = {{24, 0}, {25, 10000}, {89, 10000}, {90, -7500}, {179, -7500},
                       {180, 0}, {240, 0}, {290, 0}, {300, 0}, {700, 0}};
        Command hash;
        TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, 0x0D, hash));
        for (const uint16_t bpm : tempos) {
            Controller controller(start);
            controller.apply(Command::forGroup(Group::Background), start);
            controller.setTempo(bpm, start);
            Pixel pixels[count];
            Pixel expected[count];
            for (const auto& sample : samples) {
                const uint32_t now = start + sample.timeMs;
                if (sample.timeMs == 25) {
                    controller.apply(hash, now);
                }
                strip::Playback time;
                time.advance(sample.timeMs, bpm);
                time.phase = (int32_t(time.phase) + strip::unitsPerBeat + sample.phaseOffset) % strip::unitsPerBeat;
                strip::renderDoubleFadedMovingLines(orange, time, expected, count);
                controller.render(now, pixels, count);
                TEST_ASSERT_EQUAL_MEMORY(expected, pixels, sizeof(pixels));
            }
        }
    }

    // A rapid second press restarts the burst, which stays visible through a blink's dark interval.
    void testDoubleFadedLineStutterOverBlink() {
        constexpr Pixel flashOrange{192, 52, 0};
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        controller.apply({Command::ToggleVariation, 1}, 0);
        controller.setFlashRate(120, 0);
        const auto assertFrame = [&](uint32_t now, uint16_t phase) {
            strip::Playback time;
            time.phase = phase;
            Pixel expected[frameSize];
            strip::renderDoubleFadedMovingLines(flashOrange, time, expected, frameSize);
            controller.render(now, frame, frameSize);
            TEST_ASSERT_EQUAL_MEMORY(expected, frame, sizeof(frame));
        };

        const Command stutter{Command::ToggleVariation, 2};
        controller.apply(stutter, 210);
        assertFrame(210, 35200);
        assertFrame(275, 25500);
        controller.apply(stutter, 280);
        assertFrame(280, 43600);
        assertFrame(435, 52200);
        assertFrame(494, 59280);
        assertFill(controller, 495, black);
        assertFrame(500, 0);
    }

    // Blackout fades the visible stutter frame, then waking or reselecting resumes ordinary motion.
    void testDoubleFadedLineStutterReset() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        const Command stutter{Command::ToggleVariation, 2};
        controller.apply(stutter, 100);
        Pixel held[frameSize];
        controller.render(135, held, frameSize);
        controller.apply(Command::ToggleBlackout, 135);
        controller.apply(stutter, 159);
        controller.render(175, frame, frameSize);
        for (size_t i = 0; i < frameSize; ++i) {
            assertColor(strip::scaleColor(held[i], 235), frame[i]);
        }

        controller.apply(Command::ToggleBlackout, 180);
        strip::Playback time;
        time.advance(180, 120);
        Pixel expected[frameSize];
        strip::renderDoubleFadedMovingLines(orange, time, expected, frameSize);
        controller.render(180, frame, frameSize);
        TEST_ASSERT_EQUAL_MEMORY(expected, frame, sizeof(frame));

        controller.apply(stutter, 190);
        controller.apply({Command::SelectAnimation, 1}, 200);
        controller.render(200, frame, frameSize);
        assertColor({24, 6, 0}, frame[0]);
        assertColor(black, frame[1]);
    }

    // Live rate edits preserve the two phases, and blackout holds the visible flash frame.
    void testDoubleFadedLineFlashRateEdit() {
        constexpr Pixel flashOrange{192, 52, 0};
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        controller.apply({Command::ToggleVariation, 1}, 0);
        controller.setFlashRate(1500, 0);
        controller.setFlashRate(500, 15);
        controller.setTempo(200, 20);

        controller.render(44, frame, frameSize);
        assertColor(flashOrange, frame[12]);
        assertFill(controller, 45, black);
        assertFill(controller, 104, black);

        Pixel held[frameSize];
        controller.render(105, held, frameSize);
        assertColor(flashOrange, held[14]);
        controller.apply(Command::ToggleBlackout, 105);
        controller.setFlashRate(0, 170);
        controller.render(170, frame, frameSize);
        for (size_t i = 0; i < frameSize; ++i) {
            assertColor(strip::scaleColor(held[i], 222), frame[i]);
        }

        controller.apply(Command::ToggleBlackout, 170);
        assertFill(controller, 628, black);
        controller.render(629, frame, frameSize);
        assertColor(flashOrange, frame[10]);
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

    // The four groups wrap in both directions and start at animation 1 on first entry.
    void testGroupNavigation() {
        Controller controller;
        controller.apply(Command::NextGroup, 100);  // U → B
        controller.render(100, frame, frameSize);
        assertColor({24, 6, 0}, frame[0]);
        assertColor(black, frame[1]);
        controller.apply(Command::NextGroup, 200);  // B → P
        controller.render(200, frame, frameSize);
        assertColor(orange, frame[1]);
        assertColor(black, frame[2]);
        controller.apply(Command::NextGroup, 300);  // P → D
        TEST_ASSERT_EQUAL_UINT16(1000, controller.tempoLimit());
        controller.render(300, frame, frameSize);
        assertLine(frame, frameSize, 0, 18);
        controller.apply(Command::NextGroup, 400);  // D → U
        assertFill(controller, 400, orange);
        controller.apply(Command::NextGroup, 500);  // U → B
        controller.render(500, frame, frameSize);
        assertColor({24, 6, 0}, frame[0]);
        assertColor(black, frame[1]);
        controller.apply(Command::PreviousGroup, 600);  // B → U
        assertFill(controller, 600, orange);
    }

    // Both group buttons and IR navigation recall each group's most recent animation number.
    void testGroupRecall() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        controller.apply(Command::NextAnimation, 0);
        controller.apply(Command::NextAnimation, 0);
        controller.apply(Command::NextGroup, 50);
        controller.apply({Command::SelectAnimation, 3}, 50);
        Pixel randomSegments[frameSize];
        controller.render(50, randomSegments, frameSize);

        controller.apply(Command::PreviousGroup, 100);
        controller.render(350, frame, frameSize);
        assertLine(frame, frameSize, 2, 20);
        controller.apply(Command::NextGroup, 400);
        controller.render(400, frame, frameSize);
        TEST_ASSERT_EQUAL_MEMORY(randomSegments, frame, sizeof(frame));
        controller.apply(Command::forGroup(Group::Background), 450);
        controller.render(700, frame, frameSize);
        assertLine(frame, frameSize, 2, 20);
    }

    // Group navigation recalls the animation and BPM despite a different knob position.
    void testGroupTempoRecall() {
        Controller controller;
        strip::TempoKnob knob;
        uint16_t bpm = 0;
        controller.apply({Command::SelectAnimation, 2}, 0);
        TEST_ASSERT_TRUE(knob.read(610, controller.tempoLimit(), bpm));
        TEST_ASSERT_EQUAL_UINT16(600, bpm);
        controller.setTempo(bpm, 0);

        controller.apply(Command::NextGroup, 100);
        controller.apply({Command::SelectAnimation, 7}, 100);
        TEST_ASSERT_FALSE(knob.read(610, controller.tempoLimit(), bpm));
        TEST_ASSERT_TRUE(knob.read(269, controller.tempoLimit(), bpm));
        TEST_ASSERT_EQUAL_UINT16(60, bpm);
        controller.setTempo(bpm, 100);
        controller.render(600, frame, frameSize);
        assertLine(frame, frameSize, 10, 20);

        controller.apply(Command::PreviousGroup, 600);
        TEST_ASSERT_FALSE(knob.read(271, controller.tempoLimit(), bpm));
        assertFill(controller, 649, orange);
        assertFill(controller, 650, black);
        assertFill(controller, 700, orange);

        controller.apply(Command::forGroup(Group::Background), 750);
        TEST_ASSERT_FALSE(knob.read(269, controller.tempoLimit(), bpm));
        controller.render(1250, frame, frameSize);
        assertLine(frame, frameSize, 10, 20);
    }

    // Animation arrows wrap within one group and invalid digits preserve playback.
    void testAnimationNavigation() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 10);
        controller.apply(Command::PreviousAnimation, 20);
        controller.render(20, frame, frameSize);
        assertLine(frame, frameSize, 0, 18);
        TEST_ASSERT_EQUAL_UINT16(200, controller.tempoLimit());
        controller.apply(Command::NextAnimation, 30);
        controller.render(30, frame, frameSize);
        assertColor({24, 6, 0}, frame[0]);
        assertColor(black, frame[1]);
        controller.apply(Command::NextAnimation, 40);
        controller.render(40, frame, frameSize);
        assertLine(frame, frameSize, 9, 11);
        controller.apply({Command::SelectAnimation, 4}, 100);
        controller.apply({Command::SelectAnimation, 9}, 350);
        controller.render(350, frame, frameSize);
        assertColor(orange, frame[7]);
    }

    // Blackout holds the visible blink frame through rollover and playback continues underneath.
    void testBlackoutFade() {
        const uint32_t start = UINT32_MAX - 99;
        Controller controller(start);
        controller.apply({Command::SelectAnimation, 2}, start);
        controller.apply(Command::ToggleBlackout, start);
        assertFill(controller, start, orange);
        assertFill(controller, start + 250, {48, 13, 0});
        assertFill(controller, start + 375, {24, 7, 0});
        assertFill(controller, start + 500, black);
        assertFill(controller, start + 625, black);
        controller.apply(Command::ToggleBlackout, start + 750);
        assertFill(controller, start + 750, black);
        assertFill(controller, start + 1000, orange);
    }

    // Instant blackout preserves beat phase and can also cancel a remote fade.
    void testInstantBlackout() {
        Controller controller;
        controller.apply({Command::SelectAnimation, 2}, 0);
        assertFill(controller, 100, orange);
        controller.apply(Command::ToggleBlackoutInstantly, 100);
        assertFill(controller, 100, black);
        assertFill(controller, 500, black);
        controller.apply(Command::ToggleBlackoutInstantly, 575);
        assertFill(controller, 575, orange);
        assertFill(controller, 750, black);

        controller.apply(Command::ToggleBlackout, 1000);
        assertFill(controller, 1100, {77, 21, 0});
        controller.apply(Command::ToggleBlackoutInstantly, 1100);
        assertFill(controller, 1100, orange);
    }

    // A second press cancels the fade and restores the current variation and beat phase.
    void testBlackoutAndWake() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        controller.apply({Command::SelectAnimation, 4}, 0);
        controller.apply({Command::ToggleVariation, 1}, 0);
        controller.apply(Command::ToggleBlackout, 100);
        controller.apply({Command::ToggleVariation, 1}, 150);
        controller.apply({Command::SelectAnimation, 8}, 200);
        controller.apply(Command::ToggleBlackout, 250);
        controller.render(250, frame, frameSize);
        assertColor(orange, frame[12]);
        assertColor(black, frame[7]);
        controller.apply(Command::ToggleBlackout, 275);
        controller.apply(Command::NextAnimation, 300);
        controller.render(300, frame, frameSize);
        assertLine(frame, frameSize, 9, 11);
        controller.apply(Command::ToggleBlackout, 400);
        controller.apply({Command::SelectAnimation, 3}, 500);
        controller.render(500, frame, frameSize);
        assertLine(frame, frameSize, 0, 18);
        controller.apply(Command::ToggleBlackout, 600);
        controller.apply(Command::forGroup(Group::Uncategorized), 700);
        assertFill(controller, 700, orange);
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

    // The lines grow from four center pixels, then ease from 14 to eight pixels before clipping out.
    void testFadingLinesFromCenter() {
        constexpr size_t count = 60;
        constexpr size_t half = count / 2;
        constexpr Pixel white{255, 255, 255};
        constexpr uint8_t fade[] = {10, 41, 92, 163};
        const struct {
            uint16_t phase;
            size_t start;
            size_t end;
        } frames[] = {
            {0, 0, 2}, {10000, 0, 8}, {20000, 0, 14}, {21500, 1, 15},
            {26500, 4, 18}, {28000, 6, 19}, {33000, 10, 22}, {38000, 14, 25},
            {41000, 17, 27}, {42500, 19, 28}, {46000, 22, 30}, {49000, 24, 32},
            {58000, 29, 37}, {59999, 30, 38}
        };
        Pixel pixels[count];
        for (const auto& expected : frames) {
            strip::renderFadingLinesFromCenter(white, expected.phase, pixels, count);
            for (size_t radius = 0; radius < half; ++radius) {
                uint8_t level = 0;
                if (radius >= expected.start && radius < expected.end) {
                    const size_t fromTip = expected.end - 1 - radius;
                    if (expected.phase == 0) {
                        level = fromTip == 0 ? 63 : 255;
                    } else {
                        level = fromTip < sizeof(fade) ? fade[fromTip] : 255;
                    }
                }
                assertColor({level, level, level}, pixels[half - 1 - radius]);
                assertColor({level, level, level}, pixels[half + radius]);
            }
        }
    }

    // Odd strips share one center pixel, longer strips scale the shortening, and a single pixel clips out.
    void testFadingLinesFromCenterStripSizes() {
        Pixel pixels[100];
        strip::renderFadingLinesFromCenter(orange, 0, pixels, 27);
        assertLine(pixels, 27, 13, 14);

        strip::renderFadingLinesFromCenter(orange, 20500, pixels, 27);
        assertColor(black, pixels[13]);
        assertColor(orange, pixels[12]);
        assertColor(orange, pixels[9]);
        assertColor({43, 12, 0}, pixels[8]);
        assertColor({11, 3, 0}, pixels[7]);
        assertColor(black, pixels[6]);
        for (size_t i = 0; i < 13; ++i) {
            assertColor(pixels[i], pixels[26 - i]);
        }

        // On 100 pixels, each 23-pixel line has shortened to 14 pixels at the edge.
        strip::renderFadingLinesFromCenter(orange, 46000, pixels, 100);
        assertColor({2, 0, 0}, pixels[0]);
        assertColor(orange, pixels[13]);
        assertColor(black, pixels[14]);

        strip::renderFadingLinesFromCenter(orange, 0, pixels, 1);
        assertColor(orange, pixels[0]);
        strip::renderFadingLinesFromCenter(orange, 59999, pixels, 1);
        assertColor(black, pixels[0]);
        strip::renderFadingLinesFromCenter(orange, 0, nullptr, 0);
    }

    // Fading lines cycles directions and each Center fades motion has its own number.
    void testFadingLineControls() {
        Controller controller;
        controller.apply(Command::forGroup(Group::Background), 0);
        controller.apply({Command::SelectAnimation, 4}, 0);
        controller.setTempo(60, 0);
        controller.render(500, frame, frameSize);
        TEST_ASSERT_EQUAL_UINT16(150, controller.tempoLimit());
        assertColor(orange, frame[7]);
        controller.apply({Command::ToggleVariation, 1}, 500);
        controller.render(500, frame, frameSize);
        assertColor(orange, frame[12]);
        controller.apply({Command::ToggleVariation, 1}, 500);
        controller.render(500, frame, frameSize);
        assertColor(orange, frame[7]);
        controller.apply({Command::ToggleVariation, 1}, 500);
        controller.apply(Command::NextGroup, 500);
        controller.apply(Command::PreviousGroup, 500);
        controller.render(1000, frame, frameSize);
        assertColor(orange, frame[7]);

        controller.apply({Command::SelectAnimation, 5}, 1000);
        controller.render(1000, frame, frameSize);
        assertLine(frame, frameSize, 9, 11);
        TEST_ASSERT_EQUAL_UINT16(200, controller.tempoLimit());
        controller.render(1500, frame, frameSize);
        assertColor(orange, frame[4]);
        controller.apply({Command::ToggleVariation, 1}, 1500);
        controller.render(1500, frame, frameSize);
        assertColor(orange, frame[4]);

        controller.apply({Command::SelectAnimation, 6}, 1500);
        controller.apply({Command::ToggleVariation, 1}, 2000);
        controller.render(2000, frame, frameSize);
        assertColor(orange, frame[0]);
        assertColor(orange, frame[frameSize - 1]);
    }

    // Rollover and sparse sampling yield the same phase as frequent updates.
    void testClockRolloverAndSkippedFrames() {
        const uint32_t start = UINT32_MAX - 99;
        Controller controller(start);
        controller.apply({Command::SelectAnimation, 2}, start);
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

    // The legacy NEC remote maps all 16 active keys and ignores OK and other addresses.
    void testRemoteButtonMapping() {
        const struct {
            uint8_t button;
            Command expected;
        } keys[] = {
            {0x18, Command::PreviousGroup}, {0x52, Command::NextGroup},
            {0x08, Command::PreviousAnimation}, {0x5A, Command::NextAnimation},
            {0x16, {Command::ToggleVariation, 1}}, {0x0D, {Command::ToggleVariation, 2}},
            {0x19, Command::ToggleBlackout},
            {0x45, {Command::SelectAnimation, 1}}, {0x46, {Command::SelectAnimation, 2}},
            {0x47, {Command::SelectAnimation, 3}}, {0x44, {Command::SelectAnimation, 4}},
            {0x40, {Command::SelectAnimation, 5}}, {0x43, {Command::SelectAnimation, 6}},
            {0x07, {Command::SelectAnimation, 7}}, {0x15, {Command::SelectAnimation, 8}},
            {0x09, {Command::SelectAnimation, 9}}
        };
        Command command;
        for (const auto& key : keys) {
            TEST_ASSERT_TRUE(strip::mapRemoteButton(0x00, key.button, command));
            TEST_ASSERT_EQUAL_UINT8(key.expected.type, command.type);
            TEST_ASSERT_EQUAL_UINT8(key.expected.selection, command.selection);
        }
        TEST_ASSERT_FALSE(strip::mapRemoteButton(0x00, 0x1C, command));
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
        TEST_ASSERT_FALSE(knob.read(1023, strip::maxBlinkBpm, bpm));
        TEST_ASSERT_TRUE(knob.read(1019, strip::maxBlinkBpm, bpm));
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
    RUN_TEST(testFullStripSelection);
    RUN_TEST(testLiveTempo);
    RUN_TEST(testFastBlink);
    RUN_TEST(testGroupTempoLimit);
    RUN_TEST(testFullStripPulse);
    RUN_TEST(testGroupNavigation);
    RUN_TEST(testGroupRecall);
    RUN_TEST(testGroupTempoRecall);
    RUN_TEST(testAnimationNavigation);
    RUN_TEST(testBlackoutFade);
    RUN_TEST(testInstantBlackout);
    RUN_TEST(testBlackoutAndWake);
    RUN_TEST(testFadingSegments);
    RUN_TEST(testCenterFades);
    RUN_TEST(testFadingLinesFromCenter);
    RUN_TEST(testFadingLinesFromCenterStripSizes);
    RUN_TEST(testFadingLineControls);
    RUN_TEST(testMovingLineControls);
    RUN_TEST(testDoubleFadedLineMovement);
    RUN_TEST(testDoubleFadedLineBeatEntry);
    RUN_TEST(testDoubleFadedLineProfile);
    RUN_TEST(testDoubleFadedLineStripSizes);
    RUN_TEST(testDoubleFadedLineTempo);
    RUN_TEST(testBackgroundRemoteNavigation);
    RUN_TEST(testDoubleFadedLineBlackout);
    RUN_TEST(testBackgroundLineBlink);
    RUN_TEST(testDoubleFadedLineStutter);
    RUN_TEST(testDoubleFadedLineStutterOverBlink);
    RUN_TEST(testDoubleFadedLineStutterReset);
    RUN_TEST(testDoubleFadedLineFlashRateEdit);
    RUN_TEST(testBlinkingSweepFrames);
    RUN_TEST(testOscillatingLineBounds);
    RUN_TEST(testClockRolloverAndSkippedFrames);
    RUN_TEST(testRenderBoundsAndColor);
    RUN_TEST(testButtonDebounce);
    RUN_TEST(testRemoteButtonMapping);
    RUN_TEST(testKnobMapping);
    return UNITY_END();
}
