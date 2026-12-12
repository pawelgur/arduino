# LED strip controller architecture

**Arduino Uno R3.** The controller drives one RGB strip currently configured for 60 pixels and takes input from four buttons, an IR remote, a tempo knob, and a flash-rate knob. The selected animation and variation describe what to draw. The renderer turns that description and an explicit time into RGB pixels. The output adapter sends the frame to the strip. The same renderer can draw into a native test buffer or, later, a desktop preview.

## Wiring

The Arduino Uno R3 drives a 5 V WS2812/NeoPixel-compatible RGB strip (GRB) and reads four normally open momentary pushbuttons, two potentiometers, and a 5 V-compatible 1838-style IR receiver for the legacy 17-button NEC remote. Linear 10 kΩ potentiometers are suitable for both knobs. [Arduino potentiometer wiring](https://docs.arduino.cc/built-in-examples/basics/ReadAnalogVoltage)

### Uno pins and connectors

| Uno pin or connector | Connect to | Role |
| --- | --- | --- |
| `D6` | IR receiver `OUT` or `S` | Digital input |
| `D7` | One contact of the **B** button | Digital input |
| `D8` | One contact of the **P** button | Digital input |
| `D9` | One contact of the **D** button | Digital input |
| `D10` | One contact of the **Blackout** button | Digital input |
| `D12` | LED strip `DIN` through a series resistor | Digital output |
| `A0` | Tempo potentiometer wiper (center terminal) | Analog input |
| `A1` | Flash-rate potentiometer wiper (center terminal) | Sets the blink rate for `B:1` and `B:2` |
| `5V` | IR receiver `VCC` or `+` and one outer terminal of each potentiometer | Control power output |
| `GND` | Common ground shared by the four remaining button contacts, the other outer terminal of each potentiometer, IR receiver ground, strip `GND`, and strip supply negative | Ground |
| USB | USB cable to the computer or USB power source | Uno power and firmware upload |
| `D0`–`D5`, `D11`, `D13` | — | Unused |
| `A2`–`A5`, `SDA`, `SCL`, `AREF` | — | Unused |
| `3.3V`, `VIN`, `IOREF`, `RESET`, reserved (`NC`) | — | Unused |
| DC barrel jack and both ICSP headers | — | Unused |

The Uno's internal pull-ups hold the button inputs high until a press connects them to ground. Check the receiver module's pin labels or datasheet before plugging it in. Swap a knob's two outer leads if clockwise rotation lowers its value. [Firmware pin assignments](src/Board.h) · [Arduino Uno R3 pinout](https://docs.arduino.cc/resources/pinouts/A000066-full-pinout.pdf) · [Input setup](src/main.cpp) · [Knob mapping](lib/StripController/src/InputFilters.cpp)

### Strip wiring

```mermaid
flowchart LR
    USB[USB power] --> Uno[Arduino Uno R3]
    Uno ---|D12 through a series resistor| Data[Strip DIN]
    Uno ---|GND| Ground((Common GND))
    Supply[Regulated 5 V strip supply] ---|Negative| Ground
    Ground --- Return[Strip GND]
    Supply ---|Positive| Power[Strip +5 V]
```

Use the end marked `DIN` or the end where the strip's arrows point away from the connector. That first LED is pixel 0. Run strip `+5V` to the external supply's positive terminal. Run strip `GND` to the supply's negative terminal and tie it to Uno `GND`. Keep the strip supply positive and Uno `5V` separate. Size the strip supply and leads for the strip's rated current. Using 60 mA per pixel as a conservative full-white estimate gives 3.6 A for 60 pixels. [NeoPixel power sizing](https://learn.adafruit.com/adafruit-neopixel-uberguide/powering-neopixels)

## Animation library

Each group has a letter code. Animation numbers start at 1 in each group, so `B:3` means animation 3 in Background. The first variation listed is the default. The following entries are modifications in remote-button order. Animations can share a renderer when they use the same geometry or brightness calculation.

| Group | Code | Animation | Variations | Knob range | Behavior |
| --- | --- | --- | --- | --- | --- |
| Background | `B:1` | Double-faded moving lines | Steady, blink, one-shot stutter | A0 10–200 BPM, A1 60–1,000 flashes/min | A new line starts entering on each motion beat. The blink has its own flash rate. The stutter briefly shifts the lines out of step. |
| Background | `B:2` | Fading lines from center | Steady, blink | A0 10–200 BPM, A1 60–1,000 flashes/min | A lit center expands to two line widths, then splits into two lines that travel off opposite ends. Each outer tip fades and each inner edge stays solid. |
| Background | `B:3` | Oscillating line | — | 10–200 BPM | The whole 18-pixel line stays visible for an eased round trip each beat. |
| Background | `B:4` | Fading lines | Forward, reverse | 10–150 BPM | Six-pixel cubic gradients with eight-pixel gaps advance one repeat per beat. |
| Background | `B:5` | Center fades (center-out) | — | 10–200 BPM | Two mirrored heads with cubic tails a quarter of the strip long travel from the center to the edges once per beat. |
| Background | `B:6` | Center fades (oscillating) | — | 10–200 BPM | The mirrored heads make one eased round trip between the center and edges per beat. |
| Background | `B:7` | Moving line | — | 10–200 BPM | An 18-pixel line sweeps the strip once per beat and clips at the far end. |
| High intensity pre-drop | `P:1` | Blinking segments (alternating) | Standard, narrow | 10–1,000 BPM | Standard swaps lit and dark blocks of seven pixels on the 60-pixel strip. Narrow shifts four-pixel blocks by six pixels within a twelve-pixel repeat. |
| High intensity pre-drop | `P:2` | Random flash pixels | — | 10–1,000 BPM | Lights about a third of the pixels in a new pattern each beat. |
| High intensity pre-drop | `P:3` | Random flash segments | — | 10–1,000 BPM | Repeats eight lit pixels and ten dark pixels with one random offset per beat. |
| High intensity post-drop | `D:1` | Blinking moving line | — | 10–1,000 BPM | Takes one second per sweep while the knob sets the independent flash rate. |
| High intensity post-drop | `D:2` | Blinking segments (moving) | Forward, reverse | 10–1,000 BPM | Steps seven-pixel segments one pixel per beat across six-pixel gaps. |
| Uncategorized | `U:1` | Full strip | — | — | Displays steady orange. |
| Uncategorized | `U:2` | Full strip blink | — | 10–1,000 BPM | The whole strip is lit for the first half of each beat. |
| Uncategorized | `U:3` | Full strip pulse | — | 10–200 BPM | The whole strip follows the legacy eased sine pulse, with a long dark interval and a peak at mid-beat. |

The default color is RGB (96, 26, 0). Blinking effects light up for the first half of each flash cycle. Selecting a random flash animation restarts its deterministic sequence. [Animation catalog](lib/StripController/src/StripController.cpp) · [Double-faded moving lines](lib/StripController/src/animations/DoubleFadedMovingLines.cpp) · [Moving line](lib/StripController/src/animations/MovingLine.cpp) · [Fading lines](lib/StripController/src/animations/FadingLines.cpp) · [Beat flashes](lib/StripController/src/animations/BeatFlashes.cpp) · [Full strip](lib/StripController/src/animations/FullStripLight.cpp)

In `B:1`, lines span 28% of the strip and gaps span 33%, rounded to the nearest pixel. The current 60-pixel strip uses 17-pixel lines and 20-pixel gaps. Each quadratic fade takes one sixth of the line width, leaving about two thirds at full brightness. The pattern advances by one line and gap per A0 beat.

A stutter jumps one sixth of a beat ahead of the live position at the press, then jumps one eighth of a beat behind at 65 ms. At 155 ms it snaps back onto the live beat. That third hit stays visible for another 60 ms, then the selected steady or blink look resumes. The two clocks keep running through the burst, and a fresh press restarts it. Blackout cancels the burst, and a fading blackout holds the frame at the time of the blackout press.

On the 60-pixel strip, `B:2` starts each beat with four lit pixels at the center and reaches 28 pixels before splitting into two 14-pixel lines. Each line shortens by 40% of its starting width, rounded to the nearest pixel, with a quadratic ease-in. The 14-pixel lines reach eight pixels when their outer tips reach the strip ends. The outer four pixels use a quadratic fade and the inner edge stays at full brightness as the line exits. [Renderer](lib/StripController/src/animations/DoubleFadedMovingLines.cpp)

A1 sets the blink rate independently of the motion tempo in `B:1` and `B:2`. At 60 flashes per minute, each flash spends 500 ms on and 500 ms off. At 1,000 flashes per minute, it spends 30 ms on and 30 ms off. The blink variation doubles the visible lines' peak RGB values to (192, 52, 0), preserving their orange hue and fades. The lines continue moving through the dark intervals.

## Control setup and mapping

| Control | Action |
| --- | --- |
| D7 | Select **B** Background. |
| D8 | Select **P** High intensity pre-drop. |
| D9 | Select **D** High intensity post-drop. |
| D10 | Black out the strip immediately. Press again to show the current animation. |
| IR Up / Down | Select the previous / next group in `B → P → D → U` order, wrapping at both ends. |
| IR `1`–`9` | Select that animation number in the current group. Numbers outside the group's range have no effect. |
| IR Left / Right | Select the previous / next animation in the current group, wrapping at both ends. |
| IR `*` | Toggle the current animation's first modification, if available. |
| IR `#` | Trigger one stutter in `B:1`. |
| IR `0` | Hold the current pattern and fade it to black over 500 ms. Press again to show the current animation immediately. |
| A0 knob | Turn to set the current group's BPM using the active animation's range. |
| A1 knob | Turn to set the independent flash rate for the `B:1` and `B:2` blink variations. |

D10 and IR `0` toggle the same blackout state. Playback timing continues during blackout, and waking restores the current animation and variation. Use IR Up or Down to select Uncategorized.

Startup selects `U:1`. Each group starts with animation 1 and 120 BPM. The first A0 reading sets Uncategorized's BPM. Each group remembers its last selected animation and BPM until the Uno resets. Switching groups recalls both settings. An animation with a lower BPM limit plays at that limit when the saved BPM is higher. Turning A0 saves a new BPM for the active group. The flash rate defaults to 600 flashes per minute until the first A1 reading. Changing either rate preserves its current phase.

Selecting a group or animation turns the strip on and restarts playback in its default look. Pressing the key for an active toggle restores the default look. Switching looks preserves the current beat phase and elapsed motion time. Both modification keys have no effect during blackout.

Press the physical **B** button or navigate to Background with IR Up or Down. In Background, press **1** for double-faded moving lines, **2** for fading lines from center, or **7** for the original moving line. Press `*` in `B:1` or `B:2` to toggle blinking. Press `#` in `B:1` for a stutter. IR Left wraps from `B:1` to `B:7`, and IR Right wraps from `B:7` to `B:1`.

The legacy 17-button remote uses NEC address `0x00`. Up/Down are `0x18`/`0x52`, Left/Right are `0x08`/`0x5A`, `*` is `0x16`, `#` is `0x0D`, and `0` is `0x19`. Keys `1` through `9` are `0x45`, `0x46`, `0x47`, `0x44`, `0x40`, `0x43`, `0x07`, `0x15`, and `0x09`. OK is unused. Holding a button triggers one action. [Button mapping](lib/StripController/src/InputFilters.cpp) · [IR adapter](src/IrInput.cpp) · [Arduino-IRremote 17-key mapping](https://github.com/Arduino-IRremote/Arduino-IRremote/blob/v4.7.1/examples/IRDispatcherDemo/DemoIRCommandMapping.h)

FastLED disables interrupts for about 1.8 ms when sending the 60-pixel WS2812 frame. If the IR receiver is capturing a message at a frame deadline, the loop skips that LED update and keeps polling inputs. The next frame uses the current playback time. [Arduino-IRremote guidance](https://github.com/Arduino-IRremote/Arduino-IRremote/tree/v4.7.1#problems-with-neopixels-fastled-etc)

## One frame from knob to strip

```mermaid
flowchart LR
    Inputs[Buttons, IR remote and knobs] -->|semantic commands and parameters| Control[Control state]
    Clock[Clock] --> Timing[Playback timing]
    Control -->|tempo and animation changes| Timing
    Control -->|animation and resolved parameters| Render[Renderer]
    Timing -->|time and beat phase| Render
    Render -->|logical RGB frame| Output[FastLED adapter]
    Output --> Strip[Physical strip]
```

| Part | Owns | Contract |
| --- | --- | --- |
| Input adapters | Pin reads, button debouncing, IR decoding, knob calibration and jitter filtering | Emit group, animation, variation and blackout commands and map each knob to its rate. A held button produces one action. |
| Control | The animation catalog, current group, last animation and BPM per group, and validated live parameters | Resolve commands into one consistent set of values for a frame. Keep playback tempo within the active animation’s supported range. Choose a valid default at startup. |
| Playback timing | Previous timestamp, time within the animation, whole beats and fractional beat phase | Accept an explicit millisecond timestamp. Give all effects in a frame the same time sample. |
| Renderer | Pattern geometry, color and intensity calculations | Fill a caller-owned view of consecutive RGB pixels. Its length defines the drawable strip. Index zero is the logical start. Each channel is an unsigned byte. |
| Output adapter | Physical configuration, driver buffer, wire order and transmission | Accept a completed frame of the configured length and present it once. Logical red stays red regardless of the strip's wire order. |

The Arduino entry point wires these parts together. Poll controls on each loop, including between frames. Advance timing to the sampled instant under the previous tempo, then apply any input changes. At the next frame deadline, render the current state and present it. If rendering falls behind, skip missed presentations and draw the frame for the current time. The display interval is 25 ms. Input polling and beat progression have their own cadence.

Keep the control, timing and rendering functions in project libraries under `lib/`, buildable as ordinary C++. Keep Arduino pin access, `millis()`, FastLED setup and `show()` under `src/`. A caller-owned buffer and a few function calls suffice for these boundaries. The current project already exercises the central contract. [Moving-line renderer](lib/StripController/src/animations/MovingLine.cpp) · [Arduino entry point](src/main.cpp)

## Rendering shared effects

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

If a future animation needs two independently visible patterns, give each pattern its own parameters and timing offset. Clear the destination once, then draw contributions in a defined order. For example, sparkles over a line could use saturating addition per channel, with black contributing zero. Apply a whole-scene brightness modifier after both draws. Each animation draws its final RGB values directly.

## Timing and bounds

- One beat at 120 BPM lasts 500 ms. Use a whole-beat counter for discrete choices and a fractional phase for motion and brightness. Accumulate elapsed time using unsigned timestamp differences so successive updates work across the 32-bit millisecond rollover. Retain the fractional remainder across updates so polling frequency does not change playback speed.
- A tempo edit preserves the current phase and changes its rate from that instant. For example, changing from 120 to 60 BPM halfway through a beat leaves 500 ms until the next beat. Selecting an animation explicitly restarts its local motion and beat at zero. A gate with 50% duty is on at phase zero and off from the midpoint until the next beat.
- Clamp the knob to a positive supported tempo range. The legacy moving line uses 10–200 BPM. Full-strip blink allows up to 1,000 BPM. Each half-cycle at the limit lasts 30 ms, giving the 25 ms frame schedule at least one sample of each state. A flash shorter than a frame interval may never be displayed.
- Render every pixel for every animation, including black background pixels. A zero-length view is a no-op. Limit line width to the view length, use half-open intervals, and clip before indexing. A full-width oscillating line stays in place. Validate a repeating segment's line-plus-gap period before taking a remainder.
- The first effects are deterministic from the animation, variation, time and length. A future effect that needs history, such as a decaying trail, should own its bounded state per active instance and define its reset and missed-frame behavior. An output buffer's previous contents are a poor place to hide that state.

## Uno budget and additional strips

With three bytes per pixel, one logical 60-pixel frame takes 180 bytes. The existing FastLED adapter uses another 180 bytes for its driver buffer. Together they use 360 of the Uno's 2,048 SRAM bytes, leaving 1,688 bytes for **all** other globals, driver state, stack and any heap use. Keep both buffers statically sized, compute shared phase or line endpoints once per frame, and use integer arithmetic for the pixel loop. Check the Uno build's static RAM report and account separately for peak stack use before increasing pixel counts or adding effect state.

For a second strip, give each output a physical configuration and a logical length. Render both from the same time sample if they need to stay in sync. A single scratch frame sized to the longest strip can be reused after each adapter copies its pixels. FastLED can then present all prepared driver buffers with one `show()`. Two 60-pixel strips would use 540 bytes for those three buffers alone. Independent scenes would also need separate playback state. Measure render and transmission time against the frame interval on the target before choosing a supported strip count.

If a future installation divides a strip into independently controlled zones, pass each renderer a bounded view with its own local index zero. WLED uses segments for independently assigned effects and colors, including reversed segments for symmetry. That model fits a center-out effect or two zones sharing a physical output. [WLED segment documentation](https://kno.wled.ge/features/segments/)

## Delivery and verification

1. **Verify the moving lines.** Check the legacy 18-pixel sweep, clipped exit and restart at the beat boundary. For `B:1`, check both fades, gap spacing at multiple strip lengths, entry on every beat, clipped exit and live tempo edits. [Native controller tests](test/test_controller/test_main.cpp)
2. **Verify selection and playback.** Exercise direct group and animation selection, per-group recall, wraparound in both directions, blackout toggling, the default variation on animation entry, phase continuity when changing a variation, and the blinking-sweep frames above. Cover oscillation endpoints, a one-pixel strip and oversized width.
3. **Verify timing independently.** Feed synthetic timestamps through tempo edits, skipped frames and clock rollover. Compare the final phase for many short updates against one long update over the same constant-tempo interval. For each firmware change, run `./scripts/verify` from this project to execute Unity tests on the host and link the Uno firmware. Physical color order and achievable refresh rate need a strip-level check. [Verification script](scripts/verify)
4. **Extend when an animation calls for it.** Repeated segments, seeded sparkles and fading profiles exercise different rendering rules. A future serial adapter can emit the same control commands as the IR adapter. A music source can supply tempo estimates and timestamped beat events to playback timing. The beat event supplies alignment as well as speed. Select one tempo source at a time so knob noise cannot override audio sync.

## Optional desktop preview

The smallest useful preview is a host executable that opens a window with 60 colored cells, one per logical pixel in strip order. Use the moving line as the first visual reference. [Moving-line renderer interface](lib/StripController/src/animations/MovingLine.h)

| Piece to build | Proposed behavior |
| --- | --- |
| Host build and window | Put an optional desktop target under `preview/` in this project. Compile the same C++ library sources used by the firmware and native tests. Link SDL3 in the desktop target for window events and colored rectangles. Building the viewer needs a host C++ compiler, SDL3 development files and a graphical session, such as WSLg. Routine verification stays headless. |
| Clock and display | In play mode, sample a monotonic host clock and request a frame at the firmware's target interval. Draw each cell using its three returned RGB bytes. Show group, animation, variation, BPM and simulated milliseconds in the window title. Pausing freezes simulated time. Single-step advances exactly one frame interval even if the window repaints several times. |
| Controls | Map arrows, number keys, `*` and `#` as on the remote. Use +/− to adjust BPM. Pass the same semantic commands to the controller that the hardware adapters produce. Space toggles pause and a step key advances the paused clock. |
| Acceptance check | Select the moving line at 40 BPM and pause at phase zero on a 60-pixel strip. The first 18 cells should be lit. Step once by 25 ms and the interval should shift right by one cell. For the blinking sweep, feed the eight-pixel example above through the viewer's frame path and compare the pre-display bytes with the native expectations. The window makes direction, rhythm and transitions easy to judge by eye. |

The first milestone is the moving-line window with play, pause and step. Wiring the animation controls becomes a small second milestone using the shared controller. A draggable timeline is a later feature. To scrub a session containing BPM or variation changes, record timestamped control commands and replay them from the starting state and seed up to the selected time. For a fixed animation at a constant tempo, the viewer can derive the frame directly from the requested time.

This preview validates the logical frames. Actual LED brightness, color calibration and physical refresh timing still need a strip. Wokwi is another option for watching the built firmware and its pin connections once a simulated strip is added to the current Uno-only diagram. [SDL rectangle drawing](https://wiki.libsdl.org/SDL3/SDL_RenderFillRect) · [Linux GUI apps on WSL](https://learn.microsoft.com/en-us/windows/wsl/tutorials/gui-apps) · [Current Wokwi diagram](diagram.json)
