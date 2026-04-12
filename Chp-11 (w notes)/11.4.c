#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

#define MAXLINES 1024

int main(int argc, char **argv) {
  struct addrinfo *p, *lstp, hints;
  char buf[MAXLINES];
  int rc, flags;

  if (argc != 2) {
    fprintf(stderr, "Error: invalid args\n");
    exit(0);
  }

  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  if ((rc = getaddrinfo(argv[1], NULL, &hints, &lstp)) != 0) {
    fprintf(stderr, "sm error: %s\n", gai_strerror(rc));
  }
  for (p = lstp; p; p = p->ai_next) {
    const char *ip;
    ip = inet_ntop(AF_INET, &(p->ai_addr), buf, MAXLINES);
    fprintf(stdout, "%s\n", ip);
  }
  return 0;
}
