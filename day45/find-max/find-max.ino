const int mixedNums[]    = {3, 9, 2};
const int negativeNums[] = {-5, -2, -8};
const int singleNum[]    = {7};
const int repeatedNums[] = {4, 4, 1, 4};

const int mixedCount    = sizeof(mixedNums) / sizeof(mixedNums[0]);
const int negativeCount = sizeof(negativeNums) / sizeof(negativeNums[0]);
const int singleCount   = sizeof(singleNum) / sizeof(singleNum[0]);
const int repeatedCount = sizeof(repeatedNums) / sizeof(repeatedNums[0]);

// Returns the largest value in a[0..count-1]. count must be >= 1.
int findMax(const int a[], int count) {
  int largestNum = a[0];
  for (int i = 1; i < count; i++) {
    if (largestNum < a[i]) {
      largestNum = a[i];
    }
  }
  return largestNum;
}

void setup() {
  Serial.begin(115200);
  Serial.println(findMax(mixedNums, mixedCount));
  Serial.println(findMax(negativeNums, negativeCount));
  Serial.println(findMax(singleNum, singleCount));
  Serial.println(findMax(repeatedNums, repeatedCount));
}

void loop() {
}
