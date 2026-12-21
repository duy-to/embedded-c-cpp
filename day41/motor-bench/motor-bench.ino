struct Motor {
  const char* name;
  int motorPin;
  int motorPercent;
  int targetPercent;
};

const int BENCH_MIN_PERCENT = 0;
const int BENCH_MAX_PERCENT = 30;
const int FR_MOTOR = 16;
const int FL_MOTOR = 18;
const int RR_MOTOR = 17;
const int RL_MOTOR = 32;

Motor motors[] = { { "fr", FR_MOTOR, 0, 0 },
                   { "fl", FL_MOTOR, 0, 0 },
                   { "rr", RR_MOTOR, 0, 0 },
                   { "rl", RL_MOTOR, 0, 0 } };

const int motorCount = sizeof(motors) / sizeof(motors[0]);

const int RAMP_UP_STEP = 1;    // % per ramp step going up
const int RAMP_DOWN_STEP = 3;  // % per ramp step going down
const unsigned long RAMP_INTERVAL_MS = 10;

bool isArmed = false;  // written only by armMotor / disarmMotor
unsigned long lastRampMs = 0;

void armMotor() {
  isArmed = true;
  for (int i = 0; i < motorCount; i++) {
    motors[i].targetPercent = 0;  // start from 0 after ARM
  }
  Serial.println("[motor] ARMED");
}

void disarmMotor(const char* reason) {
  isArmed = false;
  for (int i = 0; i < motorCount; i++) {
    motors[i].motorPercent = 0;
    motors[i].targetPercent = 0;
  }
  Serial.printf("[motor] DISARMED: %s\n", reason);
}

const char* armText() {
  return isArmed ? "ARMED" : "DISARMED";
}

void writeMotor(Motor* m) {
  int duty = map(m->motorPercent, 0, 100, 0, 255);
  analogWrite(m->motorPin, duty);
}

void applyMotor(unsigned long now) {
  if (now - lastRampMs >= RAMP_INTERVAL_MS) {
    lastRampMs = now;
    for (int i = 0; i < motorCount; i++) {
      rampMotor(&motors[i]);
      writeMotor(&motors[i]);
    }
  }
}

void rampMotor(Motor* m) {
  int goal = m->targetPercent;
  if (!isArmed) goal = 0;
  if (m->motorPercent < goal) {
    m->motorPercent += RAMP_UP_STEP;
    m->motorPercent = (m->motorPercent > goal) ? goal : m->motorPercent;
  } else if (m->motorPercent > goal) {
    m->motorPercent -= RAMP_DOWN_STEP;
    m->motorPercent = (m->motorPercent < goal) ? goal : m->motorPercent;
  }
}

bool isNumber(String text) {
  if (text.length() == 0) {
    return false;
  }
  for (int i = 0; i < text.length(); i++) {
    if (!isDigit(text[i])) {
      return false;
    }
  }
  return true;
}

String readCommand() {
  if (Serial.available() == 0) return "";
  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toLowerCase();
  if (command.length() == 0) return "";
  return command;
}

int findMotor(String wanted) {
  for (int i = 0; i < motorCount; i++) {
    if (wanted == motors[i].name) {
      return i;
    }
  }
  return -1;
}

void handleCommand(String command) {
  if (command == "arm") {
    armMotor();
    return;
  }

  if (command == "stop") {
    disarmMotor("STOP");
    return;
  }

  if (command == "status") {
    for (int i = 0; i < motorCount; i++) {
      const char* name = motors[i].name;
      int pin = motors[i].motorPin;
      int targetPercent = motors[i].targetPercent;
      int currentPercent = motors[i].motorPercent;
      Serial.printf("%s pin %d  target %d %%  now %d %%\n", name, pin, targetPercent, currentPercent);
    }
    Serial.println(armText());
    return;
  }

  if (!isArmed) {
    Serial.println("[motor] ignored: disarmed");
    return;
  }

  int spaceIndex = command.indexOf(' ');
  if (spaceIndex == -1) {
    Serial.println("need: <motor> <0-30>, e.g. fr 20");
    return;
  }
  String name = command.substring(0, spaceIndex);
  String valueText = command.substring(spaceIndex + 1);
  if (!isNumber(valueText)) {
    Serial.println("[motor] rejected: invalid value");
    return;
  }
  int newPercent = valueText.toInt();
  if (newPercent < BENCH_MIN_PERCENT || newPercent > BENCH_MAX_PERCENT) {
    Serial.println("[motor] rejected: 0..30 only");
    return;
  }
  if (name == "all") {
    for (int i = 0; i < motorCount; i++) {
      motors[i].targetPercent = newPercent;
    }
    Serial.printf("[motor] All -> %d %%\n", newPercent);
    return;
  }
  int motorIndex = findMotor(name);
  if (motorIndex == -1) {
    Serial.printf("[motor] unknown motor: %s\n", name.c_str());
    return;
  }
  int oldPercent = motors[motorIndex].targetPercent;
  motors[motorIndex].targetPercent = newPercent;
  Serial.printf("[motor] %s %d -> %d %%\n", motors[motorIndex].name, oldPercent, newPercent);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Commands: arm, stop, status, fl|fr|rr|rl|all <0-30>");
  for (int i = 0; i < motorCount; i++) { pinMode(motors[i].motorPin, OUTPUT); }
}

void loop() {
  unsigned long now = millis();
  String command = readCommand();
  if (command.length() > 0) {
    handleCommand(command);
  }
  applyMotor(now);
}
