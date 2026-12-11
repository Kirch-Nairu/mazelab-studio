# Wiring and supported hardware

**Default Uno/Nano profile:** Sensors left to right A0, A1, A2. L298N ENA→D5, IN1→D2, IN2→D4; ENB→D6, IN3→D7, IN4→D8. Sensor VCC/GND, driver logic GND and Arduino GND must share ground. Power motors from a separate motor-rated supply connected to the driver, observing its rated voltage and current. Never power motors from an Arduino I/O pin. Remove L298N enable jumpers when using PWM.

```mermaid
flowchart LR
  Q[3 reflectance sensors] -- A0 A1 A2 --> U[Arduino Uno or Nano]
  U -- D5 D2 D4 --> L[L298N left channel]
  U -- D6 D7 D8 --> R[L298N right channel]
  L --> ML[Left motor]
  R --> MR[Right motor]
  B[Motor battery] --> L
  B --> R
  B -. common GND .- U
```

| Board | Sensors | Driver | Initial support |
|---|---|---|---|
| Uno/Nano ATmega328P | 3/5/6 analog, 3/5/6/8 digital, 3/5/6 RC | L298N | Firmware and GUI; default 3 analog wiring shown above |
| Uno/Nano ATmega328P | Same | L293D | Firmware adapter; connect enable pins to PWM and four direction inputs |
| Uno/Nano ATmega328P | Same | TB6612FNG | Firmware adapter; connect PWMA/PWMB to PWM, AIN1/AIN2/BIN1/BIN2 to direction pins, STBY to a spare digital pin |

For 5/6 sensors, use A0–A4/A5 for analog arrays. Eight digital sensors must use spare digital pins while avoiding motor pins and D13. Every profile must pass the GUI pin validator. Pins D0/D1 are reserved for USB serial; D13 is reserved for status LED. Valid PWM pins are D3, D5, D6, D9, D10, D11. The L293D and TB6612 mappings are configured in the GUI and must match the wiring before motor testing. For TB6612, connect VM to motor supply, VCC to 5 V logic, STBY to configured pin, and all grounds together. Hardware ratings and sensor output polarity must be checked against the actual purchased modules.
