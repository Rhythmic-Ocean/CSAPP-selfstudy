#include <errno.h>
#include <unistd.h>

// Unbuffered rio read/write imlementation
ssize_t rio_readn(int fd, void *userbuf, size_t n) {
  int nread;
  int nleft = n;
  char *buf = userbuf;
  while (nleft > 0) {
    if ((nread = read(fd, buf, nleft)) < 0) {
      if (errno == EINTR) {
        nread = 0;
      } else {
        return -1;
      }
    } else if (nread == 0) {
      break;
    }
    nleft -= nread;
    buf += nread;
  }
  return n - nleft; /*returning however many of the requested bytes were read*/
}

ssize_t rio_writen(int fd, void *userbuf, size_t n) {
  int nwrite;
  int nleft = n;
  char *buf = userbuf;
  while (nleft > 0) {
    if ((nwrite = write(fd, buf, nleft)) < 0) {
      if (errno == EINTR) {
        nwrite = 0;
      } else {
        return -1;
      }
    } else if (nwrite == 0) {
      break;
    }
    nleft -= nwrite;
    buf += nwrite;
  }
  return n - nleft; /*returning however many of the requested bytes were read*/
}
