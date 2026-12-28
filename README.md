# MRCS Spring Switch Simulator (S3)

Arduino Nano firmware for the MRCS Spring Switch Simulator V1.1 board. The S3 simulates a spring switch at one end of a siding: a train leaving the siding reverses the turnout, and the turnout returns to normal 10 seconds after the train has cleared the points.

![Animated demo of the S3: a train leaves the siding, the switch throws, and the LCD and LEDs follow the state machine](demo/S3_demo.gif)

*Animated demo of the sketch's state machine. Full-size video: [demo/S3_demo.mp4](demo/S3_demo.mp4).*

## Files

| Folder | Contents |
|---|---|
| `Spring_Switch_V1c_SS_only/` | Main sketch for the S3 board |
| `I2C_Scanner/` | Utility sketch that finds the I2C address of the optional LCD |
| MRCS_Spring_Switch_V1_1_beta.pdf | S3 user guide (beta) |
| `demo/` | Animated demo of the state machine (GIF and MP4) |

Each sketch is in its own folder so it opens directly in the Arduino IDE.

## Requirements

- Arduino Nano (ATmega328P)
- **LiquidCrystal I2C** library by Frank de Brabander. Install it from *Tools → Manage Libraries* in the Arduino IDE.
- Optional: 1602A 16x2 LCD with an I2C backpack (PCF8574T or PCF8574AT)

## Pin assignments

| Nano pin | Function |
|---|---|
| A0 | Siding sensor input (active LOW) |
| A1 | Point sensor input (active LOW) |
| D9 | Hand throw toggle input (active LOW) |
| D12 | Turnout motor relay output (active LOW) |
| D11 | Unused output, held HIGH |
| D4 | Yellow LED: flashes while the hand throw is on |
| D5 | Red LED |
| D6 | Green LED |
| D13 | On-board LED: lit while either sensor (A0 or A1) is active |
| A4 / A5 | I2C SDA / SCL for the optional LCD |

All inputs use the Nano's internal pull-ups, so any sensor that pulls the input to ground when active will work (EOPD optical detectors, current detectors, push buttons).

## States

| State (LCD line 1) | What it means | Turnout | Green LED | Red LED | LCD line 2 |
|---|---|---|---|---|---|
| **IDLE NORMAL** | Nothing is happening. The S3 is waiting for a train or the hand throw. | Normal | On | Off | `Timer: --` |
| **HELD NORMAL** | A train on the main is crossing the points. The turnout is locked normal: the siding sensor and hand throw are ignored so the points can't move under the train. | Normal | On | On | `Timer: 10 s`, counting down once the point sensor clears |
| **HELD REVERSE** | A train is leaving the siding, or the hand throw is on. The turnout stays reversed while any sensor or the hand throw is active. | Reversed | Off | On | `On points: n s` while the point sensor is covered, otherwise `Timer: n s` counting down |

In both HELD states, the turnout returns to IDLE NORMAL 10 seconds after all sensors (and the hand throw) are clear. The yellow LED is separate from the states: it is on whenever the hand throw toggle is on.

## Optional LCD

- The sketch uses I2C address `0x27` (PCF8574T backpacks). Backpacks with a PCF8574AT chip use `0x3F`. Change the address in this line if needed:
  ```cpp
  LiquidCrystal_I2C lcd(0x27, 16, 2);
  ```
- If you're not sure of the address, upload `I2C_Scanner` and open the Serial Monitor at 9600 baud.
- If the LCD lights but shows nothing or a row of blocks, adjust the contrast pot on the back of the backpack.
- On the V1.1 board, SDA and SCL on the LCD connector are reversed relative to the backpack, so the cable must cross them.

## Credits

The sketch was developed by MRCS contributor Dennis Drury and modified by Bob Hanmer and Lawrence Crowl.
