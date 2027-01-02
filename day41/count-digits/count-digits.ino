int digit1 = 12345;
int digit2 = 7;
int digit3 = 0;
int digit4 = -407;

int countDigits(int n) {
  int count = 0;
  if (n == 0) {
    return 1;
  } else {
    while (n != 0) {
      n /= 10;
      count++;
    }
    return count;
  }
}

void setup() {
  Serial.begin(115200);
  int n = countDigits(digit1);
  Serial.println(n);
  n = countDigits(digit2);
  Serial.println(n);
  n = countDigits(digit3);
  Serial.println(n);
  n = countDigits(digit4);
  Serial.println(n);
}

void loop() {
  // put your main code here, to run repeatedly:
}
