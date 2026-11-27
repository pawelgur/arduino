# Arduino development environment

This is the reference for working on Arduino projects under `$HOME/development/arduino`. For first-time provisioning, see [WSL setup for Codex](SETUP-CODEX.md) and [manual setup](SETUP-MANUAL.md).

## Workspace and tools

- **Editor** — VS Code runs on Windows and connects to Ubuntu in WSL2. Open the individual project folder in a WSL-connected window so VS Code picks up its PlatformIO configuration and tasks.
- **Toolchain** — PlatformIO Core, Git, and the native C++ compiler run in WSL. Projects share the Core installation and package cache.
- **Primary board** — Arduino Uno R3 with an ATmega328P. The PlatformIO Uno environment uses `platform = atmelavr`, `board = uno`, and `framework = arduino`.
- **Project isolation** — Each project owns its `platformio.ini`, pinned platform and library versions, source, tests, build outputs, and optional simulator configuration. The workspace root Git repository tracks the setup guides and project source.

A typical project looks like this.

```text
arduino/
  ENVIRONMENT.md
  led-strip-controller/
    platformio.ini
    src/                  # Arduino entry point and hardware-facing code
    lib/                  # Logic shared by firmware and native tests
    test/
    scripts/verify
    .vscode/tasks.json
    diagram.json          # Optional Wokwi circuit
    wokwi.toml            # Optional Wokwi firmware paths
  another-project/
    platformio.ini
    ...
```

## Day-to-day verification

From a project's WSL terminal, run `./scripts/verify`. In VS Code, run **Tasks: Run Task → Verify** to invoke the same script. The default Uno project workflow runs these checks in order and returns a failing exit status if either fails.

| Check | What it covers |
| --- | --- |
| `pio test -e native` | Executes shared C++ logic on the WSL host with controlled inputs and expected outputs. |
| `pio run -e uno` | Compiles and links the complete Arduino firmware for the Uno R3. Build artifacts are under `.pio/build/uno/`. |

Both checks work with the board unplugged and require no simulator account. For the LED-strip controller, the renderer takes an explicit time input and writes to a pixel buffer. Tests can check frame colors, brightness, and animation wraparound. The Arduino layer supplies time and sends pixels to the strip. The Uno has 2 KB of SRAM, so account for pixel buffers and stack space alongside the build's static RAM report.

## Simulation and board access

| Tool | When to use it |
| --- | --- |
| **Wokwi for VS Code** | Inspect virtual connections and watch built firmware run against supported parts. For a configured project, rebuild the firmware and start the simulator from its Wokwi diagram. The Uno and WS2812-compatible strips have models. |
| **simavr** | Add a local, unattended AVR check when a project needs to assert startup output, serial behavior, or a modeled pin transition. Keep its harness with that project. |
| **Physical Uno over USB** | Flash firmware or open a serial monitor through a board attached to WSL using `usbipd-win`. Use `pio device list` to identify the port. Confirm actual strip power, signal reliability, and color order on the physical setup when those change. |

[PlatformIO Uno target](https://docs.platformio.org/en/stable/boards/atmelavr/uno.html) · [Wokwi project configuration](https://docs.wokwi.com/vscode/project-config) · [simavr](https://github.com/buserror/simavr)
