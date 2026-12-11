# Verification results

| Check | Result | Evidence/limit |
|---|---|---|
| Straight and curved simulated readings | Pass | Unit tests verify bounded samples and shifted centroid. |
| Intersection, lost line and finish event generation | Pass | Simulator scenarios render defined values; classification tests cover line/lost/finish. |
| Route reduction | Pass | `L B L → S` and plain-route preservation unit tests. |
| Invalid configuration | Pass | Duplicate pins and analog over-capacity rejected in unit tests. |
| JSON configuration round trip | Pass | Unit test plus Edge browser smoke test: export, reset, import and persistence after reload. |
| Browser simulation | Pass | Edge smoke test selects the curved track and observes telemetry. |
| Frontend production build | Pass | `npm run build`, Vite 7.3.8 and TypeScript. |
| Uno/Nano firmware compilation | Pass | Arduino CLI 1.6.0, AVR core 1.8.8. Both: 13,302 B flash, 786 B RAM. |
| GUI firmware compile and board discovery | Pass | Local API compiled Uno and returned Arduino CLI board-list JSON on this computer. No upload attempted. |
| Serial reconnection and safe motor stop | Code reviewed only | Requires a real serial device to verify USB disconnect, watchdog behavior and driver outputs. |
| Maze completion and optimized replay | Simulator UI only | Requires physical maze test; timed turns and marker geometry unqualified. |

Physical verification checklist: verify common ground and motor supply; verify each sensor polarity and calibration; measure motor direction and auto-stop pulse; test STOP and USB disconnect with wheels raised; tune corner and U-turn duration; run straight/curve/intersection/dead-end cases; run exploration, power cycle and replay from the same pose. Record board revision, sensor model, driver model, battery, maze layout and observed pass/fail before claiming hardware qualification.
