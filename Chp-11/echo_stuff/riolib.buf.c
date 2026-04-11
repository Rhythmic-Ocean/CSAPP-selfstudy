#include "riolib.h"
#include <asm-generic/errno-base.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void rio_readinitb(rio_t *rp, int fd) {
  rp->rio_fd = fd;
  rp->rio_cnt = 0;
  rp->rio_bufptr = rp->rio_buffer;
}

/* buffered version of unix's default read() function*/
/* the buffer is stored in rp->rio_buffer and read into userbuf in bits of n
 * as*/
/* requested when there's no more stuff to read in rp's internal buffer it reads
 more chunk from the file*/
static ssize_t rio_read(rio_t *rp, char *userbuf, size_t n) {
  int cnt;
  while (rp->rio_cnt <= 0) {
    rp->rio_cnt = read(rp->rio_fd, rp->rio_buffer, sizeof(rp->rio_buffer));
    if (rp->rio_cnt < 0) {
      if (errno != EINTR) {
        return -1;
      }
    } else if (rp->rio_cnt == 0) {
      return 0;
    } else {
      rp->rio_bufptr = rp->rio_buffer;
    }
  }
  cnt = n;
  if (rp->rio_cnt < n) {
    cnt = rp->rio_cnt;
  }
  memcpy(userbuf, rp->rio_buffer, cnt);
  rp->rio_bufptr += cnt;
  rp->rio_cnt -= cnt;
  return cnt;
}

/*reading one line at a time!! uses rio_read to accomplish this as reading each
 * character at a time just to search for \n would be quite foolish*/
ssize_t rio_readlineb(rio_t *rp, char *userbuf, size_t maxlen) {
  int n, rc;
  char c, *buf = userbuf;
  for (n = 1; n < maxlen; n++) {
    if ((rc = rio_read(rp, &c, 1)) == 1) {
      *buf++ = c;
      if (c == '\n') {
        n++;
        break;
      }
    } else if (rc == 0) {
      if (n == 1) { // nothing was read
        return 0;
      } else { // got eof before \n
        break;
      }
    } else {
      return -1; // got some kind of error
    }
  }
  *buf = 0;
  return n - 1;
}

/*similar to rio_readn but buffered version of that. i.e it can handle both
 * short count and do buffer for more effeciency*/
ssize_t rio_readnp(rio_t *rp, char *userbuf, size_t n) {
  size_t n_left = n;
  ssize_t n_read;
  char *buf = userbuf;
  while (n_left > 0) {
    if ((n_read = rio_read(rp, buf, n)) < 0) {
      return -1; // some error happened (check for EINTR's already done in
                 // rio_read)
    } else if (n_read == 0) // encountered eof
      break;
    n_left -= n_read;
    buf += n_read;
  }
  return (n -
          n_left); /*returning however many of the requested bytes were read*/
}
