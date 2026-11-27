# Arduino workspace instructions

- Read [ENVIRONMENT.md](ENVIRONMENT.md) for the workspace layout and day-to-day workflow. Use [SETUP-CODEX.md](SETUP-CODEX.md) and [SETUP-MANUAL.md](SETUP-MANUAL.md) for first-time provisioning if needed.
- Treat this directory as a parent for independent projects. Run commands from the relevant project root and read its local instructions and `platformio.ini`. Keep source, tests, pinned dependencies, and optional simulator files scoped to that project.
- Run the toolchain inside Ubuntu on WSL2. The default target for new Uno projects is the Arduino Uno R3 (ATmega328P) with PlatformIO's `atmelavr` platform, `uno` board, and Arduino framework. Follow the target declared by each existing project.
- Keep reusable logic separate from Arduino I/O and timing. For LED animations, pass time explicitly and test expected pixel output without a board. When changing memory use, account for pixel buffers and stack space within the Uno's 2 KB of SRAM.
- After firmware changes, run the project's `./scripts/verify` when available. The default Uno workflow runs `pio test -e native` and `pio run -e uno`. Report which checks ran and any failures or blockers. Keep the default verification usable with the board unplugged and without a cloud account.
- Use Wokwi for optional visual previews. Use local simavr when a project needs an automated AVR-level check and the relevant behavior can be modeled. Keep upload and physical checks separate from routine verification.
