# Mega 2560 sensor shield

This fork runs the Mault 2.15.0 USB firmware on an ATmega2560 and a passive sensor shield with signal headers connected to the corresponding Mega pins. In the app, connect over USB at 9600 baud. The firmware reports the Uno R4 USB profile, one servo driver, and the upstream command set. Select three installed modules in Calibration for the hardware below. The standard layout has capacity for five modules. Automatic module detection has the same limitation as the Uno R4.

| Sorter part | Bottom | Paddle | Pusher | IR output (active low) |
| --- | --- | --- | --- | --- |
| Module 1 | D22 | D23 | D24 | D36 |
| Module 2 | D25 | D26 | D27 | D37 |
| Module 3 | D28 | D29 | D30 | D38 |
| Optional module 4 | D31 | D48 | D49 | D39 |
| Optional module 5 | D50 | D51 | D52 | D40 |

The feeder signal uses D32 and the hopper IR output uses D46. Install positional servos on module outputs and one continuous-rotation servo on the feeder. Leave unused module positions unplugged. The spare continuous servos on D33–D35 receive no commands. The optional upstream RGBW strip uses D14.

Connect servo power to the shield's external servo supply input according to its markings, with a common ground to the Mega. Confirm each sensor's voltage rating and check in Mault that the IR reading changes to true with a card present. Servo endpoints and feeder speed depend on the particular mechanism. Set them in Calibration before sorting cards.

## Channel compatibility

At offset 0, raw channels 0–14 address the five servo triples in table order. Channel 15 controls D32. At legacy offset 4 the app uses channels 4–12 for the first three modules and channel 13 for the feeder. Both layouts keep the same physical role pins. Commands use the original 12-bit PWM counts at 50 Hz. A channel stop detaches its output and drives the signal low. The reported driver status reflects the built-in pulse generator. It cannot detect the shield's servo supply voltage.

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
