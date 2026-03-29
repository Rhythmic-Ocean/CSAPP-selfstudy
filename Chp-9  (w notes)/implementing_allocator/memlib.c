#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

static char *mem_heap;
static char *mem_brk;
static char *mem_max_addr;

#define MAX_HEAP (20 * (1 << 20))

void mem_init(void) {
  mem_heap = (char *)malloc(MAX_HEAP);
  mem_brk = (char *)mem_heap;
  mem_max_addr = (char *)(mem_heap + MAX_HEAP);
}

void *mem_sbrk(int incr) {
  char *old_brk = mem_brk;

  if ((incr < 0) || ((mem_brk + incr) > mem_max_addr)) {
    errno = ENOMEM;
    fprintf(stderr, "ERROR: mem_sbrk failed!! Ran out of memory...\n");
    return (void *)-1; // basically turns on all the bits under the hood
                       // (pointer is in two's complement and -1 means all
                       // truned on), gurenteeing a value that's impossible
  }
  mem_brk += incr;
  return (void *)old_brk;
}

void *heap_start(void) { return mem_heap; }

static void *find_fit(size_t asize) {
  char *bp = mem_heap;
  bp += 4 * WSIZE;
}
