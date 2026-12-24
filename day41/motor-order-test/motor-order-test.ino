struct Motor {
  const char* name;
  int motorPin;
  int motorPercent;
  int targetPercent;
};

enum TestPhase { PHASE_IDLE,
                 PHASE_SPIN,
                 PHASE_PAUSE };
TestPhase testPhase = PHASE_IDLE;  // the ONLY "is a test running?" variable
unsigned long phaseStartMs = 0;
int testIndex = 0;

const unsigned long TEST_SPIN_MS = 1500;
const unsigned long TEST_PAUSE_MS = 500;
const int TEST_PERCENT = 15;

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

void applyMotor(unsigned long now) {
  if (now - lastRampMs >= RAMP_INTERVAL_MS) {
    lastRampMs = now;
    for (int i = 0; i < motorCount; i++) {
      rampMotor(&motors[i]);
      writeMotor(&motors[i]);
    }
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

bool isTestRunning() {
  return testPhase != PHASE_IDLE;
}

bool hasNonZeroTarget() {
  for (int i = 0; i < motorCount; i++) {
    if (motors[i].targetPercent != 0) {
      return true;
    }
  }
  return false;
}

// ---- motor order test: IDLE -> (SPIN -> PAUSE) x4 -> IDLE ----
void startSpin(unsigned long now) {
  testPhase = PHASE_SPIN;
  phaseStartMs = now;
  motors[testIndex].targetPercent = TEST_PERCENT;
  Serial.printf("[test] %d/%d %s (pin %d)\n", testIndex + 1, motorCount,
                motors[testIndex].name, motors[testIndex].motorPin);
}

void startPause(unsigned long now) {
  testPhase = PHASE_PAUSE;
  phaseStartMs = now;
  motors[testIndex].targetPercent = 0;
}

void startTest(unsigned long now) {
  testIndex = 0;
  Serial.println("[test] start");
  startSpin(now);
}

void updateTest(unsigned long now) {
  switch (testPhase) {
    case PHASE_IDLE:
      break;  // nothing to do: waiting for the "test" command
    case PHASE_SPIN:
      if (now - phaseStartMs >= TEST_SPIN_MS) {
        startPause(now);
      }
      break;
    case PHASE_PAUSE:
      if (now - phaseStartMs >= TEST_PAUSE_MS) {
        testIndex++;
        if (testIndex >= motorCount) {
          testPhase = PHASE_IDLE;
          Serial.println("[test] done");
          break;
        }
        startSpin(now);
      }
      break;
  }
}

void printHelp() {
  Serial.println("commands:");
  Serial.println("  arm            enable motors (targets reset to 0)");
  Serial.println("  stop           disarm, all motors to 0 now");
  Serial.println("  status         show pin, target and current % of each motor");
  Serial.println("  <motor> <0-30> set target %, e.g. fr 20");
  Serial.println("  test           spin each motor in turn (15%, 1.5 s)");
  Serial.println("  help           show this list");
  Serial.print("motors:");
  for (int i = 0; i < motorCount; i++) {
    Serial.print(" ");
    Serial.print(motors[i].name);
  }
  Serial.println();
}

void handleCommand(String command) {
  if (command == "help") {
    printHelp();
    return;
  }

  if (command == "arm") {
    armMotor();
    return;
  }

  if (command == "stop") {
    if (isTestRunning()) {
      Serial.println("[test] aborted");
    }
    testPhase = PHASE_IDLE;
    disarmMotor("STOP");
    return;
  }

  if (command == "status") {
    for (int i = 0; i < motorCount; i++) {
      Serial.printf("%s pin %d  target %d %%  now %d %%\n", motors[i].name,
                    motors[i].motorPin, motors[i].targetPercent, motors[i].motorPercent);
    }
    Serial.println(armText());
    return;
  }

  if (command == "test") {
    if (!isArmed) {
      Serial.println("[test] refused: disarmed");
      return;
    }
    if (isTestRunning()) {
      Serial.println("[test] refused: already running");
      return;
    }
    if (hasNonZeroTarget()) {
      Serial.println("[test] refused: motors not at 0");
      return;
    }
    startTest(millis());
    return;
  }

  if (isTestRunning()) {
    Serial.println("[motor] busy: test running");
    return;
  }

  int spaceIndex = command.indexOf(' ');
  if (spaceIndex == -1) {
    Serial.println("unknown command, type help");
    return;
  }

  if (!isArmed) {
    Serial.println("[motor] ignored: disarmed");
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
    Serial.printf("[motor] all -> %d %%\n", newPercent);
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
  Serial.println("Type help for commands");
  for (int i = 0; i < motorCount; i++) {
    pinMode(motors[i].motorPin, OUTPUT);
  }
}

void loop() {
  unsigned long now = millis();
  String command = readCommand();
  if (command.length() > 0) {
    handleCommand(command);
  }
  updateTest(now);
  applyMotor(now);
}
