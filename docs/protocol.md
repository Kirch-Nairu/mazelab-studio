# Serial protocol

115200 baud, UTF-8/ASCII, newline terminated. Responses are line based.

| Command | Meaning |
|---|---|
| `STATUS` | Return current run state number. |
| `PING` | Keep the run watchdog alive. Robot faults and stops if no ping arrives for two seconds while running. |
| `STOP` | Stop both motors and leave run mode. |
| `FOLLOW`, `EXPLORE`, `REPLAY` | Start selected run. Replay needs a route. |
| `MOTOR left right` | Signed PWM test pulse, automatically stops after 500 ms. |
| `CAL` | Sample minimum and maximum for 5 seconds while sensors move over line and background. |
| `SET key=value` | Change one validated setting and stop motors. |
| `BEGIN`, `COMMIT`, `ABORT` | Stage a complete pin/profile update, then validate and apply atomically or discard. |
| `SAVE` | Persist settings in EEPROM. |
| `RESET` | Restore defaults and persist them. |
| `ROUTE` | Return route string. |

`DATA mode readings route` streams at about 10 Hz, with comma-separated normalized readings (0–1000). `FINISH` marks a sustained all-dark finish marker. `FAULT reason` means motors stopped. The GUI uses `BEGIN`, several `SET` commands, `COMMIT`, then `SAVE` so intermediate pin conflicts do not reject a valid complete profile. During `CAL`, serial commands wait for the five-second sample window.
