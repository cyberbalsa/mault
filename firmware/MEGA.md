# Mega 2560 sensor shield

This fork runs Mault 2.15.0 on a Mega 2560 and a passive sensor shield whose numbered signal headers connect directly to the Mega pins. Use USB at 9600 baud. The unmodified Mault app sees the Uno R4 USB profile and two logical 16-channel drivers. Select the number of **installed** modules in Calibration. The standard channel layout supports ten modules; your present nine module servos populate the first three. Module detection is manual.

## Sorter connections

Use the shield's numbered signal contact (usually marked S) for each entry. Match power and ground to the markings on your actual shield. Header placement and power jumpers vary by shield revision. The numbers below are Arduino digital pin numbers.

| Module | Bottom | Paddle | Pusher | IR output, active low | Mault channels at offset 0 |
| --- | --- | --- | --- | --- | --- |
| 1 | D22 | D23 | D24 | D36 | 0–2 |
| 2 | D25 | D26 | D27 | D37 | 3–5 |
| 3 | D28 | D29 | D30 | D38 | 6–8 |
| 4 | D31 | D48 | D49 | D39 | 9–11 |
| 5 | D50 | D51 | D52 | D40 | 12–14 |
| 6 | D2 | D3 | D4 | D41 | 16–18 |
| 7 | D5 | D6 | D7 | D42 | 19–21 |
| 8 | D8 | D9 | D10 | D43 | 22–24 |
| 9 | D11 | D12 | D15 | D44 | 25–27 |
| 10 | D16 | D17 | D18 | D45 | 28–30 |

The feeder uses **D32** (channel 15 at offset 0) and the hopper IR uses **D46**. **D33** is raw channel 31 for a spare servo. Its signal stays off until a raw-channel command. Use a positional servo for each module role and a continuous-rotation servo for the feeder. A fully populated sorter needs 30 positional servos, one continuous feeder and 11 IR sensors. D47 can read a twelfth sensor independently.

Connect the servo rail to an external regulated supply sized for the installed motors, with a common ground to the Mega. Check the shield rail and connector current ratings before expanding; a larger installation may need separate power distribution. Confirm that IR readings change to true with a card present. Set endpoints and feeder speed in Calibration before sorting.

## All shield headers, in pin order

Within a row, roles follow the same order as the listed pins.

| Shield signal label | Assignment |
| --- | --- |
| D0, D1 | USB serial RX, TX |
| D2–D4 | Module 6 bottom, paddle, pusher |
| D5–D7 | Module 7 bottom, paddle, pusher |
| D8–D10 | Module 8 bottom, paddle, pusher |
| D11, D12 | Module 9 bottom, paddle |
| D13 | Auxiliary digital I/O, shared with the onboard L LED |
| D14 | Optional RGBW LED strip data |
| D15 | Module 9 pusher |
| D16–D18 | Module 10 bottom, paddle, pusher |
| D19 | Auxiliary digital I/O (also RX1) |
| D20, D21 | Auxiliary digital I/O (also SDA, SCL, with board pull-ups) |
| D22–D24 | Module 1 bottom, paddle, pusher |
| D25–D27 | Module 2 bottom, paddle, pusher |
| D28–D30 | Module 3 bottom, paddle, pusher |
| D31 | Module 4 bottom |
| D32 | Continuous feeder |
| D33 | Spare servo, raw channel 31 |
| D34, D35 | Auxiliary digital I/O; leave in input mode with spare servos plugged in |
| D36–D45 | Module IR sensors 1–10, in order |
| D46 | Hopper IR |
| D47 | Auxiliary digital I/O, available for spare IR |
| D48, D49 | Module 4 paddle, pusher |
| D50–D52 | Module 5 bottom, paddle, pusher (also SPI pins) |
| D53 | Auxiliary digital I/O (also SPI SS) |
| A0–A15 | Auxiliary digital I/O, aliases D54–D69 in order, if exposed by the shield |

The SDA/SCL and ICSP connector duplicates share their underlying Mega pins. Use the I/O map when attaching other peripherals. The [Mega board pinout](https://docs.arduino.cc/hardware/mega-2560/) identifies these shared functions. To remap a shield revision, edit [mega_shield.h](main/mega_shield.h) and run the mapping tests.

## Using spare inputs and outputs

The stock sorter app uses its normal commands. A custom serial client can also send one JSON object per line to spare headers. For example, send `{"shieldPin":47,"mode":"pullup"}` to enable the input pull-up, then `{"shieldPin":47}` to sample it. A reply such as `{"status":"ok","shieldPin":47,"level":0}` means the signal is low. Valid modes are `read`, `input`, `pullup`, `high`, and `low`. High and low are logic outputs for signal-level loads. Use a servo channel for a motor control pulse. The firmware rejects auxiliary commands to pins assigned to the sorter or USB. Emergency stop releases auxiliary outputs to inputs and blocks further high/low commands until neutral.

## Channel compatibility

At legacy offset 4, Mault addresses modules 1–3 on channels 4–12, the feeder on 13, and modules 4–8 on channels 16–30. Use offset 0 for all ten modules. Modules and feeder retain their physical role pins across offsets. Servo commands use the upstream 12-bit PWM counts at a nominal 50 Hz; stopping a channel detaches its servo and drives the signal low. The reported driver status reflects the built-in pulse generator. The firmware cannot sense the external servo rail voltage.

## Build and upload

From the repository root, use the Mega AVR target for every upload. The app displays Uno R4 because it uses that profile to select USB features. Firmware binaries for the actual Uno R4 use a different processor.

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
arduino-cli lib install Servo@1.3.0 ArduinoJson@7.4.3 "Adafruit NeoPixel@1.15.6"
arduino-cli compile --fqbn arduino:avr:mega --build-path /tmp/mault-mega firmware/main
arduino-cli board list
arduino-cli upload --verify --fqbn arduino:avr:mega -p /dev/ttyACM0 --input-dir /tmp/mault-mega firmware/main
```

Use the port listed for your Mega and close any dial panel holding that port. The firmware moves positional outputs to their calibrated neutral values on boot. A power cycle or USB reconnect can restart that sequence.

## Tests

With the Arduino tools above, a host C/C++ compiler, Python 3, pkg-config, libelf development headers and simavr development files, run:

```sh
firmware/tests/mega/run.sh
```

The host unit test checks every supported channel offset, distinct GPIOs, the feeder assignment, and pulse conversion. The protocol suite boots the production ELF in an ATmega2560 simulator, sends bytes to UART0, drives IR input levels, measures servo edges, and resets the simulated board with its EEPROM intact. It checks the protocol described in [PROTOCOL.md](PROTOCOL.md). The physical linkage, supply, and actual USB bridge need a hardware test.
