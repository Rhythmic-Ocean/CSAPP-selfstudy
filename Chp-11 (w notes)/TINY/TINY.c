#include "csapp.h"
#include <fcntl.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAXLEN 4096
#define MAXBUF 4096

void do_it(int fd);
void read_requesthdrs(rio_t *rp);
int parse_uri(char *uri, char *filename, char *cgiargs);
void server_static(int fd, char *filename, int filesize);
void get_filetype(char *filename, char *filetype);
void serve_dynamic(int fd, char *filename, char *cigargs);
void clienterror(int fd, char *cause, char *errnum, char *shortmsg,
                 char *longmsg);

extern char **environ;

int main(int argc, char **argv) {
  typedef struct sockaddr SA;
  char hostname[MAXLEN], port[MAXLEN];
  int listenfd, connfd;
  socklen_t clientlen;
  struct sockaddr_storage sockadr;
  if (argc != 2) {
    fprintf(stderr, "Invalid usage. Usage: %s <port>\n", argv[0]);
    exit(1);
  }
  if ((listenfd = open_listenfd(argv[1])) == -1) {
    fprintf(stderr, "Error opening a listening socket for port %s\n", argv[1]);
  }
  fprintf(stdout, "Listening for connections...\n");
  while (1) {
    clientlen = sizeof(sockadr);
    if ((connfd = accept(listenfd, (SA *)&sockadr, &clientlen)) < 0) {
      fprintf(stderr, "Failed connection with client!\n");
      exit(1);
    }
    if ((getnameinfo((SA *)&sockadr, clientlen, hostname, sizeof(hostname),
                     port, sizeof(port), 0)) != 0) {
      fprintf(stderr,
              "Error occured grabbing client name and port (service name)\n");
      exit(1);
    }
    fprintf(stdout, "Successfully established connection with %s:%s\n",
            hostname, port);
    do_it(connfd);
    close(connfd);
  }
}

void do_it(int fd) {
  int is_static;
  rio_t rio;
  char usrbuf[MAXLEN], *p;
  char method[MAXLEN], uri[MAXLEN], ver[MAXLEN];
  char filename[MAXLEN], cgiargs[MAXLEN];
  struct stat statbuf;
  rio_readinitb(&rio, fd);
  if ((rio_readlineb(&rio, usrbuf, MAXLEN)) == -1) {
    fprintf(stdout, "Error reading connection file descriptor\n");
    exit(1);
  }
  sscanf(usrbuf, "%s %s %s", method, uri, ver);
  if (strcmp(method, "GET")) {
    clienterror(fd, method, "501", "Not implemented",
                "Tiny has not implemented POST method.");
    return;
  }
  read_requesthdrs(&rio);
  is_static = parse_uri(uri, filename, cgiargs);
  if (stat(filename, &statbuf) < 0) {
    clienterror(fd, filename, "404", "Not found",
                "Tiny could not find this file");
    return;
  }
  if (is_static) {
    if ((!((S_ISREG(statbuf.st_mode)) || !(S_IRUSR & statbuf.st_mode)))) {
      clienterror(fd, filename, "403", "Forbidden",
                  "Tiny couldn't read the file");
      return;
    }
    server_static(fd, filename, statbuf.st_size);
  } else {
    if ((!(S_ISREG(statbuf.st_mode)) || !(S_IXUSR & statbuf.st_mode))) {
      clienterror(fd, filename, "403", "Forbidden",
                  "Tiny couldn't run the CGI program");
      return;
    }
    serve_dynamic(fd, filename, cgiargs);
  }
  fflush(stdout);
  return;
}

void clienterror(int fd, char *cause, char *errnum, char *shortmsg,
                 char *longmsg) {

  char buf[MAXLEN], body[MAXBUF];

  sprintf(body, "<html><title>Tiny Error</title>");
  sprintf(body,
          "%s<body bgcolor="
          "ffffff"
          ">\r\n",
          body);
  sprintf(body, "%s%s: %s\r\n", body, errnum, shortmsg);
  sprintf(body, "%s<p>%s: %s\r\n", body, longmsg, cause);
  sprintf(body, "%s<hr><em>The Tiny Web server</em>\r\n", body);

  sprintf(buf, "HTTP/1.0 %s %s\r\n", errnum, shortmsg);
  rio_writen(fd, buf, strlen(buf));
  sprintf(buf, "Content-type: text/html\r\n");
  rio_writen(fd, buf, strlen(buf));
  sprintf(buf, "Content-length: %d\r\n\r\n", (int)strlen(body));
  rio_writen(fd, buf, strlen(buf));
  rio_writen(fd, body, strlen(body));
  return;
}

void read_requesthdrs(rio_t *rp) { // ignorning headers
  char buf[MAXBUF];
  rio_readlineb(rp, buf, MAXBUF);
  while (strcmp(buf, "\r\n")) {
    rio_readlineb(rp, buf, MAXBUF);
    printf("%s", buf);
  }
  return;
}

int parse_uri(char *uri, char *filename, char *cgiargs) {
  char *ptr;

  if (!strstr(uri, "cgi-bin")) { // means they are static content
    strcpy(cgiargs, "");
    strcpy(filename, ".");
    strcat(filename, uri);
    if (uri[strlen(uri) - 1] == '/') {
      strcat(filename, "home.html");
    }
    return 1;
  } else { // means dynamic content
    ptr = strchr(uri, '?');
    if (*ptr) {
      strcpy(cgiargs, ptr + 1);
      *ptr = '\0';
    } else {
      strcpy(cgiargs, "");
    }
    strcpy(filename, ".");
    strcat(filename, uri);
    return 0;
  }
}

void server_static(int fd, char *filename, int filesize) {
  char buf[MAXBUF];
  char *srcp, filetype[MAXLEN], buff[MAXBUF];
  int srcfd;

  get_filetype(filename, filetype);
  sprintf(buf, "HTTP/1.0 200 OK\r\n");
  sprintf(buf, "%sServer: Tiny Web Server\r\n", buf);
  sprintf(buf, "%sConnection: close\r\n", buf);
  sprintf(buf, "%sContent-length: %d\r\n", buf, filesize);
  sprintf(buf, "%sContent-type: %s\r\n\r\n", buf, filetype);
  rio_writen(fd, buf, strlen(buf));
  printf("Response headers:\n");
  printf("%s", buf);

  srcfd = open(filename, O_RDONLY, 0);
  srcp = mmap(0, filesize, PROT_READ, MAP_PRIVATE, srcfd, 0);
  close(srcfd);
  rio_writen(fd, srcp, filesize);
  munmap(srcp, filesize);
}

void get_filetype(char *filename, char *filetype) {
  if (strstr(filename, ".html"))
    strcpy(filetype, "text/html");
  else if (strstr(filetype, ".gif"))
    strcpy(filename, "image/gif");
  else if (strstr(filetype, ".png"))
    strcpy(filename, "image/png");
  else if (strstr(filename, ".jpg"))
    strcpy(filetype, "image/jpg");
  else
    strcpy(filetype, "text/plain");
}

void serve_dynamic(int fd, char *filename, char *cgiargs) {
  char buf[MAXBUF], *emptylist[] = {NULL};

  sprintf(buf, "HTTP/1.o 200 OK\r\n");
  rio_writen(fd, buf, strlen(buf));
  sprintf(buf, "Server: Tiny Web Server\r\n");
  rio_writen(fd, buf, strlen(buf));

  if (fork() == 0) {
    setenv("QUERY_STRING", cgiargs, 1);
    dup2(fd, STDOUT_FILENO);
    execve(filename, emptylist, environ);
  }
  wait(NULL);
}
