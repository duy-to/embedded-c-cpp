/*
 * tilt-alarm (Day 33, M3)
 * Crash detection: tilt angle (roll, pitch) from MPU6050/6500 + complementary filter (from M2),
 * with a two-threshold state machine (hysteresis) so noise near the limit can't flip the state.
 * Startup: WHO_AM_I check (0x68 or 0x70, else "IMU not found" and stop), wake,
 *   gyro +-2000 dps, gyro calibration (~1 s, keep still). Accel offsets are consts from accel-calibrate.
 * Every 10 ms: read IMU (14-byte burst), update roll/pitch, then check the tilt state:
 *   LEVEL  -> TILTED when |roll| > 45 OR  |pitch| > 45 (one bad axis is enough)
 *   TILTED -> LEVEL  when |roll| < 40 AND |pitch| < 40 (both axes must be safe)
 *   Between 40 and 45 the state stays as it was (dead band).
 *   On each change only: one line "LEVEL -> TILTED at roll 46.20 pitch 3.10".
 * While TILTED: red LED and buzzer blink together every 200 ms. Back to LEVEL: both off.
 *   (On the real drone this is where the motors get switched off.)
 * Plotter print is commented out so only the state lines show.
 * Wiring: SDA GPIO21, SCL GPIO22, VCC 3V3, AD0 open (0x68), red LED GPIO18 (220 ohm), buzzer GPIO19.
 */
#include <Wire.h>

// --- pins ---
const int ledPin = 18;
const int buzzerPin = 19;

// --- alarm blink ---
const unsigned long LED_BLINKS_INTERVAL = 200;
unsigned long lastBlinked = 0;
bool isOn = false;

// --- I2C address and registers ---
const int IMU_ADDR = 0x68;
const int REG_WHO_AM_I = 0x75;
const int REG_PWR_MGMT_1 = 0x6B;
const int REG_GYRO_CONFIG = 0x1B;   // REG_ = locker number
const int REG_ACCEL_XOUT_H = 0x3B;  // 0x3B..0x48: AX AY AZ TEMP GX GY GZ, H before L
const int REG_GYRO_XOUT_H = 0x43;
const int ID_MPU6050 = 0x68;
const int ID_MPU6500 = 0x70;
const int GYRO_FS_2000 = 3;  // value for GYRO_CONFIG bits 4-3

// --- scales and calibration ---
const float ACCEL_SCALE = 16384.0;  // counts per g (+-2 g)
const float GYRO_SCALE = 16.4;      // counts per deg/s (+-2000)
const int GYRO_CALIBRATION_SAMPLES = 200;

// accel offsets in g, from accel-calibrate (M1, face-up, 2026-12-06)
const float ACCEL_X_OFFSET = -0.0304;
const float ACCEL_Y_OFFSET = 0.0227;
const float ACCEL_Z_OFFSET = 0.0667;

// --- filter ---
const float GYRO_WEIGHT = 0.98;  // accel weight = 1 - GYRO_WEIGHT

// --- timing ---
const float MICROSECOND_TO_SECOND = 1000000.0;
const unsigned long FILTER_INTERVAL_MS = 10;
unsigned long lastRead = 0;
const unsigned long PRINT_INTERVAL_MS = 100;
unsigned long lastPrinted = 0;
unsigned long lastFilterUs = 0;

// --- globals ---
int16_t gyroXOffset = 0;  // raw, measured at start, so variables, not const
int16_t gyroYOffset = 0;
int16_t gyroZOffset = 0;
float accRoll = 0;  // deg, angles written only by updateAngles()
float accPitch = 0;
float gyroRoll = 0;
float roll = 0;
float pitch = 0;

struct ImuData {
  float ax, ay, az;  // g
  float gx, gy, gz;  // deg/s
};

enum State { STATE_LEVEL, STATE_TILTED };
State state = STATE_LEVEL;  // written only by updateTiltState()

// --- I2C helpers ---
bool startRead(byte reg, int count) {  // point at reg, ask for count bytes
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  return Wire.requestFrom(IMU_ADDR, count) == count;
}

byte readRegister(byte reg) {
  startRead(reg, 1);
  return Wire.read();  // 0xFF if nothing came
}

void writeRegister(byte reg, byte value) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

int16_t readInt16() {
  byte high = Wire.read();
  byte low = Wire.read();
  return (int16_t)((high << 8) | low);
}

// --- IMU ---
void calibrateGyro() {  // writes the globals directly
  int32_t sumX = 0, sumY = 0, sumZ = 0;
  for (int i = 0; i < GYRO_CALIBRATION_SAMPLES; i++) {
    startRead(REG_GYRO_XOUT_H, 6);
    sumX += readInt16();
    sumY += readInt16();
    sumZ += readInt16();
    delay(5);  // spread samples over ~1 s (setup only)
  }
  gyroXOffset = sumX / GYRO_CALIBRATION_SAMPLES;
  gyroYOffset = sumY / GYRO_CALIBRATION_SAMPLES;
  gyroZOffset = sumZ / GYRO_CALIBRATION_SAMPLES;
}

bool readImu(ImuData* data) {
  if (!startRead(REG_ACCEL_XOUT_H, 14)) {
    return false;
  }
  int16_t accelX = readInt16();
  int16_t accelY = readInt16();
  int16_t accelZ = readInt16();
  readInt16();  // skip temperature
  int16_t gyroX = readInt16();
  int16_t gyroY = readInt16();
  int16_t gyroZ = readInt16();
  data->ax = (accelX / ACCEL_SCALE) - ACCEL_X_OFFSET;  // to g first, then subtract offset (g)
  data->ay = (accelY / ACCEL_SCALE) - ACCEL_Y_OFFSET;
  data->az = (accelZ / ACCEL_SCALE) - ACCEL_Z_OFFSET;
  data->gx = (gyroX - gyroXOffset) / GYRO_SCALE;  // offset is raw: subtract first, then divide
  data->gy = (gyroY - gyroYOffset) / GYRO_SCALE;
  data->gz = (gyroZ - gyroZOffset) / GYRO_SCALE;
  return true;
}

// --- angles ---
void updateAngles(const ImuData* data, float dt) {
  static bool isFirstRead = true;
  accRoll = atan2(data->ay, data->az) * RAD_TO_DEG;
  accPitch = atan2(-data->ax, sqrt(data->az * data->az + data->ay * data->ay)) * RAD_TO_DEG;
  if (isFirstRead) {  // start from the accel angle, no ramp up from 0
    roll = accRoll;
    pitch = accPitch;
    isFirstRead = false;
  } else {
    gyroRoll = gyroRoll + data->gx * dt;
    roll = GYRO_WEIGHT * (roll + data->gx * dt) + (1 - GYRO_WEIGHT) * accRoll;     // roll: around X, pairs with gx
    pitch = GYRO_WEIGHT * (pitch + data->gy * dt) + (1 - GYRO_WEIGHT) * accPitch;  // pitch: around Y, pairs with gy
  }
}

void printAngles() {  // Serial Plotter format label:value, comma separated
  Serial.printf("accRoll:%.2f,gyroRoll:%.2f,roll:%.2f,pitch:%.2f\n", accRoll, gyroRoll, roll, pitch);
}

// --- tilt alarm (hysteresis: enter > 45, leave < 40) ---
void updateTiltState(unsigned long now) {
  if (state == STATE_LEVEL && (fabs(pitch) > 45 || fabs(roll) > 45)) {
    state = STATE_TILTED;
    Serial.printf("LEVEL -> TILTED at roll %.2f pitch %.2f\n", roll, pitch);
  } else if (state == STATE_TILTED && (fabs(roll) < 40 && fabs(pitch) < 40)) {
    state = STATE_LEVEL;
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
    isOn = false;  // next alarm starts with the LED on
    Serial.printf("TILTED -> LEVEL  at roll %.2f pitch %.2f\n", roll, pitch);
  }
  if (state == STATE_TILTED && (now - lastBlinked >= LED_BLINKS_INTERVAL)) {
    lastBlinked = now;
    isOn = !isOn;
    digitalWrite(ledPin, isOn);
    if (isOn) {
      tone(buzzerPin, 1000, 200);
    } else {
      noTone(buzzerPin);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  byte id = readRegister(REG_WHO_AM_I);
  Serial.printf("WHO_AM_I = 0x%X\n", id);
  if (id != ID_MPU6050 && id != ID_MPU6500) {
    Serial.println("IMU not found");
    while (true) {}
  }

  writeRegister(REG_PWR_MGMT_1, 0x00);                // wake up
  writeRegister(REG_GYRO_CONFIG, GYRO_FS_2000 << 3);  // +-2000 dps

  Serial.println("Calibrating gyro... keep still");
  calibrateGyro();
  Serial.printf("Gyro offset: %d %d %d\n", gyroXOffset, gyroYOffset, gyroZOffset);
  lastFilterUs = micros();  // so the first dt is ~10 ms, not the whole setup time
}

void loop() {
  unsigned long now = millis();
  unsigned long nowUs = micros();

  // every 10 ms: read, dt, update angles, then check the tilt state on the new angle
  ImuData imu;
  if (now - lastRead >= FILTER_INTERVAL_MS) {
    lastRead = now;
    if (!readImu(&imu)) {
      Serial.println("IMU read error");
    } else {
      float dt = (nowUs - lastFilterUs) / MICROSECOND_TO_SECOND;
      lastFilterUs = nowUs;
      updateAngles(&imu, dt);
      updateTiltState(now);
    }
  }
  // every 100 ms: one Plotter line (off in M3 so the state lines are readable)
  if (now - lastPrinted >= PRINT_INTERVAL_MS) {
    lastPrinted = now;
    // printAngles();
  }
}
