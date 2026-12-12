# Arduino workspace notes

Record reusable findings with enough context to verify them later. Link to the relevant source or documentation when possible. Keep temporary debugging logs and secrets out of this file. Update entries as the code or hardware changes.

## Workspace

- The active PlatformIO LED strip project lives in `led-strip-controller/`. The earlier Arduino IDE sketch and compiled firmware backup live in `old-led-strip/`.
- If verification fails on a read-only `~/.platformio/platforms.lock`, copy the cached `platforms` and `packages` directories into a writable temporary directory and point `PLATFORMIO_CORE_DIR` there when running `./scripts/verify`.

### Reattach the Arduino Uno after a WSL restart or USB unplug

When hardware access is needed, Codex should reattach the board from Ubuntu once it is plugged in. See the Git-ignored `NOTES.local.md` for this machine's setup. Sharing via `bind` persists across restarts.

1. Run `usbipd list` using the installed Windows executable. Confirm the Uno's current bus ID and check its state.

2. If the Uno is `Shared`, attach it using the bus ID from the list. If it is already `Attached`, go straight to verification. If it shows `Not shared`, run `usbipd bind --busid <BUSID>` from administrator PowerShell first.

   ```powershell
   usbipd attach --wsl --busid <BUSID>
   ```

3. From `led-strip-controller/` in Ubuntu, run `PLATFORMIO_SETTING_ENABLE_TELEMETRY=no pio device list`. Identify the Uno and verify read/write access on the listed port. Use a fresh WSL process if an existing shell predates a `dialout` group change.

   The serial port can appear shortly after `usbipd attach` returns. If the first device list is empty, check again before running `./deploy.sh`.

   If `getent group dialout` lists your account but `id -Gn` omits `dialout`, run the upload in a fresh WSL process or use `sg dialout -c 'pio run -e uno -t upload --upload-port <PORT>'` with the identified port.

If Windows interop fails in the Codex sandbox with `UtilBindVsockAnyPort`, retry the command outside the sandbox using the tool's escalation option. The sandbox can also hide the USB device node during verification. [Microsoft WSL USB guide](https://learn.microsoft.com/en-us/windows/wsl/connect-usb)

## `led-strip-controller`

- The tempo knob is a voltage divider from Uno `5V` to `GND`, with the wiper on `A0`. A linear 10 kΩ pot is a drop-in replacement for a 50 kΩ pot. At mid-travel it presents 2.5 kΩ to the ADC, versus 12.5 kΩ for a 50 kΩ pot. The ATmega328P ADC is optimized for source impedances of about 10 kΩ or less. [Wiring](led-strip-controller/ARCHITECTURE.md#wiring) · [ATmega328P datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf#page=212)
- Update the animation library, firmware catalog and renderer source comments together when adding, moving or renumbering animations. The group letter and number tie the library entry to the physical group button and IR number key. [Animation library](led-strip-controller/ARCHITECTURE.md#animation-library)
- Derive strip-relative animation geometry from the renderer's pixel count. The current hardware has 60 pixels, and `board::pixelCount` describes the configured strip. Test percentage-based geometry at multiple strip lengths. [Board configuration](led-strip-controller/src/Board.h)
- `B:1` uses 28% of the strip for the line width and 33% for the gap. The A0 knob sets 10–200 BPM. The pattern advances by one line and gap per beat so a new leading tip starts at pixel zero on every beat. The original 18-pixel sweep is `B:7`. [Renderer](led-strip-controller/lib/StripController/src/animations/DoubleFadedMovingLines.cpp) · [Animation library](led-strip-controller/ARCHITECTURE.md#animation-library)
- The `B:1` and `B:2` blink variations use A1 for 60–1,000 flashes per minute and A0 for motion tempo. At the maximum A1 setting, each lit and dark interval spans 30 ms, longer than the 25 ms scheduled frame interval. [Controls](led-strip-controller/ARCHITECTURE.md#control-setup-and-mapping) · [Native tests](led-strip-controller/test/test_controller/test_main.cpp)
- The `B:1` stutter runs on fixed millisecond timing so the 25 ms frame cadence can show each hit across the full tempo range. Apply the phase offsets only when rendering so the live beat and blink phase stay in sync after the burst. [Animation library](led-strip-controller/ARCHITECTURE.md#animation-library)
- The controller uses the legacy 60-pixel NeoPixel-compatible strip with GRB color order and a separate 5 V strip supply. Uno D12 connects to strip DIN through a series resistor. The moving line uses the legacy 18-pixel length and clips at the far end before restarting. [Wiring](led-strip-controller/ARCHITECTURE.md#wiring) · [Legacy sketch](old-led-strip/led-strip.ino)
- The legacy full-strip pulse applies exponential ease-in to a sine wave. Its long dark interval is part of the look, especially at low BPM. [Pulse renderer](led-strip-controller/lib/StripController/src/animations/FullStripLight.cpp)
- The legacy IR backup contains the 17-button command table. It starts at flash offset `0x3B1B` and stores each decoded command and its logical key as two little-endian words. The command bytes match the Arduino-IRremote example for the 17-key KEYES clone. [Legacy firmware backup](old-led-strip/arduino-backup-latest-with-IR.hex) · [Example mapping](https://github.com/Arduino-IRremote/Arduino-IRremote/blob/v4.7.1/examples/IRDispatcherDemo/DemoIRCommandMapping.h)
- The Uno bootloader drives D13 to flash the built-in LED, and IRremote 4.7.1 configures `LED_BUILTIN` as an output even with runtime feedback disabled. [Uno bootloader](https://github.com/arduino/ArduinoCore-avr/blob/1.8.6/bootloaders/optiboot/optiboot_atmega328.lst) · [IRremote receiver setup](https://github.com/Arduino-IRremote/Arduino-IRremote/blob/v4.7.1/src/IRReceive.hpp)

## `old-led-strip`

- The checked-in sketch uses physical buttons. The later IR remote version survives as `arduino-backup-latest-with-IR.hex`, and its source was lost. [Legacy project README](old-led-strip/README.MD)
