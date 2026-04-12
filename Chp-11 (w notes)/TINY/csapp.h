#include <asm-generic/errno-base.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define RIO_BUFSIZE 8192

typedef struct {
  int rio_fd;       // file descriptor of the file we are doing reading for
  int rio_cnt;      // number of bytes that's left to be read
  char *rio_bufptr; // buffer pointer for next unread byte
  char rio_buffer[RIO_BUFSIZE]; // buffer that stores whatever we get from the
                                // file from rio_read
} rio_t;

ssize_t rio_readlineb(rio_t *rp, char *userbuf, size_t maxlen);
void rio_readinitb(rio_t *rp, int fd);
ssize_t rio_readnp(rio_t *rp, char *userbuf, size_t n);
ssize_t rio_readn(int fd, void *userbuf, size_t n);
ssize_t rio_writen(int fd, void *userbuf, size_t n);
int open_clientfd(char *hostname, char *port);
int open_listenfd(char *port);
