#define TEST "bigtest"
#include "user/lab.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"

#define BLOCKS (NDIRECT + 2 * NINDIRECT + 2)
static uint buf[BSIZE / sizeof(uint)];

static void
transfer(int writing)
{
  int fd = open("k13.data", writing ? O_CREATE | O_WRONLY | O_TRUNC : O_RDONLY);
  CHECK(fd >= 0);
  for (uint i = 0; i < BLOCKS; i++) {
    if (!writing)
      CHECK(read(fd, buf, BSIZE) == BSIZE);
    for (uint j = 0; j < NINDIRECT; j++) {
      uint value = i * NINDIRECT + j;
      if (writing)
        buf[j] = value;
      else
        CHECK(buf[j] == value);
    }
    if (writing)
      CHECK(write(fd, buf, BSIZE) == BSIZE);
  }
  if (!writing)
    CHECK(read(fd, buf, 1) == 0);
  CHECK(close(fd) == 0);
}

int
main(int argc, char **argv)
{
  CHECK(argc == 2);
  if (!strcmp(argv[1], "create")) {
    CHECK(open("k13.data", O_RDONLY) == -1);
    transfer(1);
  } else {
    CHECK(!strcmp(argv[1], "verify"));
    transfer(0);
    for (int pass = 0; pass < 2; pass++) {
      if (pass)
        CHECK(unlink("k13.data") == 0);
      transfer(1);
      transfer(0);
    }
    CHECK(unlink("k13.data") == 0);
  }
  sync();
  printf("bigtest: PASS\n");
  exit(0);
}
