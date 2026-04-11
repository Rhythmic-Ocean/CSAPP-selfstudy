#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  if (argc != 2) {
    printf("Error: improper argument count.\n");
    return 0;
  }
  char *arg1 = malloc(7 * sizeof(char));
  arg1 = argv[1];
  long value = strtol(arg1, NULL, 10);
  printf("0x%lx\n", value);
  return 0;
}
