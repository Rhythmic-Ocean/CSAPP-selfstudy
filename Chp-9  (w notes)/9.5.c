#include <fcntl.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, const char *argv[]) {
  struct stat stat;
  if (argc != 2) {
    exit(0);
  }
  int fd = open(argv[1], O_RDONLY);
  if (fd == -1) {
    exit(0);
  }
  fstat(fd, &stat);
  off_t size = stat.st_size;
  void *buf = mmap(NULL, size, PROT_WRITE, MAP_PRIVATE, fd, 0);
  write(1, buf, size);
  return 0;
}
