# Things I learned the hard way

Every line here comes from a bug I wrote or a mistake I made, grouped by topic. Back to the [README](README.md).

## C language and maths

- `x % 3` with `x < 3` is just `x`. To cycle 0,1,2,0 write `(mode + 1) % 3`, brackets first.
- `7 / 60` is `0` in C: integer division. Write `7.0 / 60`.
- A function and a variable can't share the same name.
- Code statements can't sit outside a function, and a `const` can't be changed later, so timestamps are never `const`.
- A float is almost never exactly equal to a number, so compare with `>=`, not `==`.
- `constrain(x, low, high)` and `a - b` give back a new value; written alone on a line, the result is thrown away. Write `x = constrain(x, low, high);`.
- `x >> n` divides by 2^n and `x << n` multiplies, on whole numbers only (no `float`). `1 << i` is a mask with one bit set; `&` reads that bit, `^` flips it. A number starting with 0 is octal in C: write binary as `0b0101`.
- Subtracting `unsigned long` values never goes negative: `2000 - 3000` wraps around to about 4.29 billion. Do the subtraction only when you know the first number is bigger (for example, right after the state change, not before).
- Multiply before you divide with whole numbers: `raw * 7000 / 4095` is exact, `raw * (7000 / 4095)` is `raw * 1`.
- `%` gives the remainder, not the decimals: `100 / 60 = 1` and `100 % 60 = 40`, so 100 s is 1 min 40 s.
- A `String` method like `trim()` changes the string itself and returns nothing (unlike C#'s `s = s.Trim()`). `'a'` is one character, `"a"` is text: `cmd == 'on'` doesn't compile.
- Writing `int x = ...` inside a block makes a brand-new `x` that hides the global one; to change the global, leave out the type.
- On the ESP32 `int` is 32 bits, so two bytes holding a negative 16-bit number must go into an `int16_t`. Sums of many readings need `int32_t`.
- `abs()` is for integers; use `fabs()` for a `float`.
- A function name without `()` is the function's address, never 0, so `if (isMotorsRunning)` is always true. Call it: `isMotorsRunning()`.
- `printf("%s", number)` treats the number as the address of some text and reads memory there: the ESP32 panics (LoadProhibited) and reboots. `%d` for `int`, `%s` only for text. Turning on all compiler warnings catches it.
- `map(x, fromLow, fromHigh, toLow, toHigh)` is my own scaling formula with whole numbers (it multiplies before dividing) and it does not clamp: follow it with `constrain()`.
- Writing `String name = ...` inside a function creates a new local copy that hides the global one; drop the type to write the global.
- `array[i++]` is not "the next element": it also moves `i` on. Use `array[i + 1]`.
- A function that takes a plain `int` changes only its own copy; to change the caller's variable, return the new value and assign it (`x = step(x)`) or pass its address (`step(&x)`).
- A function that returns a value needs a `return` on every path, including the last line; without it GCC stops with `-Werror=return-type`.
- `uint16_t` only holds 0..65 535: a millisecond time stored in it wraps after 65 s. Times are `uint32_t`.
- `int main(void)`: the `void` in the brackets means "no parameters"; the `int` in front is the return type, so `main` ends with `return 0;`.
- Integer division happens left to right: `i / 3 * 100` is 0 for i = 1 or 2. Multiply first: `i * 100 / 3`.
- Valid indexes are `0 .. count - 1`, so a wrap-around check is `if (index >= count)`, not `>`.

## Pointers, arrays and structs

- Inside a function that takes a struct pointer, use `p->field`, not `p.field`.
- A pointer holds an address, not a value: `p` is the address, `*p` is what lives there. A function given a copy (`int x`) can never change the caller's variable; given the address (`int* x`, called with `&value`) it can, which is how one function hands back two results.
- Looping over an array of N items is `i = 0; i < N`. With `<=` the loop reads one slot past the end and gets garbage, with no error.
- Passing an array to a function only passes the address of its first element, so the function can change the real array but has no idea how long it is: pass the count too. `sizeof` inside the function gives 4, the size of an address.
- `(uint32_t)array + i` adds `i` bytes, because the cast turns the address into a plain number first. `(uint32_t)(array + i)` moves `i` elements.
- An array name is already the address of its first element: pass `batteryCurve`, not `&batteryCurve`. Struct array fields: pick the element first, then the field (`table[i].mv`).
- A search that finds nothing must return -1, not 0: 0 is a real index, so a typo would quietly drive the first motor.
- An array passed to a function becomes a pointer: `sizeof(a)` inside the function is the pointer size, not the array size. Pass the count from the caller, where `sizeof(arr) / sizeof(arr[0])` still works.
- In a "find the largest" loop, start from the first element, never from 0, or an all-negative array returns 0.

## Multi-file code and libraries

- Plain global variables never go in a `.h`: every file that includes it gets its own copy, and the linker fails with "multiple definition". `const` values are fine.
- A function prototype in the `.h` must match the body in the `.cpp` exactly. `setLedLevel(int)` and `setLedLevel(float)` are two different functions in C++, so a mismatch gives "undefined reference" from the linker.
- Compile errors ("not declared", "does not name a type") come from one file at a time; linker errors (`ld.exe`, "undefined reference", "multiple definition") only show up when all files are joined.
- `#define` is blind text replacement: `#define LED_PIN 18;` pastes the `;` too. Prefer `const int`.
- A `static` variable inside a function keeps its value between calls, like a global only that function can see; `= value` on the same line runs once.
- `static` means two things: inside a function it keeps its value between calls; at the top of a `.cpp` it makes a variable or function private to that file (two files can then use the same name without a "multiple definition" error).
- A default parameter goes only in the `.h` declaration (`bool imuBegin(int address = 0x68);`); repeating it in the `.cpp` is a compile error.
- A library should never print or stop the program: return `true`/`false` and let the sketch decide.
- State a library must be able to reset (like a "first read" flag) belongs in the caller's struct, not in a `static` inside the function: nobody outside can set a function's `static` again, and every caller shares the same one.
- Never name your own file like a library header: a tab called `Wifi.h` clashed with `WiFi.h` on Windows (file names are not case-sensitive there).
- A repo that uses my own libraries must contain them too (`libraries/`), or nobody else can compile the sketches.
- After renaming a function, search the whole file for the old name: every call site has to change too.
- Keep sketches outside OneDrive: sync made the editor and the file on disk disagree.
- Logic that never touches the hardware (takes `isDownNow` and `nowMs` as parameters) runs on any chip and can be tested with fake numbers. One file, many callers: a fix in one place fixes every board.
- A `.c` file is compiled as C, the `.ino` as C++: the header needs `#ifdef __cplusplus extern "C" { ... }` or the linker can't find the functions.

## Timing without delay()

- Global counters keep their value between `loop()` runs, so reset them.
- A variable declared inside `loop()` is created again every pass, so it can't count. Counters live outside.
- `delay()` makes the whole board deaf: a button pressed during a 1.3 s blink is simply missed. `millis()` timing (`now - last >= interval`) never waits.
- `tone()` keeps playing on its own; `delay()` after it only decides how long you hear it. The next `tone()` or `noTone()` changes it.
- `dt` is the real time between two readings, measured with `micros()`, not time since boot. Divide by `1000000.0`, not `1000000`, or dt is 0.
- Compute a value inside the timer block that uses it (bubble position in the 50 ms draw block), not on every pass of `loop()`.
- A timer block (`if (now - last >= interval)`) never gets an `else`: the condition is false on almost every pass, so the `else` runs thousands of times a second.
- An event (a command) only sets a flag and a start time; `loop()` does the work a little on every pass. That keeps the program responsive and the timing exact, with no `delay()` and no long `for` loop.
- Name time constants with their unit (`SAMPLE_INTERVAL_US`, `RAMP_MS`) and never mix `micros()` and `millis()` values in one subtraction.
- A timer variable (`lastHornMs`, `isYellowOn`) must be global: a local one starts from zero on every call. And type `last = now` right after the `if` line, before writing the action.

## Buttons and inputs

- A pin that only reacts at the moment a button is pressed never updates again: handle the press and the output in separate blocks.
- A button needs **edge detection** (act only when it changes from released to pressed) and a short **debounce** delay.
- A floating input pin reads random values; use `INPUT_PULLUP`.
- Toggle on a button: flip the flag first (`isRefMode = !isRefMode`), then act on the new value. And always test the very first press after power-up.
- A debounce gate must reset its timer on every raw change (`lastRawChangeMs = nowMs`); without that line every bounce is trusted and one press gives two SHORTs.
- Never test a time with `==` (`now - start == 800`): the loop can step over that exact millisecond. Use `>=` plus a "sent already" phase so it fires once.
- One variable, one job: the debounce timestamp (`lastRawChangeMs`) and the press start (`pressStartMs`) must be separate, or the release overwrites the press time.
- A long press must fire while the button is still held (check the time in the "still down" branch), not when it is released.

## State machines and control logic

- Hysteresis (switch on at one value, off at another) stops a status from flickering when a noisy reading sits right on a threshold.
- In a state machine the phase variable is the only answer to "what is happening now". Extra flags like `isTesting` drift out of step (mine said "not testing" during the pause). Do one-time jobs at the moment the phase changes, and check the index right after `index++`, before using `array[index]`.
- A separate app state (enum) can replace a "has it ever been online" flag: once in ONLINE the program never goes back to CONNECTING, so the state itself remembers.
- A hold time needs three separate steps, not nested ones: remember when the condition started (only on the edge), check `now - since >= HOLD` on every pass, then save `was = is`. Putting the check inside the edge `if` makes it run once and never fire.
- A state change must happen once: "enter LOW" also checks `state == STATE_OK`, otherwise it re-runs every pass and keeps resetting the blink and beep timers.
- To print a state change once, save `oldState` before the update and compare after it.
- Handlers only store what the user asked for; one function that runs every loop decides what is allowed and is the only one that drives the pin. Otherwise one handler forgets a safety rule (slider spins the motor during CRITICAL).
- Keep "what the user wants" and "what is allowed" in two variables: cap a local `goal`, never overwrite `targetPercent`, so the motor returns to the user's value when the limit ends.
- A ramp checks the direction before the step but must clamp after it; a step bigger than the remaining gap overshoots and the motor rocks around the goal forever.
- With many motors, the timer runs once outside the `for` loop; wrap the whole old one-motor function in a `for` and the first motor resets the timer, so the other three never ramp.
- Work that must run every loop (a blink timer) goes outside the event `if`s; inside `if (event == SHORT)` it only runs at the moment of the press.
- A bool that is written but never read (`isLongSent`) is a bug waiting to happen: either something should check it, or it shouldn't exist.

## Sensors, ADC, I2C and the IMU

- The ESP32 ADC is 12-bit (0–4095) but not linear: it reads nothing below about 0.14 V and saturates near 3.13 V. `analogReadMilliVolts()` is calibrated and within ~1% in the middle. Use ADC1 pins (32–39); ADC2 stops working when Wi-Fi is on.
- `Wire.beginTransmission()` sends nothing; `Wire.endTransmission()` does the real sending and returns 0 when a device answered. The loop variable is the address being called, not `result`.
- An I2C address is the house, a register is a locker inside it. `endTransmission()` returning 0 only means "someone answered", not the register's value.
- A gyro reads a few °/s even when still. Calibrate at rest and subtract the offset before converting, or the angle drifts.
- Read all sensor bytes in one burst: separate reads can mix values from different moments.
- The gyro gives a smooth angle that drifts; the accelerometer gives one that never drifts but jumps with every vibration. A complementary filter blends them (0.98 gyro + 0.02 accel, weights must add up to 1).
- `atan2(y, x)` keeps the signs and covers ±180°; `atan(y / x)` loses which quadrant you are in. Multiply by `RAD_TO_DEG` to get degrees.
- The accelerometer can't see yaw (turning around the vertical axis): gravity doesn't change. Yaw needs a magnetometer.
- Read a sensor once per cycle and pass that one value to every function that needs it; reading again for printing shows a different number than the one used for the maths.

## WiFi, web server and flash

- A `while` condition is the condition to KEEP waiting: "not connected AND not timed out". With `||` it only stops when both are false, so it can wait forever.
- Passwords go in `secrets.h`, which is never uploaded; commit a `secrets.example.h` with fake values instead.
- `WiFi.begin()` is called once when entering CONNECTING, never inside it: calling it every pass restarts the handshake and it never connects.
- A web handler must call `server.send()` exactly once, or the phone keeps waiting. Paths are case-sensitive: `/on` and `/On` are different pages.
- A web handler stores what was asked and replies; it never waits or loops. Anything that takes time (blinking) belongs in `loop()` with `millis()`, or the whole page freezes.
- HTML inside a C string: double quotes belong to C, single quotes belong to HTML (`"<a href='/led/on'>"`). The compiler never checks the HTML, so mistakes only show on the phone.
- Flash survives power cuts but wears out after about 100 000 writes: read once in `setup()`, write only when a value has just changed and passed its checks, never in `loop()`.
- A preferences key must be spelled the same in `getInt`, `putInt` and `isKey` (max 15 characters). Keep the names in constants and use them bare: `COUNTER_KEY`, not `"COUNTER_KEY"`.
- A saved setting has two halves: read it from flash once in `setup()` (RAM starts from scratch after every restart), and write it in the handler that changes it. Reading it back right after writing tells you nothing new.
- `putString()` stores the value by itself and returns only the number of bytes written; `x = prefs.putString(...)` overwrites `x` with that number. Only `get` goes on the right of `=`.
- Reject what a person types (`abc`, `-5`, `150`) with a message; only use `constrain()` on values the program computes itself. `toInt()` never complains, it silently returns 0.
- Check a value from outside (web, Serial) in a local variable first and copy it into the global only after it passes; the slider's `min`/`max` protect nothing, anyone can type the URL.
- Do the job first, then send the reply, so the page shows what really happened. Success sends the page (200, html), a refusal sends one plain line saying what is needed (400).
- A web page is a snapshot: the ESP32 can only answer requests, so live numbers need the page to ask again (poll `/status` every second).

## STM32 (CubeMX + CubeIDE + HAL)

- CubeMX writes the project for me; my code goes only between `USER CODE BEGIN` and `USER CODE END`. Anything outside is deleted the next time I press Generate.
- `HAL_GetTick()` is the STM32 `millis()`: the same `now - last >= interval` timer works unchanged. Use `uint32_t`, not `unsigned long` or `uint8_t` (a `uint8_t` only holds 0..255, so a time stored in it is cut short).
- A pin on STM32 is a port and a number (PA5 = `GPIOA`, `GPIO_PIN_5`). `TogglePin` needs no bool, the chip already remembers what it last wrote.
- Read a compiler error as `file:line:column: error: what`; "undeclared" plus "did you mean" is almost always a typo in a name.
- `.gitignore` only stops new files. A file already added with `git add` stays until `git rm -r --cached <path>`. Ignore whatever the build makes again (`Debug/`).
- In `main.c`: `USER CODE BEGIN Includes` = `#include`, `PV` = globals, `BEGIN 2` = `setup()`, `BEGIN 3` (inside `while (1)`) = `loop()`. `.h` files go in `Core/Inc`, `.c` in `Core/Src`.
- Arduino → HAL: `digitalRead(pin) == LOW` → `HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET`; `HIGH/LOW` → `GPIO_PIN_SET/RESET`; `millis()` → `HAL_GetTick()`. Untick "Generate demonstration code" in CubeMX or its demo button code fights yours.
- `git diff --no-index a b` compares any two files on disk; no output means identical.

## Debugging

- A debugger stops the program before a chosen line (breakpoint) and shows every variable; no `printf` or re-upload needed. `print x`, `print *ptr` (whole struct), `next` (one line), `step` (into a function), `finish` (run to the end of this function), `continue` (to the next breakpoint).
- `break file.c:42 if t == 500` stops only when the condition is true. It sets a rule for later, it does not change `t`. And it is `==`: with `=` GDB assigns 500 to `t` every time and the loop never ends.
- From symptom to line: which variable is wrong → who writes it → stop right before that write → print, next, print. A line that should change a value but leaves it the same is the bug.
- Read every compiler warning: "statement with no effect" pointed at `x == 0;` before the program even ran.
- Big projects aren't traced line by line: write the rule a variable must obey (`0 <= speedIndex < count`) and check that, and test each small module on its own.

## Hardware

- A bigger capacitor in an RC filter means less ripple but a slower response (τ = R × C).
- LED brightness is not proportional to current; your eyes are a bad meter.
- A MOSFET's Vgs(th) is only where it *starts* to conduct. To know if 3.3 V turns it fully on, look at the lowest Vgs listed next to Rds(on).
- A regulator's dropout matters more than its output voltage: an LDO with 1.2 V dropout can't make 3.3 V from a 4.2 V battery.
- Give each output pin one function that writes it (`showGreen()`); writing the same pin from two places (a handler and `loop()`) makes them fight. On the ESP32 don't mix `digitalWrite` and `analogWrite` on one pin.
- A crystal sets the frequency by its cut, not by the voltage; its two load capacitors (a few pF, to GND, right next to the chip) let it start and trim it to the exact value: C = 2 × (CL − Cstray). They are not decoupling caps (100 nF on power pins).
- A module (metal can) already contains the crystal and flash; only a bare chip needs a crystal block on the PCB.
- A reset pin (EN / NRST) is active low: LOW = chip held still, HIGH = it starts from the beginning. Every MCU uses the same outside circuit: pull-up R, cap C to GND, button to GND. τ = R × C sets how slowly it rises.
- Convert prefixes before multiplying: 10 kΩ × 1 µF = 10^4 × 10^-6 = 10^-2 s = 10 ms.
- Battery power can rise slowly; if EN goes HIGH before the supply is stable the chip can start wrong or hang. A supervisor chip holds EN LOW until the supply is high enough.
- Block diagram = what talks to what; layout = where parts sit; only the schematic shows how parts are wired.
