# LED strip controller architecture

**Arduino Uno R3.** The controller drives one 60-pixel RGB strip and takes input from three buttons, an IR remote, and a tempo knob. A preset describes what to draw. The renderer turns that description and an explicit time into RGB pixels. The output adapter sends the frame to the strip. The same renderer can draw into a native test buffer or, later, a desktop preview.

### Available on the board

D8 and D9 cycle through **0 Off**, **1 Full-strip light**, **2 Moving line**, **3 Fading lines**, **4 Center fades**, **5 Blinking segments**, and **6 Random flashes**. Startup selects preset 1 in steady orange (RGB 96, 26, 0). On preset 1, D10 cycles through steady, 50% duty blink, and pulse. The A0 knob spans 10–1,000 BPM for blink and 10–200 BPM for pulse. A variation change immediately interprets the current knob position in the selected range. Each preset starts in its default variation. [Controller and preset table](lib/StripController/src/StripController.cpp) · [Full-strip renderer](lib/StripController/src/animations/FullStripLight.cpp) · [Board pins](src/Board.h)

On preset 2, D10 cycles through **forward sweep**, **oscillation**, and **blinking sweep**. Forward travels the length of the strip once per beat and clips on exit. Oscillation makes one eased round trip per beat with the entire 18-pixel line visible. Both use 10–200 BPM. Blinking sweep takes one second per pass while the knob sets its independent 10–1,000 BPM flash rate. [Moving-line renderer](lib/StripController/src/animations/MovingLine.cpp)

On preset 3, D10 toggles between **forward** and **reverse**. Forward and reverse move repeating six-pixel gradients with eight-pixel gaps, advancing one repeat per beat at 10–150 BPM.

On preset 4, D10 toggles between **center-out** (the default) and **center oscillation**. Both draw two mirrored heads with tails a quarter of the strip long. Center-out travels to the edges once per beat. Center oscillation makes an eased round trip per beat. Both use 10–200 BPM. Both presets use the legacy cubic brightness falloff. [Fading-lines renderer](lib/StripController/src/animations/FadingLines.cpp)

On preset 5, D10 cycles through **forward**, **reverse**, **alternating**, and **narrow alternating**. Forward and reverse step seven-pixel segments one pixel per beat across six-pixel gaps. Alternating swaps equal lit and dark blocks (seven pixels each on the 60-pixel strip). Narrow alternating shifts four-pixel segments by six pixels within a twelve-pixel repeat.

On preset 6, D10 toggles between **scattered pixels** (about one third lit) and **random lines** (eight pixels lit, ten dark, with one random offset for the strip). Both presets flash for the first half of each beat at 10–1,000 BPM. Re-entering Random flashes replays the sequence from its preset seed. [Beat-flash renderer](lib/StripController/src/animations/BeatFlashes.cpp)

### IR remote

Connect the 1838-style receiver module's signal output to **D7** and share ground with the Uno. The firmware expects the legacy 17-button remote's NEC address `0x00`. Left (`0x08`) selects the previous preset, Right (`0x5A`) selects the next preset, and OK (`0x1C`) selects the next variation. These are Arduino-IRremote's decoded command bytes. Holding a button triggers one selection. [Button mapping](lib/StripController/src/InputFilters.cpp) · [IR adapter](src/IrInput.cpp)

FastLED disables interrupts for about 1.8 ms when sending the 60-pixel WS2812 frame. If the IR receiver is capturing a message at a frame deadline, the loop skips that LED update and keeps polling inputs. The next frame uses the current playback time. [Arduino-IRremote guidance](https://github.com/Arduino-IRremote/Arduino-IRremote/tree/v4.7.1#problems-with-neopixels-fastled-etc)

## One frame from knob to strip

```mermaid
flowchart LR
    Inputs[Buttons, IR remote and tempo knob] -->|semantic commands| Control[Control state]
    Clock[Clock] --> Timing[Playback timing]
    Control -->|tempo and preset changes| Timing
    Control -->|animation and resolved parameters| Render[Renderer]
    Timing -->|time and beat phase| Render
    Render -->|logical RGB frame| Output[FastLED adapter]
    Output --> Strip[Physical strip]
```

| Part | Owns | Contract |
| --- | --- | --- |
| Input adapters | Pin reads, button debouncing, IR decoding, knob calibration and jitter filtering | Emit previous preset, next preset, next variation and set tempo commands. A held button produces one selection. |
| Control | A small table of built-in presets, current selection and validated live parameters | Resolve commands into one consistent set of values for a frame. Keep tempo within the active variation’s supported range. Choose a valid default at startup. |
| Playback timing | Previous timestamp, time within the preset, whole beats and fractional beat phase | Accept an explicit millisecond timestamp. Give all effects in a frame the same time sample. |
| Renderer | Pattern geometry, color and intensity calculations | Fill a caller-owned view of consecutive RGB pixels. Its length defines the drawable strip. Index zero is the logical start. Each channel is an unsigned byte. |
| Output adapter | Physical configuration, driver buffer, wire order and transmission | Accept a completed frame of the configured length and present it once. Logical red stays red regardless of the strip's wire order. |

The Arduino entry point wires these parts together. Poll controls on each loop, including between frames. Advance timing to the sampled instant under the previous tempo, then apply any input changes. At the next frame deadline, render the current state and present it. If rendering falls behind, skip missed presentations and draw the frame for the current time. The display interval is 25 ms. Input polling and beat progression have their own cadence.

Keep the control, timing and rendering functions in project libraries under `lib/`, buildable as ordinary C++. Keep Arduino pin access, `millis()`, FastLED setup and `show()` under `src/`. A caller-owned buffer and a few function calls suffice for these boundaries. The current project already exercises the central contract. [Moving-line renderer](lib/StripController/src/animations/MovingLine.cpp) · [Arduino entry point](src/main.cpp)

## Animations, presets and variations

An **animation** is a rendering function with typed parameters. A **preset** is a named entry you can select with the previous/next buttons. It chooses an animation, sets its defaults and lists the variations available on the third button. A **variation** is a named change to those parameters. This lets a person choose “Moving line → Blinking sweep” with two controls while the renderer receives a line width, motion rule, color and brightness behavior. Two presets can use the same function if both looks deserve direct access.

Use the legacy control layout. D8 selects the previous preset, D9 the next, D10 the next variation, and A0 sets tempo. Preset navigation wraps in both directions and starts the selected preset at its default variation. The variation button wraps within that preset. A preset with a single look ignores that button. Changing variation keeps beat phase and elapsed motion time, so switching from steady to blinking can land mid-flash. Changing presets restarts playback at the current knob tempo. [Legacy controls and animations](../old-led-strip/led-strip.ino)

| Preset | Variations or parameters | What the renderer computes |
| --- | --- | --- |
| Full-strip light | Steady, blink, pulse | One brightness for the whole strip. Blink switches between off and full intensity at the duty boundary. Pulse rises and falls smoothly over the beat. Either can use the same color and BPM. |
| Moving line | Forward sweep, oscillation, blinking sweep | One colored interval. The forward sweep clips at the far end. Oscillation eases between endpoints and keeps the whole line visible. The blinking sweep keeps moving during its dark interval. |
| Fading lines | Forward, reverse | Brightness falls with distance behind each moving head. In a paused frame, the gradient is still visible. This spatial falloff gives fading lines their own preset, separate from the full-strip pulse. |
| Center fades | Center-out, center oscillation | Two mirrored heads carry fading tails as they move between the center and the edges. |
| Blinking segments | Forward steps, reverse steps, alternating positions, narrow alternating positions | Repeat a line and gap. On each beat, move the offset and flash the segments. Stepping by a whole line width with equal line and gap widths gives the alternating legacy look. |
| Random flashes | Scattered pixels, equally spaced lines with random offset | Pick new positions from a seed and beat number. Hold that choice for the flash, including when several frames are drawn during one beat. |

Compile their defaults and variation choices into the firmware. The knob supplies live BPM to variations that use tempo. Keep pins, chipset and wire order in the board configuration.

### When blinking belongs inside an animation

A blinking sweep can compute its position and brightness once per frame, then draw the line in that color. Full-strip light can use the same small brightness calculation. Its steady, blink and pulse settings pick a constant, square or smoothly eased brightness curve. Pulse samples the legacy exponential ease-in applied to a sine wave. A small lookup table and integer interpolation keep the strip dark through the first and last eighth of the beat, with a peak at the midpoint. In random flashes, the animation itself owns both beat-triggered pixel selection and visibility, because those decisions describe a single event. Each animation chooses the calculations it needs.

For example, take an eight-pixel strip, a two-pixel line stepping every 125 ms, and a 120 BPM gate open for the first half of each beat. Here `#` denotes the line color and `.` denotes black.

| Time | Line start | Gate | Final frame |
| --- | --- | --- | --- |
| 0 ms | 0 | Open | `##......` |
| 125 ms | 1 | Open | `.##.....` |
| 250 ms | 2 | Closed | `........` |
| 500 ms | 4 | Open | `....##..` |

### Future experiments with mixing

If a future preset needs two independently visible patterns, give each pattern its own parameters and timing offset. Clear the destination once, then draw contributions in a defined order. For example, sparkles over a line could use saturating addition per channel, with black contributing zero. Apply a whole-scene brightness modifier after both draws. Introduce this mixing step when experimenting with an actual two-animation preset. Each first-release preset draws its final RGB values directly.

## Timing and bounds

- One beat at 120 BPM lasts 500 ms. Use a whole-beat counter for discrete choices and a fractional phase for motion and brightness. Accumulate elapsed time using unsigned timestamp differences so successive updates work across the 32-bit millisecond rollover. Retain the fractional remainder across updates so polling frequency does not change playback speed.
- A tempo edit preserves the current phase and changes its rate from that instant. For example, changing from 120 to 60 BPM halfway through a beat leaves 500 ms until the next beat. Selecting a preset explicitly restarts its local motion and beat at zero. A gate with 50% duty is on at phase zero and off from the midpoint until the next beat.
- Clamp the knob to a positive supported tempo range. For the first presets, 10–200 BPM covers the legacy moving line. Full-strip blink allows up to 1,000 BPM. Each half-cycle at the limit lasts 30 ms, giving the 25 ms frame schedule at least one sample of each state. A flash shorter than a frame interval may never be displayed.
- Render every pixel for every first-release preset, including black background pixels. A zero-length view is a no-op. Limit line width to the view length, use half-open intervals, and clip before indexing. A full-width oscillating line stays in place. Validate a repeating segment's line-plus-gap period before taking a remainder.
- The first effects are deterministic from preset, time and length. A future effect that needs history, such as a decaying trail, should own its bounded state per active instance and define its reset and missed-frame behavior. An output buffer's previous contents are a poor place to hide that state.

## Uno budget and additional strips

With three bytes per pixel, one logical 60-pixel frame takes 180 bytes. The existing FastLED adapter uses another 180 bytes for its driver buffer. Together they use 360 of the Uno's 2,048 SRAM bytes, leaving 1,688 bytes for **all** other globals, driver state, stack and any heap use. Keep both buffers statically sized, compute shared phase or line endpoints once per frame, and use integer arithmetic for the pixel loop. Check the Uno build's static RAM report and account separately for peak stack use before increasing pixel counts or adding effect state.

For a second strip, give each output a physical configuration and a logical length. Render both from the same time sample if they need to stay in sync. A single scratch frame sized to the longest strip can be reused after each adapter copies its pixels. FastLED can then present all prepared driver buffers with one `show()`. Two 60-pixel strips would use 540 bytes for those three buffers alone. Independent scenes would also need separate playback state. Measure render and transmission time against the frame interval on the target before choosing a supported strip count.

If a future installation divides a strip into independently controlled zones, pass each renderer a bounded view with its own local index zero. WLED uses segments for independently assigned effects and colors, including reversed segments for symmetry. That model fits a center-out effect or two zones sharing a physical output. [WLED segment documentation](https://kno.wled.ge/features/segments/)

## Delivery and verification

1. **Verify the moving line.** Check the 18-pixel width, clipped exit and restart at the beat boundary. [Native controller tests](test/test_controller/test_main.cpp)
2. **Build the first playable set.** Exercise steady, blink and pulse on the full-strip preset and the three moving-line variations. Send the three button commands and tempo edits directly in native tests. Check navigation wrap in both directions, default variation on preset entry, phase continuity on a variation change, and the exact blinking-sweep frames above. Cover oscillation endpoints, a one-pixel strip and oversized width.
3. **Verify timing independently.** Feed synthetic timestamps through tempo edits, skipped frames and clock rollover. Compare the final phase for many short updates against one long update over the same constant-tempo interval. For each firmware change, run `./scripts/verify` from this project to execute Unity tests on the host and link the Uno firmware. Physical color order and achievable refresh rate need a strip-level check. [Verification script](scripts/verify)
4. **Extend when a preset calls for it.** Repeated segments, seeded sparkles and fading profiles exercise different rendering rules. A future serial adapter can emit the same control commands as the IR adapter. A music source can supply tempo estimates and timestamped beat events to playback timing. The beat event supplies alignment as well as speed. Select one tempo source at a time so knob noise cannot override audio sync.

## Optional desktop preview

The smallest useful preview is a host executable that opens a window with 60 colored cells, one per logical pixel in strip order. Use the moving line as the first visual reference. [Moving-line renderer interface](lib/StripController/src/animations/MovingLine.h)

| Piece to build | Proposed behavior |
| --- | --- |
| Host build and window | Put an optional desktop target under `preview/` in this project. Compile the same C++ library sources used by the firmware and native tests. Link SDL3 in the desktop target for window events and colored rectangles. Building the viewer needs a host C++ compiler, SDL3 development files and a graphical session, such as WSLg. Routine verification stays headless. |
| Clock and display | In play mode, sample a monotonic host clock and request a frame at the firmware's target interval. Draw each cell using its three returned RGB bytes. Show preset, variation, BPM and simulated milliseconds in the window title. Pausing freezes simulated time. Single-step advances exactly one frame interval even if the window repaints several times. |
| Controls | Map left/right to previous/next preset, V to next variation, and up/down to BPM adjustments. Pass the same semantic commands to the controller that the hardware adapters produce. Space toggles pause and a step key advances the paused clock. |
| Acceptance check | Select the moving line at 40 BPM and pause at phase zero on a 60-pixel strip. The first 18 cells should be lit. Step once by 25 ms and the interval should shift right by one cell. For the blinking sweep, feed the eight-pixel example above through the viewer's frame path and compare the pre-display bytes with the native expectations. The window makes direction, rhythm and transitions easy to judge by eye. |

The first milestone is the moving-line window with play, pause and step. Wiring the preset controls becomes a small second milestone using the shared controller. A draggable timeline is a later feature. To scrub a session containing BPM or variation changes, record timestamped control commands and replay them from the starting state and seed up to the selected time. For a fixed preset at a constant tempo, the viewer can derive the frame directly from the requested time.

This preview validates the logical frames. Actual LED brightness, color calibration and physical refresh timing still need a strip. Wokwi is another option for watching the built firmware and its pin connections once a simulated strip is added to the current Uno-only diagram. [SDL rectangle drawing](https://wiki.libsdl.org/SDL3/SDL_RenderFillRect) · [Linux GUI apps on WSL](https://learn.microsoft.com/en-us/windows/wsl/tutorials/gui-apps) · [Current Wokwi diagram](diagram.json)
