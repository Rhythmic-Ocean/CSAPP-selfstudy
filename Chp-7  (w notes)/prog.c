#include <stdio.h>
int summ(int *a, int n);

int array[2] = {1, 2};

int main() {
  int val = summ(array, 2);
  printf("%d\n", val);
  return val;
}
