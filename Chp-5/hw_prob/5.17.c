#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

void *basic_memset(void *s, int c, size_t n) {
  size_t cnt = 0;
  size_t K = sizeof(unsigned long);
  unsigned char cha = (unsigned char)c;

  unsigned char *schar = s;

  while ((((uintptr_t)schar % (K)) != 0) && cnt < n) {
    *schar++ = (unsigned char)c;
    cnt++;
  }

  unsigned long lng = (unsigned long)cha;

  for (int i = 0; i < 8 - 1; i++) {
    lng <<= 8;
    lng |= cha;
  }
  unsigned long *slong = s;
  slong += cnt;
  while ((int)cnt < (int)((int)n - K - 1)) {
    *slong++ = lng;
    cnt += K;
  }
  schar = s;
  schar += cnt;
  while (cnt < n) {
    *schar++ = (unsigned char)c;
    cnt++;
  }
  return s;
}

int main() {
  size_t siz = 4;
  void *x = malloc(siz);
  void *s = basic_memset(x, 65, siz);
  unsigned char *cha = s;
  for (int i = 0; i < (int)siz; i++) {
    printf("%c", cha[i]);
  }
  printf("\n");
  free(x);
  return 0;
}
