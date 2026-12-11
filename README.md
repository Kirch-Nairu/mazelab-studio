# MazeLab Studio

MazeLab Studio is a configurable Arduino line follower and line maze platform with a localhost control interface. It includes Uno/Nano firmware, live telemetry, profile management, a simulator, and Windows setup scripts. The firmware has not been verified on physical hardware.

## Quick start on Windows

1. Install Node.js 20+, Arduino CLI and a Chromium browser with Web Serial (Chrome or Edge).
2. Run `powershell -ExecutionPolicy Bypass -File scripts/setup.ps1`.
3. Run `powershell -ExecutionPolicy Bypass -File scripts/launch.ps1`, then open the localhost URL shown by Vite.
4. Use **Simulation** first. For hardware, wire the default profile in [wiring.md](docs/wiring.md), then compile/upload with `powershell -ExecutionPolicy Bypass -File scripts/build-firmware.ps1 -Board uno -Port COM3` (replace COM3).
5. Close the serial connection before uploading. Connect at 115200 baud, calibrate sensors, apply settings, test motors with wheels raised, then follow a test line.

The Arduino IDE can open `firmware/MazeLab/MazeLab.ino` directly. It uses only the Arduino core and EEPROM library.

Run `npm test` for logic checks, `npm run test:browser` for the Edge GUI smoke test, and `npm run build` for the production frontend build.

The Firmware workspace uses a localhost-only Vite endpoint to discover boards and run Arduino CLI compile/upload. Arduino CLI must be on `PATH`; close Web Serial before uploading. The endpoint accepts only Uno/Nano targets and COM-style upload ports.

## Capability and limits

Runtime settings: board profile label, sensor/driver pins, sensor type and count, motor inversion, speed limits, PID gains, threshold, hand rule and calibration. Changing pins requires physically rewiring. Changing MCU family requires code review and recompilation. The GUI validates settings before transmission and the firmware validates each `SET` command. Settings are written to EEPROM on `SAVE`; a completed route is also saved. The route buffer holds 79 turns. Serial commands are documented in [protocol.md](docs/protocol.md).

The initial firmware supports Uno/Nano and 3, 5 or 6 analog sensors; 3, 5, 6 or 8 digital sensors; and up to 6 RC sensors. Eight RC sensors are rejected because timing and pin capacity have not been established for this implementation. A 500 ms all-sensors-active marker ends the maze. Timed turns need hardware calibration. Simple hand rules do not guarantee a solution in arbitrary cyclic mazes. Route simplification assumes a line maze with repeatable junction geometry and a known start orientation.

## Documentation

- [Wiring and hardware matrix](docs/wiring.md)
- [Calibration and algorithm](docs/algorithm.md)
- [Troubleshooting](docs/troubleshooting.md)
- [Donor research and licenses](docs/donors.md)
- [Technical overview](docs/technical-overview.md)
- [Test results and physical verification](docs/tests.md)
