#include <stdio.h>

double polyh(double a[], double x, long degree) {
  long i;
  double result = a[degree];
  for (i = degree - 1; i >= 0; i--)
    result = a[i] + x * result;
  return result;
}

double polyh1(double a[], double x, long degree) {
  long i, j;
  double result0 = a[degree];
  double result1 = a[0];
  double xpwr = x;
  for (i = degree - 1, j = 1; i > j; i--, j++) {
    result0 = (a[i] + x * result0);
    result1 += a[j] * xpwr;
    xpwr = x * xpwr;
  }
  double remenant = (i == j) ? a[i] * xpwr : 0;
  double result = (result1 + remenant) + (xpwr * result0 * x);
  return result;
}

double polyh2(double a[], double x, long degree) {
  long i;
  long even = (degree % 2 == 0) ? degree : degree - 1;
  long odd = (degree % 2 == 0) ? degree - 1 : degree;
  double eResult = 0;
  double oResult = 0;
  double x2 = x * x;
  while (even > 0 && odd > 0) {
    eResult = a[even] + x2 * eResult;
    oResult = a[odd] + x2 * oResult;
    printf("%ld, %ld \n", even, odd);
    even -= 2;
    odd -= 2;
  }
  eResult = a[0] + x2 * eResult;
  if (odd != -1)
    oResult = a[1] + x2 * oResult;
  double result = eResult + x * oResult;
  return result;
}

int main() {
  double a[] = {1.1, 2.2, 3.3, 4.4, 5.5};
  double x = 5;
  long degree = 5;
  double ans = polyh(a, x, degree);
  double ans1 = polyh1(a, x, degree);
  double ans2 = polyh2(a, x, degree);
  printf("%f\n%f\n%f\n", ans, ans1, ans2);
}
