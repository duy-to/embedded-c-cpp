/*
 * level-zero (Day 34, M3)
 * spirit-level (M2) + a zero button, like TARE on a kitchen scale.
 * Button on GPIO4 (to GND, internal pull-up, debounced with my Button.h/.cpp from Day 22):
 *   1st press: the current angle becomes the new zero (bubble jumps to the centre, R/P show 0.0),
 *              e.g. to hang a picture frame parallel to a cabinet that is not level itself.
 *   2nd press: back to measuring against real gravity. Presses keep toggling.
 * Attitude is never changed: the reference is only subtracted for the display.
 * Startup: "OLED not found" / "IMU not found" on Serial and stop if a device is missing.
 *   OLED shows "Calibrating... keep still" while the gyro is calibrated (~1 s).
 * Every 10 ms: read IMU, update roll/pitch (complementary filter in Attitude).
 * Every 50 ms: redraw the screen:
 *   left:  R and P in degrees, 1 decimal; "LEVEL" when |roll| and |pitch| are both <= 1 deg
 *   right: ring r 28 at (96, 32) with a cross, filled bubble r 5
 *   The bubble moves to the HIGH side, 15 deg = touches the ring, more = stays at the ring.
 * Sign test OK: bubble moves to the high side on both axes (bubble = CENTER + offset).
 * Wiring: IMU and OLED share SDA GPIO21 / SCL GPIO22, IMU 0x68, OLED 0x3C, both on 3V3.
 * Note: 2-colour OLED, rows 0-15 are yellow, so the top of the ring shows yellow.
 */
#include <Attitude.h>  // DuyImu library, also brings in Imu.h
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Button.h"  // Day 22 debounced button, next to the sketch

// --- screen layout ---
const int CENTER_X = 96;         // px, ring centre
const int CENTER_Y = 32;         // px
const int RING_RADIUS = 28;      // px
const int BUBBLE_RADIUS = 5;     // px
const int MAX_OFFSET_PX = 22;    // px, bubble touches the ring
const float MAX_ANGLE_DEG = 15;  // deg that maps to MAX_OFFSET_PX (float: keeps the ratio 1.47, not 1)
const float LEVEL_TOLERANCE_DEG = 1.0;  // deg, |angle| below this counts as level

// --- OLED ---
const int SCREEN_WIDTH = 128;  // px
const int SCREEN_HEIGHT = 64;  // px
const int OLED_ADDRESS = 0x3C;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);  // -1 = no reset pin

// --- accel offsets of THIS board, in g (printed once by runAccelCalibration) ---
const float ACCEL_X_OFFSET = -0.0304;
const float ACCEL_Y_OFFSET = 0.0227;
const float ACCEL_Z_OFFSET = 0.0667;

// --- timing ---
const float MICROSECOND_TO_SECOND = 1000000.0;
const unsigned long FILTER_INTERVAL_MS = 10;  // IMU + filter: small dt keeps the filter accurate
const unsigned long DRAW_INTERVAL_MS = 50;    // 20 frames/s is smooth enough for the eye
unsigned long lastRead = 0;
unsigned long lastFilterUs = 0;
unsigned long lastDraw = 0;

// --- angles (deg), written only by updateAngles() ---
Attitude att;

// --- zero button (GPIO4 to GND, internal pull-up) ---
Button zeroButton = { 4, true, true, 0, 50 };  // pin, lastReading, stableReading, lastChangeTime, debounce ms

// --- reference ("new zero"), written only when the button is pressed ---
bool isRefMode = false;  // true = angles shown relative to the saved reference
float refRoll = 0;       // deg, roll saved at the press
float refPitch = 0;      // deg

// Pure drawing, no logic: text on the left, ring + cross + bubble on the right.
void drawLevel(int bubbleX, int bubbleY, float roll, float pitch, bool isLevel) {
  display.clearDisplay();  // wipe the framebuffer
  display.setTextSize(1);
  display.setCursor(0, 8);
  display.print("R ");
  display.print(roll, 1);  // 1 decimal
  display.setCursor(0, 24);
  display.print("P ");
  display.print(pitch, 1);
  if (isLevel) {
    display.setTextSize(2);
    display.setCursor(0, 46);
    display.print("LEVEL");
  }
  display.drawCircle(CENTER_X, CENTER_Y, RING_RADIUS, SSD1306_WHITE);               // ring
  display.drawLine(CENTER_X - 4, CENTER_Y, CENTER_X + 4, CENTER_Y, SSD1306_WHITE);  // cross
  display.drawLine(CENTER_X, CENTER_Y - 4, CENTER_X, CENTER_Y + 4, SSD1306_WHITE);
  display.fillCircle(bubbleX, bubbleY, BUBBLE_RADIUS, SSD1306_WHITE);  // bubble
  display.display();                                                   // send 1024 bytes to the OLED
}

// Angle (deg) -> distance of the bubble from the ring centre (px), clamped to the ring.
int angleToOffset(float angleDeg) {
  int offset = angleDeg * MAX_OFFSET_PX / MAX_ANGLE_DEG;      // 22 px per 15 deg, float maths
  offset = constrain(offset, -MAX_OFFSET_PX, MAX_OFFSET_PX);  // keep the bubble inside the ring
  return offset;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);  // one I2C bus for IMU and OLED
  setUpButton(&zeroButton);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED not found");
    while (true) {}
  }
  display.setTextColor(SSD1306_WHITE);

  if (!imuBegin()) {  // default address 0x68
    Serial.println("IMU not found");
    while (true) {}
  }
  imuSetAccelOffset(ACCEL_X_OFFSET, ACCEL_Y_OFFSET, ACCEL_Z_OFFSET);

  // show the user what is happening while the gyro is calibrated
  Serial.println("Calibrating gyro... keep still");
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 24);
  display.println("Calibrating...");  // 25 chars would not fit on one 128 px line
  display.print("keep still");
  display.display();

  calibrateGyro();
  resetAttitude(&att);      // first updateAngles starts from the accel angle
  lastFilterUs = micros();  // so the first dt is ~10 ms, not the whole setup time
}

void loop() {
  unsigned long now = millis();

  // on event: a press is true for ONE pass only, so handle it here, outside any timer
  bool isPressed = buttonPressed(&zeroButton);
  if (isPressed) {
    isRefMode = !isRefMode;  // flip first, then act on the NEW mode
    if (isRefMode) {
      refRoll = att.roll;    // current angle becomes the new zero
      refPitch = att.pitch;
    } else {
      refRoll = 0;           // back to real gravity
      refPitch = 0;
    }
  }

  // every 10 ms: read, dt, update angles
  if (now - lastRead >= FILTER_INTERVAL_MS) {
    lastRead = now;
    ImuData imu;
    if (!readImu(&imu)) {
      Serial.println("IMU read error");
    } else {
      unsigned long nowUs = micros();
      float dt = (nowUs - lastFilterUs) / MICROSECOND_TO_SECOND;  // s
      lastFilterUs = nowUs;
      updateAngles(&att, &imu, dt);
    }
  }

  // every 50 ms: shown angles -> bubble position -> draw
  if (now - lastDraw >= DRAW_INTERVAL_MS) {
    lastDraw = now;
    float showRoll = att.roll - refRoll;  // subtract in DEGREES first, convert to px after
    float showPitch = att.pitch - refPitch;
    int offsetX = angleToOffset(showRoll);   // roll  -> left/right
    int offsetY = angleToOffset(showPitch);  // pitch -> up/down
    bool isLevel = fabs(showRoll) <= LEVEL_TOLERANCE_DEG && fabs(showPitch) <= LEVEL_TOLERANCE_DEG;
    int bubbleX = CENTER_X + offsetX;
    int bubbleY = CENTER_Y + offsetY;
    drawLevel(bubbleX, bubbleY, showRoll, showPitch, isLevel);
  }
}
