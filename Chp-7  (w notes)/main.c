#include <stdio.h>

extern int summ(int a, int b);
extern int mull(int a, int b);

int main() {
  int su = summ(1, 2);
  int mu = mull(1, 2);
  printf("%d\n%d\n", su, mu);
  return 0;
}
