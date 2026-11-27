# Arduino environment setup for Codex

For the ongoing project layout and verification workflow, see [ENVIRONMENT.md](ENVIRONMENT.md).

Use this guide for the WSL work. [SETUP-MANUAL.md](SETUP-MANUAL.md) covers Windows, VS Code, and physical hardware.

## Environment overview

Windows hosts the VS Code application. The Microsoft WSL extension connects it to Ubuntu 24.04 under WSL2, where PlatformIO, Git, the native C++ compiler, and the AVR toolchain run. The primary board is the Arduino Uno R3 with an ATmega328P. Automated verification runs from WSL with no board attached. Wokwi is an optional visual preview, and USB is used for occasional upload and serial monitoring.

Keep `$HOME/development/arduino` as a parent folder and initialize Git there. Track the workspace guides and project source in that repository. Each project is independently buildable. Share the PlatformIO installation and package cache across projects. Keep board configuration, dependency versions, build outputs, tests, and editor tasks within each project.

```text
arduino/
  SETUP-CODEX.md
  SETUP-MANUAL.md
  led-strip-controller/
    platformio.ini
    src/
    lib/
    test/
    scripts/verify
    .vscode/tasks.json
    diagram.json        # If a Wokwi circuit is configured
    wokwi.toml          # If a Wokwi circuit is configured
  another-project/
    platformio.ini
    ...
```

## 1. Prepare WSL

1. Confirm the distro and available tools. Ubuntu 24.04, Python 3, Git, g++, and Make were present when checked. Check whether Python can create a virtual environment and whether curl and USB diagnostics are available.
2. Install missing prerequisites through Ubuntu's package manager. Use the following as the baseline package list. If the session lacks sudo access, ask the user to run the package installation from their WSL terminal. Package installation and downloads may require Codex tool approval.
3. Install PlatformIO Core under the WSL user account using the official installer. Use its default environment at `~/.platformio/penv`. Avoid installing it with sudo. Download the installer to a temporary file so it can be inspected before execution.

```bash
sudo apt update
sudo apt install build-essential git python3 python3-venv curl usbutils
```

```bash
pio_installer="$(mktemp)"
curl -fsSL https://raw.githubusercontent.com/platformio/platformio-core-installer/master/get-platformio.py -o "$pio_installer"
# After inspecting the downloaded installer
python3 "$pio_installer"
"$HOME/.platformio/penv/bin/pio" --version
```

4. Follow PlatformIO's shell-command setup instructions to put `pio` on the WSL user's PATH. Verify it in a new WSL shell. The verification script should also resolve the default Core executable by absolute path if `pio` is absent from PATH, since editor tasks and noninteractive shells can inherit different environments. In the WSL VS Code window, confirm the PlatformIO extension can build the same project using the WSL Core.

[PlatformIO installer](https://docs.platformio.org/en/latest/core/installation/methods/installer-script.html) · [Shell commands](https://docs.platformio.org/en/latest/core/installation/shell-commands.html) · [PlatformIO for VS Code](https://docs.platformio.org/en/stable/integration/ide/vscode.html)

## 2. Create the first standalone project

1. Create `led-strip-controller/` and open that folder as the project root. Ignore `.pio/` and local build outputs. Track the project configuration, tests, verification script, and shared VS Code task in the workspace Git repository.
2. In `platformio.ini`, add an `uno` environment with `platform = atmelavr`, `board = uno`, and `framework = arduino`. Add a `native` environment with the Native platform and Unity for host tests. Scope Arduino and strip-driver libraries to the Uno environment. Record tested versions and pin the platforms and direct project dependencies.
3. Put shared animation code in a project-local library under `lib/`. Keep Arduino entry points and the hardware driver under `src/`. Give the renderer an explicit time input and pixel buffer. Start with a small, deterministic animation test that checks the expected pixel colors and wraparound. A minimal Uno firmware build can prove the environment before the exact strip model is selected.
4. Create executable `scripts/verify` that runs from the project root, stops on the first failure, and propagates a failing exit status. Add a VS Code task named **Verify** that invokes the same script with the project root as its working directory.

```bash
pio test -e native
pio run -e uno
```

5. Run the script from a fresh WSL shell with the Uno unplugged. Temporarily change an expected test result, confirm the script fails, restore it, and rerun the script. Confirm the Uno build produces firmware under `.pio/build/uno/` and record its flash and static RAM usage. With 2 KB of SRAM, account for any runtime pixel allocation and stack space as well.

The initial `led-strip-controller` build was verified in Ubuntu 24.04.5 on WSL2 with PlatformIO Core 6.2.0. All three native tests passed. With an intentionally wrong expected value in a temporary project copy, `scripts/verify` used the default Core path with `pio` absent from `PATH`, exited with status 1, and stopped before the Uno build. The original project passed verification again.

The Uno build produced `firmware.hex` and `firmware.elf` under `.pio/build/uno/`. It used 898 of 32,256 bytes of flash and 21 of 2,048 bytes of static SRAM, including the 12-byte pixel buffer. The remaining 2,027 bytes are available for the stack and any future dynamic allocations. Stack use was not measured.

[PlatformIO Uno target](https://docs.platformio.org/en/stable/boards/atmelavr/uno.html) · [PlatformIO unit testing](https://docs.platformio.org/en/stable/advanced/unit-testing/index.html) · [Arduino memory guide](https://docs.arduino.cc/learn/programming/memory-guide/)

## 3. Add optional project tools

- **Wokwi visual preview.** Once the strip type and data pin are chosen, create a `diagram.json` with the Uno and the supported strip model. Set `wokwi.toml` to use the Uno build outputs `.pio/build/uno/firmware.hex` and `.pio/build/uno/firmware.elf`. For WS2812, use Wokwi's NeoPixel-compatible strip model. The user handles extension sign-in and confirms the preview. The verification script has no Wokwi dependency.
- **simavr.** Add it when a project needs an unattended firmware-level check. Start with a specific assertion such as boot output or a pin transition and run it with a timeout. Keep the harness and any simulator version requirements with that project.
- **USB serial in WSL.** After the user attaches the Uno from Windows, use `lsusb`, `pio device list`, and the device node's permissions to check access. If the node belongs to `dialout` and the WSL user lacks access, add the account with `sudo usermod -aG dialout $USER` and have the user refresh their WSL login. Confirm group membership with `id -nG` in the refreshed session. Upload only when the user is ready to write firmware to the attached board.

[Wokwi project configuration](https://docs.wokwi.com/vscode/project-config) · [WS2812 strip model](https://docs.wokwi.com/parts/wokwi-led-strip) · [simavr](https://github.com/buserror/simavr) · [WSL USB setup](https://learn.microsoft.com/en-us/windows/wsl/connect-usb)

**2026-11-27.** Installed PlatformIO Core 6.2.0 in WSL and Wokwi Simulator 4.1.0 in VS Code’s WSL environment. Added `led-strip-controller/diagram.json` and `wokwi.toml` to preview the current firmware on the Uno’s built-in LED. All three native tests and the Uno build passed. Wokwi license activation and the first simulator run are pending.
