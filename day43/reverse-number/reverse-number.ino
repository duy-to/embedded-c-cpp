int reverseNumber(int n) {
  int r = 0;
  int sum = 0;
  while (n != 0) {
    r = n % 10;
    sum = sum *10 + r;
    n /= 10;
  }
  if (n < 0) return sum * -1;
  else return sum;
}

void setup() {
  Serial.begin(115200);
  Serial.println(reverseNumber(123));
  Serial.println(reverseNumber(1200));
  Serial.println(reverseNumber(5));
  Serial.println(reverseNumber(0));
  Serial.println(reverseNumber(-45));
}

void loop() {
  // put your main code here, to run repeatedly:
}
