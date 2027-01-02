# Embedded C/C++ on ESP32

I'm a 3rd-year Electrical Engineering student at Western Sydney University, learning embedded systems from the ground up, firmware and hardware side by side. The goal: a **~50-100 g ESP32 micro drone** flown from my phone, with my own IMU code, motor control and, later, my own PCB as the frame.

## Highlights

- [web-motor-guard](day40/web-motor-guard): phone throttle for a motor with ARM/STOP, ramping, WiFi-loss failsafe and a battery guard. One function decides what is allowed and is the only one that drives the pin.
- [DuyImu](libraries/DuyImu): my own Arduino library for the MPU6500 IMU, talking to the chip register by register, with a complementary filter for roll and pitch.
- [motor-order-test](day41/motor-order-test): 4-motor bench over Serial with a test that spins each motor in turn, to check the wiring before the first flight.
- [motor-block](hardware/motor-block): KiCad schematic of the drone's 4-channel MOSFET motor driver.

**Skills:** C/C++, ESP32 (Arduino core), GPIO/ADC/PWM, I2C, WiFi + WebServer, state machines, non-blocking timing, KiCad, Git.

## How to build

Arduino IDE with the ESP32 board package by Espressif, Serial Monitor at **115200 baud**. Each `dayNN` folder holds that day's sketches, one folder per sketch.

1. Copy the folders inside [`libraries/`](libraries) (`DuyWifi`, `DuyImu`) into your Arduino `libraries` folder, then restart the IDE.
2. WiFi sketches (Day 35 on) include `<secrets.h>`. Copy [`libraries/secrets-example`](libraries/secrets-example) to `Arduino/libraries/secrets/` and put your own WiFi details in `secrets.h`. That file stays on your PC.
3. OLED sketches need **Adafruit SSD1306** and **Adafruit GFX** from the Library Manager.

## Progress

One line per day. The full notes for each day are in [JOURNAL.md](JOURNAL.md).

| Day | Topic | Sketches |
|---|---|---|
| 1 | Arduino UNO: first blink, breadboard wiring, 3-LED chaser with a for loop | [blink](day01/blink), [led-chaser](day01/led-chaser) |
| 2 | Variables, for loops, Serial | [variables-kitt](day02/variables-kitt), [speed-up-celebrate](day02/speed-up-celebrate), [blink-counter-serial](day02/blink-counter-serial) |
| 3 | Operators, Ohm's law, int vs float division | [operators-ohms-law](day03/operators-ohms-law) |
| 4 | if/else, logic operators, analog input, buttons | [if-else-voltage-warning](day04/if-else-voltage-warning), [led-current-check](day04/led-current-check), [button-led](day04/button-led), [logic-leap-year](day04/logic-leap-year) |
| 5 | for/while loops, break, polling a button | [count-up](day05/count-up), [countdown](day05/countdown), [even-numbers](day05/even-numbers), [sum-1-to-100](day05/sum-1-to-100), [resistor-sweep](day05/resistor-sweep), [while-doubling](day05/while-doubling), [battery-hours](day05/battery-hours), [break-infinite-loop](day05/break-infinite-loop), [wait-for-button](day05/wait-for-button) |
| 6 | Reading user input over Serial, LED resistor calculator | [serial-blink-count](day06/serial-blink-count), [ohms-law-calculator](day06/ohms-law-calculator), [rgb-led-sequence](day06/rgb-led-sequence) |
| 7 | Week 1 review, button edge detection and debounce | [rgb-color-cycler](day07/rgb-color-cycler) |
| 8 | Functions and guard clauses; arrays | [functions](day08/functions), [arrays](day08/arrays) |
| 9 | Debounce on ESP32; array average/min/max | [button](day09/button), [temperature](day09/temperature) |
| 10 | setup() vs loop(), global vs local, run N times with a flag | [loop-counter](day10/loop-counter), [double-blink](day10/double-blink), [blink-5-times-setup](day10/blink-5-times-setup), [blink-5-times-loop](day10/blink-5-times-loop) |
| 11 | millis() timing without delay() | [print-time](day11/print-time), [blink-one-led](day11/blink-one-led), [blink-led-array](day11/blink-led-array), [button-delay](day11/button-delay), [button-millis](day11/button-millis) |
| 12 | ADC: pot to percent, averaging, LED bar | [led-bar](day12/led-bar), [smooth-blink](day12/smooth-blink) |
| 13 | PWM: breathing LED, dimmer, gamma correction | [brightness-levels](day13/brightness-levels), [breathing-led](day13/breathing-led), [pot-brightness](day13/pot-brightness), [fading-led-bar](day13/fading-led-bar), [gamma-brightness](day13/gamma-brightness) |
| 14 | Bits and hex: masks, XOR, binary counter | [number-formats](day14/number-formats), [binary-counter](day14/binary-counter), [shift-brightness-bar](day14/shift-brightness-bar), [led-mask](day14/led-mask), [bit-chaser](day14/bit-chaser) |
| 15 | Project: traffic light state machine + 7-segment countdown | [traffic-light](projects/traffic-light) |
| 17–18 | Pointers: addresses, swap, returning two values | [pointer-basics](day17/pointer-basics), [array-addresses](day17/array-addresses), [swap-values](day17/swap-values), [read-knob](day17/read-knob) |
| 19 | Pointers + arrays; structs; RC low-pass filter measured | [array-steps](day19/array-steps), [pot-average](day19/pot-average), [clamp-value](day19/clamp-value), [split-time](day19/split-time), [add-to-all](day19/add-to-all), [struct-blink](day19/struct-blink), [struct-blink-function](day19/struct-blink-function), [rc-ripple](day19/rc-ripple), [rc-filter schematic](day19/rc-filter-kicad/rc-filter.pdf) |
| 20 | Project: 3-mode night light with gamma and hysteresis | [night-light](day20/night-light), [night-light schematic](day20/night-light-kicad/nightlight.pdf) |
| 22 | Splitting code into .h/.cpp; diodes and Schottky | [night-light-split](day22/night-light-split), [button-counter](day22/button-counter) |
| 23 | switch + enum state machines; NPN transistor switch | [night-light-enum](day23/night-light-enum), [traffic-light-enum](day23/traffic-light-enum) |
| 24 | Passive buzzer, tone(), melody player; MOSFET choice | [square-wave](day24/square-wave), [tone-check](day24/tone-check), [melody-player](day24/melody-player), [night-light-ldr](day24/night-light-ldr) |
| 25 | Siren state machine; buzzer through a MOSFET | [siren-modes](day25/siren-modes) |
| 26 | Project: PIR room alarm (4-state machine) | [pir-test](day26/pir-test), [pir-alarm](projects/pir-alarm) |
| 27–28 | Month 1 review: tea timer from a blank page | [tea-timer](day28/tea-timer), [led-struct-blink](day28/led-struct-blink) |
| 29 | Serial commands (UART); 3.3 V vs 5 V logic | [led-command](day29/led-command), [serial-blinker](day29/serial-blinker) |
| 30 | I2C scanner and bus health check; pull-up sizing | [i2c-scanner](day30/i2c-scanner), [i2c-health](day30/i2c-health) |
| 31 | SSD1306 OLED; LDO dropout monitor | [oled-uptime](day31/oled-uptime), [ldo-monitor](day31/ldo-monitor) |
| 32 | IMU register by register over I2C (MPU6500) | [imu-hello](day32/imu-hello), [imu-monitor](day32/imu-monitor) |
| 33 | Tilt angle: atan2, gyro, complementary filter | [accel-calibrate](day33/accel-calibrate), [tilt-angle](day33/tilt-angle), [tilt-alarm](day33/tilt-alarm) |
| 34 | My own IMU library (DuyImu) + OLED spirit level | [imu-library](day34/imu-library), [spirit-level](day34/spirit-level), [level-zero](day34/level-zero) |
| 35 | WiFi scan, connect, monitor state machine | [wifi-hello](day35/wifi-hello), [wifi-monitor](day35/wifi-monitor), [wifi-meter](day35/wifi-meter) |
| 36 | ESP32 web server: phone remote, forms, PWM | [rssi-bars](day36/rssi-bars), [web-hello](day36/web-hello), [web-led](day36/web-led), [web-blink](day36/web-blink) |
| 37 | Preferences (flash) + WiFi setup portal (portal with AI help) | [boot-counter](day37/boot-counter), [web-blink-saved](day37/web-blink-saved), [wifi-setup](day37/wifi-setup) |
| 38 | Reset reasons, motor PWM, supply-sag logger | [reset-reason](day38/reset-reason), [motor-speed](day38/motor-speed), [sag-logger](day38/sag-logger) |
| 39 | LiPo % lookup table + battery guard state machine | [battery-meter](day39/battery-meter), [battery-guard](day39/battery-guard) |
| 40 | Project: phone throttle with ARM/STOP, ramp, battery guard (parts with AI help) | [web-throttle](day40/web-throttle), [web-motor-guard](day40/web-motor-guard), [motor-block (KiCad)](hardware/motor-block) |
| 41 | 4-motor Serial bench + motor order test | [motor-bench](day41/motor-bench), [motor-order-test](day41/motor-order-test), [count-digits](day41/count-digits) |
| 42 | Git CLI: commit, push, branches, .gitignore | help command added to [motor-order-test](day41/motor-order-test), [sum-digits](day42/sum-digits) |
| 43 | First STM32 project (Nucleo-F446RE): CubeMX + CubeIDE, non-blocking blink with HAL (built, not yet run on a board) | [nucleo-blink](day43/nucleo-blink), [reverse-number](day43/reverse-number) |
| 44 | One pure-C button module (short/long press + debounce) unit-tested with fake time, then used unchanged on ESP32 and STM32 (rewritten myself after reading an AI version) | [button-events-test](day44/button-events-test), [led-picker](day44/led-picker), [nucleo-button](day44/nucleo-button), [is-prime](day44/is-prime) |
| 45 | Pure-C drill `findMax`, the button module rewritten from a blank function body and tested on my laptop, and first real debugging with GDB (breakpoints, conditional breakpoints, stepping, call stack) | [find-max](day45/find-max), [pc-button-test](day45/pc-button-test) |

## Side projects

- [Ultrasonic distance LEDs](projects/ultrasonic-distance-leds): HC-SR04 sensor turns a red LED on when something is within 10 cm.
- [Ultrasonic distance bar](projects/ultrasonic-distance-bar): a button switches it on/off; blue, green and red LEDs light up like a parking sensor as something gets closer.
- [OLED distance display](projects/oled-distance-display): HC-SR04 + SSD1306 OLED.
- [ESP32 parking sensor](projects/esp32-parking-sensor): ESP32 + HC-SR04 (Echo through a 5V to 3.3V voltage divider) + 3 LEDs + OLED, ON/OFF button, 5-sample moving average that skips failed readings.

- [Traffic light](projects/traffic-light): ESP32 traffic light with a pedestrian button, a pot that sets the green time and a 7-segment countdown. Schematic drawn in KiCad ([PDF](projects/traffic-light/hardware/traffic-light-schematic.pdf)).
- [PIR alarm](projects/pir-alarm): ESP32 room alarm with an HC-SR501 motion sensor, 10 s exit delay, auto re-arm after 10 s without motion, LED status and a 5 V siren driven through a MOSFET. KiCad schematic + PDF in [hardware](projects/pir-alarm/hardware).
- [IMU 3D viewer](projects/imu-3d-viewer): a browser page (Chrome/Edge, Web Serial) that reads the `roll:..,pitch:..` lines from my Day 33 tilt-angle sketch and turns a 3D GY-521 board to match. The firmware and filter are mine; the viewer page (Three.js) was written with AI help.

## Top lessons

My 10 most useful mistakes. All of them, by topic: [LEARNED.md](LEARNED.md).

- A function name without `()` is the function's address, never 0, so `if (isMotorsRunning)` is always true. Call it: `isMotorsRunning()`.
- `printf("%s", number)` treats the number as the address of some text and reads memory there: the ESP32 panics (LoadProhibited) and reboots. `%d` for `int`, `%s` only for text. Turning on all compiler warnings catches it.
- In a state machine the phase variable is the only answer to "what is happening now". Extra flags like `isTesting` drift out of step (mine said "not testing" during the pause). Do one-time jobs at the moment the phase changes, and check the index right after `index++`, before using `array[index]`.
- A timer block (`if (now - last >= interval)`) never gets an `else`: the condition is false on almost every pass, so the `else` runs thousands of times a second.
- Handlers only store what the user asked for; one function that runs every loop decides what is allowed and is the only one that drives the pin. Otherwise one handler forgets a safety rule (slider spins the motor during CRITICAL).
- Keep "what the user wants" and "what is allowed" in two variables: cap a local `goal`, never overwrite `targetPercent`, so the motor returns to the user's value when the limit ends.
- A search that finds nothing must return -1, not 0: 0 is a real index, so a typo would quietly drive the first motor.
- Subtracting `unsigned long` values never goes negative: `2000 - 3000` wraps around to about 4.29 billion. Do the subtraction only when you know the first number is bigger (for example, right after the state change, not before).
- On the ESP32 `int` is 32 bits, so two bytes holding a negative 16-bit number must go into an `int16_t`. Sums of many readings need `int32_t`.
- The ESP32 ADC is 12-bit (0–4095) but not linear: it reads nothing below about 0.14 V and saturates near 3.13 V. `analogReadMilliVolts()` is calibrated and within ~1% in the middle. Use ADC1 pins (32–39); ADC2 stops working when Wi-Fi is on.

## Hardware I use

Arduino UNO, ESP32 DevKit, breadboard, LEDs, E12 resistors, potentiometer, buttons, HC-SR04, SSD1306 OLED, GY-521 IMU (MPU6500), small DC motors with logic MOSFETs, UNI-T UT890D+ multimeter. Schematics in KiCad.
