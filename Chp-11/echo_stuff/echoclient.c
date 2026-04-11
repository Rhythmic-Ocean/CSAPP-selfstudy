#include "csapp.h"
#include <stdio.h>
#include <stdlib.h>
#define MAXLINES 1024

int main(int argc, char **argv) {
  int clientfd, bytes_nr;
  rio_t rio;
  char *host, *port, buf[MAXLINES];

  if (argc != 3) {
    fprintf(stderr, "wrong usage, do %s <host> <port>\n", argv[0]);
    exit(1);
  }
  host = argv[1];
  port = argv[2];

  if ((clientfd = open_clientfd(host, port)) == -1) {
    fprintf(stdout, "Failed opening client socket\n");
    exit(1);
  }
  fprintf(stdout, "Connected with server%s:%s. File descriptor: %d\n", host,
          port, clientfd);
  rio_readinitb(&rio, clientfd);
  while (fgets(buf, MAXLINES, stdin) != NULL) {
    if (((bytes_nr = rio_writen(clientfd, buf, strlen(buf))) != strlen(buf))) {
      fprintf(stdout, "Bytes not written: %d\n", bytes_nr);
    }
    if ((rio_readlineb(&rio, buf, MAXLINES)) <= 1) {
      fprintf(stdout, "Read nothing or some error occured!\n");
    }
    fputs(buf, stdout);
  }
  close(clientfd);
  exit(0);
}
