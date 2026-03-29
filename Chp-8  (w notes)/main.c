#include <setjmp.h>
#include <signal.h>
#include <unistd.h>

sigjmp_buf buf;

void sigint_handler(int signum) { longjmp(buf, 1); }

int main() {
  sigset_t new;
  if (!sigsetjmp(buf, 1)) {
    signal(SIGINT, sigint_handler);
    write(1, "starting\n", 10);
  } else {
    write(1, "restarting\n", 12);
  }
  sigprocmask(SIG_BLOCK, NULL, &new);
  while (1) {
    write(1, "processing\n", 11);
    sigsuspend(&new);
  }
  _exit(0);
}
