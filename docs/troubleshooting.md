# Troubleshooting

| Symptom | Check |
|---|---|
| No serial port | Chrome/Edge on localhost, USB data cable, driver, board power, other app holding COM port. |
| Upload fails | Disconnect GUI serial, verify COM port and Uno/Nano board ID; older Nano bootloaders may need `arduino:avr:nano:cpu=atmega328old`. |
| Robot drives backward | Raise wheels and test direction; toggle inversion settings or swap motor leads. |
| Sensors read all zero | Shared ground, VCC, correct analog/digital/RC mode, sensor calibration and polarity. |
| `ERR CONFIG` | Check duplicate pins, D13, PWM pins, sensor count and speed limits; reset and apply settings in a conflict-free order. |
| `FAULT LINE_LOST` | Recalibrate, lower speed, inspect line contrast and sensor height. |
| Turns miss junctions | Reduce speed and tune the timed-turn values in `chooseTurn`/replay code against the actual chassis. |
| Replay differs | Start at the same location and heading; check wheel traction and identical maze geometry. |
