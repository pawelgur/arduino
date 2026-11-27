# Arduino environment setup

For the ongoing project layout and verification workflow, see [ENVIRONMENT.md](ENVIRONMENT.md).

You already have Windows VS Code and Ubuntu running under WSL2. You'll connect VS Code to Ubuntu and handle actions that need the Windows desktop, your account, or the physical board. Codex handles the WSL toolchain and project setup in [SETUP-CODEX.md](SETUP-CODEX.md).

The main board is the Arduino Uno R3. Each project lives in its own folder under `$HOME/development/arduino`. Open a project folder for day-to-day work so VS Code discovers that project's board settings and tasks. Native tests and an Uno firmware build make up the default automated check. Wokwi preview and USB uploads are optional parts of the setup.

## 1. Connect VS Code to WSL

1. In Windows VS Code, open **Extensions** with `Ctrl+Shift+X`. Install Microsoft's **WSL** extension (`ms-vscode-remote.remote-wsl`).
2. Open Ubuntu from Windows Terminal and run the following. On the first connection, VS Code sets up its server inside WSL.

   ```bash
   cd $HOME/development/arduino
   code .
   ```

3. Check that the lower-left corner shows **WSL** and your Ubuntu distro. Open a VS Code terminal and run `pwd`. It should show `$HOME/development/arduino`.
4. Let Codex complete the WSL prerequisite and PlatformIO Core steps. If Codex needs a sudo command run interactively, run it in Ubuntu. Enter your password in the terminal.
5. In the connected VS Code window, install **PlatformIO IDE** (`platformio.platformio-ide`). Choose **Install in WSL** if VS Code offers it. Reload if prompted and give PlatformIO time to initialize.

[VS Code with WSL](https://code.visualstudio.com/docs/remote/wsl) · [PlatformIO for VS Code](https://docs.platformio.org/en/stable/integration/ide/vscode.html)

## 2. Check the project workflow

Once Codex creates the project, open it from Ubuntu.

```bash
cd $HOME/development/arduino/led-strip-controller
code .
```

Check that the new window is connected to WSL. Open the Command Palette with `Ctrl+Shift+P`, choose **Tasks: Run Task**, and select **Verify**. You should see the desktop tests followed by the Uno firmware build. Leave the Uno unplugged for this check. You can run the same check from the project terminal with `./scripts/verify`. When switching projects, open the new project's folder and use its **Verify** task.

## 3. Optional Wokwi visual preview

1. In the WSL project window, install **Wokwi Simulator** (`Wokwi.wokwi-vscode`). Follow the extension's placement prompt if VS Code offers a choice.
2. From the Command Palette, choose **Wokwi: Request a new License**. Open the browser, sign in or create an account, and follow the prompts to return the license to VS Code.
3. Once the project has `diagram.json` and `wokwi.toml`, run **Verify** to build the current firmware. Open `diagram.json` and start the simulator from the diagram or use **Wokwi: Start Simulator**. Check the virtual connections and watch the animation. Rebuild after editing firmware.
4. Use the preview to check behavior for the modeled circuit. The standard extension needs internet access, and Wokwi offers an offline extension mode on its Pro plan. Visual editing can depend on your license. The project can keep its diagram as a checked-in JSON file regardless. Automated verification needs no Wokwi CLI or API token.

[Wokwi for VS Code](https://docs.wokwi.com/vscode/getting-started) · [Diagram editor](https://docs.wokwi.com/vscode/diagram-editor) · [Offline mode](https://docs.wokwi.com/vscode/offline-mode)

## 4. Optional USB upload and serial monitor

Do this when you want to flash firmware or see serial output from the physical Uno.

1. Install **usbipd-win** from Windows PowerShell. Approve the Windows installer prompt if shown.

   ```powershell
   winget install --interactive --exact dorssel.usbipd-win
   ```

2. Plug the Uno in with a USB data cable. Keep an Ubuntu terminal open. In **administrator PowerShell**, run `usbipd list`, identify the Uno's bus ID, and share it. Substitute the actual ID for `BUSID`.

   ```powershell
   usbipd list
   usbipd bind --busid BUSID
   ```

3. In normal PowerShell, attach the shared device to WSL.

   ```powershell
   usbipd attach --wsl --busid BUSID
   ```

4. In the WSL project terminal, run `lsusb` and `pio device list`. The Uno will typically appear as `/dev/ttyACM0`. Use the actual listed path. If access is denied, let Codex check the serial group. After a group change, restart the WSL session once work is saved, reconnect VS Code, and attach the board again.
5. When you're ready to replace the board's current sketch, run the upload command below with the detected port. Use the monitor for firmware that emits serial output, with the baud rate configured in the project. Close the monitor with `Ctrl+C` before the next upload.

   ```bash
   pio run -e uno -t upload --upload-port /dev/ttyACM0
   pio device monitor --port /dev/ttyACM0
   ```

6. Unplugging or restarting WSL can require another attach. To hand the device back to Windows while it is still plugged in, use `usbipd detach --busid BUSID` in PowerShell.

[Microsoft WSL USB guide](https://learn.microsoft.com/en-us/windows/wsl/connect-usb) · [PlatformIO serial monitor](https://docs.platformio.org/en/latest/core/userguide/device/cmd_monitor.html)
