// Combining accumulators and reassotiation together for maximal performance
int unrolling(int a[], int num) {
  int a0 = 0;
  int a1 = 0;
  int i;
  for (i = 0; i < num - 3; i += 4) {
    a0 += (a[i] + a[i + 1]);
    a1 += (a[i + 2] + a[i + 3]);
  }
  int sum = a0 + a1;
  for (; i < num; i++) {
    sum += a[i];
  }
  return sum;
}
