# Arduino workspace notes

Record reusable findings with enough context to verify them later. Link to the relevant source or documentation when possible. Keep temporary debugging logs and secrets out of this file. Update entries as the code or hardware changes.

## Workspace

- The active PlatformIO LED strip project lives in `led-strip-controller/`. The earlier Arduino IDE sketch and compiled firmware backup live in `old-led-strip/`.

### Reattach the Arduino Uno after a WSL restart or USB unplug

When hardware access is needed, Codex should reattach the board from Ubuntu once it is plugged in. See the Git-ignored `NOTES.local.md` for this machine's setup. Sharing via `bind` persists across restarts.

1. Run `usbipd list` using the installed Windows executable. Confirm the Uno's current bus ID and check its state.

2. If the Uno is `Shared`, attach it using the bus ID from the list. If it is already `Attached`, go straight to verification. If it shows `Not shared`, run `usbipd bind --busid <BUSID>` from administrator PowerShell first.

   ```powershell
   usbipd attach --wsl --busid <BUSID>
   ```

3. From `led-strip-controller/` in Ubuntu, run `PLATFORMIO_SETTING_ENABLE_TELEMETRY=no pio device list`. Identify the Uno and verify read/write access on the listed port. Use a fresh WSL process if an existing shell predates a `dialout` group change.

If Windows interop fails in the Codex sandbox with `UtilBindVsockAnyPort`, retry the command outside the sandbox using the tool's escalation option. The sandbox can also hide the USB device node during verification. [Microsoft WSL USB guide](https://learn.microsoft.com/en-us/windows/wsl/connect-usb)

## `led-strip-controller`

- The current sketch renders four pixels in memory and uses the green channel of the first pixel to drive the Uno's built-in LED. [Firmware source](led-strip-controller/src/main.cpp)

## `old-led-strip`

- The checked-in sketch uses physical buttons. The later IR remote version survives as `arduino-backup-latest-with-IR.hex`, and its source was lost. [Legacy project README](old-led-strip/README.MD)
