#include "csapp.h"
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#define MAXLINE 100

void echo(int connfd) {
  rio_t rio;
  int n, written;
  char userbuf[1024];
  rio_readinitb(&rio, connfd);
  while ((n = rio_readlineb(&rio, userbuf, 1024)) != 0) {
    printf("server received %d bytes\n", n);
    if ((written = rio_writen(connfd, userbuf, strlen(userbuf))) !=
        strlen(userbuf)) {
      fprintf(stdout, "Only %d bytes written, we gota a problem!!\n", written);
      exit(1);
    }
  }
}

int main(int argc, char **argv) {
  typedef struct sockaddr SA;
  int listenfd, connfd;
  socklen_t clientlen;
  struct sockaddr_storage socket;
  char hostname[MAXLINE], client_port[MAXLINE];

  if (argc != 2) {
    fprintf(stderr, "Wrong usage: %s <port>", argv[0]);
    exit(0);
  }

  if ((listenfd = open_listenfd(argv[1])) == -1) {
    fprintf(stdout, "Failed opening a valid listener socket on port %s\n",
            argv[1]);
    exit(1);
  }
  while (1) {
    clientlen = sizeof(struct sockaddr_storage);
    fprintf(stdout, "Listening for any incoming clients...\n");
    if ((connfd = accept(listenfd, (SA *)&socket, &clientlen)) == -1) {
      fprintf(stdout, "Failed establishing connection with clint... exiting\n");
      exit(1);
    }
    getnameinfo((SA *)&socket, clientlen, hostname, MAXLINE, client_port,
                MAXLINE, 0);
    printf("Connection established with (%s, %s)\n", hostname, client_port);
    echo(connfd);
    close(connfd);
  }
  exit(0);
}
