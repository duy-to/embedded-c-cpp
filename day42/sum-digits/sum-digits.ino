int sumDigits(int n) {
  int sum = 0;
  if (n == 0) { return 0; }
  while (n != 0) {
    sum += abs(n % 10);
    n /= 10;
  }
  return sum;
}
void setup() {
  Serial.begin(115200);
  Serial.println(sumDigits(123));
  Serial.println(sumDigits(0));
  Serial.println(sumDigits(-45));
  Serial.println(sumDigits(7));
}

void loop() {
  // put your main code here, to run repeatedly:
}
