long readNumber() {
  if (Serial.available() > 0) {
    long value = Serial.parseInt();
    delay(10);
    while (Serial.available() > 0) {
      Serial.read();
    }
    return value;
  }
  return -1;
}


bool isPrime(long n) {
  if (n < 2) return false; 

  for (long i = 2; i * i <= n; i++) {
    if (n % i == 0) {
      return false; 
    }
  }

  return true; 
}

const char* showIsPrime(bool result) {
  return result ? "True" : "False";
}

void setup() {
  Serial.begin(115200);
  Serial.println("Enter an integer: ");
}

void loop() {
  long n = readNumber();

  if (n != -1) {
    Serial.print(n);
    Serial.print(" -> ");
    Serial.println(showIsPrime(isPrime(n)));
  }
}
