#include "memlib.h"
#include <iso646.h>
#include <stddef.h>

#define WSIZE 4
#define DSIZE 8
#define CHUNKSIZE (1 << 12)

#define MAX(x, y) ((x) > (y)) ? (x) : (y)

#define PACK(size, alloc) ((size) | (alloc))

#define GET(p) (*(unsigned int *)(p))
#define PUT(p, value) (*(unsigned int *)(p) = value)

#define GET_SIZE(p) (GET(p) & ~0x7)
#define GET_ALLOC(p) (GET(p) & 0x1)

#define HDPR(bp) ((char *)(bp) - WSIZE)
#define FTPR(bp) ((char *)(bp) + GET_SIZE(HDPR(bp)) - DSIZE)

#define NEXT_BLKP(bp) ((char *)(bp) + GET_SIZE((char *)(bp) - WSIZE))
#define PREV_BLKP(bp) ((char *)(bp) - GET_SIZE((char *)(bp) - DSIZE))

static char *heap_listp = 0;
#ifdef NEXT_FIT
static char *rover;
#endif

static void *coalesce(void *bp) {
  size_t prev_alloc = GET_ALLOC(FTPR(PREV_BLKP(bp)));
  size_t next_alloc = GET_ALLOC(HDPR(NEXT_BLKP(bp)));
  size_t size = GET_SIZE(HDPR(bp));

  if (prev_alloc && next_alloc) {
    return bp;
  } else if (prev_alloc && !next_alloc) {
    size += GET_SIZE(HDPR(NEXT_BLKP(bp)));
    PUT(HDPR(bp), PACK(size, 0));
    PUT(FTPR(bp), PACK(size, 0));
  } else if (!prev_alloc && next_alloc) {
    size += GET_SIZE(HDPR(PREV_BLKP(bp)));
    PUT(FTPR(bp), PACK(size, 0));
    PUT(HDPR(PREV_BLKP(bp)), PACK(size, 0));
    bp = PREV_BLKP(bp);
  } else {
    size += GET_SIZE(HDPR(PREV_BLKP(bp))) + GET_SIZE(HDPR(NEXT_BLKP(bp)));
    PUT(HDPR(PREV_BLKP(bp)), PACK(size, 0));
    PUT(FTPR(NEXT_BLKP(bp)), PACK(size, 0));
    bp = PREV_BLKP(bp);
  }
  return bp;
}

static void *extend_heap(size_t words) {
  char *bp;
  size_t size;

  size = (words % 2) ? (words + 1) * WSIZE : words * WSIZE;
  if ((long)(bp = mem_sbrk(size)) == -1)
    return NULL;

  PUT(HDPR(bp), PACK(size, 0));
  PUT(FTPR(bp), PACK(size, 0));
  PUT(HDPR(NEXT_BLKP(bp)), PACK(0, 1));

  return coalesce(bp);
}

int mm_init(void) {
  if ((heap_listp = mem_sbrk(4 * WSIZE)) == (void *)-1) {
    return -1;
  }
  PUT(heap_listp, 0);
  PUT(heap_listp + (1 * WSIZE), PACK(DSIZE, 1));
  PUT(heap_listp + (2 * WSIZE), PACK(DSIZE, 1));
  PUT(heap_listp + (3 * WSIZE), PACK(0, 1));
  heap_listp += (2 * WSIZE);

  if (extend_heap(CHUNKSIZE / WSIZE) == NULL)
    return -1;
  return 0;
}

static void *find_fit(size_t asize) {
  char *bp = heap_start();
  bp += 4 * WSIZE;
  size_t size;
  while (GET_SIZE(bp) > 0) {
    if (GET_ALLOC(bp) == 0 && GET_SIZE(bp) >= asize) {
      return (bp + WSIZE);
    }
    bp += GET_SIZE(bp);
  }
  return NULL;
}

static void place(void *bp, size_t asize) {
  size_t b_size = GET_SIZE(HDPR(bp));
  if (b_size - asize > (2 * DSIZE)) {
    PUT(HDPR(bp), PACK(asize, 1));
    PUT(FTPR(bp), PACK(asize, 1));
    PUT(HDPR(bp + asize), PACK(b_size - asize, 0));
    PUT(FTPR(bp + asize), PACK(b_size - asize, 0));
    return;
  }
  PUT(HDPR(bp), PACK(b_size, 1));
  PUT(FTPR(bp), PACK(b_size, 1));
  return;
}

void mm_free(void *bp) {
  size_t size = GET_SIZE(HDPR(bp));
  PUT(HDPR(bp), PACK(size, 0));
  PUT(FTPR(bp), PACK(size, 0));
  coalesce(bp);
}

void *mm_malloc(size_t size) {
  size_t asize;
  size_t extendsize;
  char *bp;

  if (size == 0)
    return NULL;

  if (size <= DSIZE)
    asize = 2 * DSIZE;
  else
    asize = DSIZE * ((size + (DSIZE) + (DSIZE - 1)) / DSIZE);
  if ((bp = find_fit(asize)) != NULL) {
    place(bp, asize);
    return bp;
  }

  extendsize = MAX(asize, CHUNKSIZE);
  if ((bp = extend_heap(extendsize / WSIZE)) == NULL)
    return NULL;
  place(bp, asize);
  return bp;
}
