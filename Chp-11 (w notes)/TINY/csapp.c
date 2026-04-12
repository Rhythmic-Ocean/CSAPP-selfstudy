#include "riolib.h"
#include <asm-generic/errno-base.h>
#include <asm-generic/socket.h>
#include <errno.h>
#include <netdb.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MAXLINES 150
#define LISTENQ 1024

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
  memcpy(userbuf, rp->rio_bufptr, cnt);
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

int open_clientfd(char *hostname, char *port) {
  /**
   * addrinfo's struct:
    struct addrinfo{
      int ai_flags;
      int ai_family;
      int ai_socktype;
      int ai_protocol;
      char *ai_canonname;
      size_t ai_addrlen;
      struct sockaddr *ai_addr;
      struct addrinfo *a_next;
    }
   * */
  struct addrinfo *p, *listp, hints;
  char buf[MAXLINES];
  int succ, clientfd, error_msg;

  // setting every byte in hint to zero
  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_NUMERICSERV; // so we have the port numbers instead of
                                   // service names, like 80 for http
  hints.ai_flags |= AI_ADDRCONFIG; // so the final linked list comes out to for
                                   // only ip type compatable for the host
  if ((error_msg = getaddrinfo(hostname, port, &hints, &listp)) != 0) {
    fprintf(stderr, "sm error: %s\n", gai_strerror(error_msg));
    exit(1);
  }
  fprintf(stdout, "Succesfully extracted info for %s:%s. Success code: %d",
          hostname, port, error_msg);

  for (p = listp; p; p = p->ai_next) {
    if ((clientfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) < 0) {
      fprintf(stdout, "Failed opening client socket, trying again...\n");
      continue;
    }
    fprintf(stdout, "Succesfully opened client socket for %s:%s\n", hostname,
            port);

    if (connect(clientfd, p->ai_addr, p->ai_addrlen) == 0) {
      fprintf(stdout, "Successfully established connection %d.\n",
              p->ai_addrlen);
      break;
    }
    fprintf(stdout, "Failed, trying with another client socket!\n");
    close(clientfd);
  }

  freeaddrinfo(listp);
  if (!p)
    return -1;
  else
    return clientfd;

  return 0;
}

int open_listenfd(char *port) {
  int clientfd, error_msg, listenfd, optval = 1;
  struct addrinfo hints, *listp, *p;

  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE | AI_ADDRCONFIG;
  hints.ai_flags |= AI_NUMERICSERV;

  if ((error_msg = getaddrinfo(NULL, port, &hints, &listp)) != 0) {
    fprintf(stderr, "sm error: %s\n", gai_strerror(error_msg));
    exit(1);
  } else {
    fprintf(stdout,
            "Success: Port info successfully extracted for port %s. Success "
            "Code: %d\n",
            port, error_msg);
  }
  for (p = listp; p; p = p->ai_next) {
    if ((listenfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) < 0) {
      fprintf(stdout, "Failed opening lister socket, trying again...\n");
      continue;
    }
    fprintf(stdout, "Success opening listener socket\n");

    /**
     * for address already on use error from bind, cuz it takes about 30 secs -
     * 4 mins for a port to be availble again after it's been used, this will
     * make the port immediatly available
     **/
    /**
     *30 secs cooldown cuz there might be some data that's still coming/ delayed
     * after the port closes, if we open up immediatly and the data form old
     * session arrives, our new session might be corrupted
     * */
    setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, (const void *)&optval,
               sizeof(int));
    /**
     * Function exp:
     * fnc prototype:
     * int setsockopt(int sockfd, int level, int optname, const void ∗optval,
     * socklen_t optlen);
     * args:
     * sockfd -> socket u wanna enable the option for
     *
     * level -> level u wanna enable this option for(SOL_SOCKET is generic
     *   socket, for all socket types) optname -> option to enable
     * (SO_REUSEADDR, making this port reusable again! To bypass the 30 sec
     * delay)
     *
     * optvalue -> what to set the option for (for SO_REUSEADDR it's 0 or 1 so
     *   we supply optvalue as 1, for other toption the toggle is of other type
     *   so we cast it as const void*)
     *
     * optlen -> since optvalue is arbitary type we gotta give it's
     * size to prevent stuff like buffer overflow setsocketopt()
     **/

    if (bind(listenfd, p->ai_addr, p->ai_addrlen) == 0) {
      break;
    }
    fprintf(stdout,
            "Failed binding listerner socket, trying to open next one...\n");
    close(listenfd);
  }
  freeaddrinfo(listp);
  if (!p)
    return -1;
  // converts from active to listening socket
  if (listen(listenfd, LISTENQ) < 0) {
    fprintf(stdout, "Failed to get open a valid listener socket\n");
    close(listenfd);
    return -1;
  }
  return listenfd;
}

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
    }
    nleft -= nwrite;
    buf += nwrite;
  }
  return n - nleft; /*returning however many of the requested bytes were read*/
}
