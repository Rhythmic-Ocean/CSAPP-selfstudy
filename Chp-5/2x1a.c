// Can provide some real performance gain as the operation (a[i] + a[i+1]) can
// now be performed independent of sum in parallel. This acheives ILP
// (Instruction lvl Parallelism)
int unrolling(int a[], int num) {
  int sum = 0;
  int i;
  for (i = 0; i < num - 1; i += 2) {
    sum += (a[i] + a[i + 1]);
  }
  for (; i < num; i++) {
    sum += a[i];
  }
  return sum;
}
