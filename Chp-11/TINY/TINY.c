#include "csapp.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv) {
  typedef struct sockaddr SA;
  int listenfd, connfd;
  struct sockaddr_storage sockadr;
  if (argc != 0) {
    fprintf(stderr, "Invalid usage. Usage: %s <port>\n", argv[0]);
  }
  if ((listenfd = open_listenfd(argv[1])) == -1) {
    fprintf(stderr, "Error opening a listening socket for port %s\n", argv[1]);
  }
  fprintf(stdout, "Listening for connections...\n");
  while (1) {
    if ((connfd = connect(listenfd, (SA *)&sockadr,
                          sizeof(struct sockaddr_storage))) != 0) {
      fprintf(stderr, "Some error occured during binding.\n");
      exit(1);
    }
    close(connfd);
  }
  close(listenfd);
}
