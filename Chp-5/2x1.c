// This just decreases some loop overhead, but minimal performance improvement
// as the critical path is still the same
int unrolling(int a[], int num) {
  int sum = 0;
  int i;
  for (i = 0; i < num - 1; i += 2) {
    sum += a[i] + a[i + 1];
  }
  for (; i < num; i++) {
    sum += a[i];
  }
  return sum;
}
