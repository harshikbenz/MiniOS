#define TEST "regiontest"
#include "user/lab.h"
#include "kernel/fcntl.h"
#include "kernel/riscv.h"
#include "kernel/memlayout.h"

// Reach the top of a sparse heap in chunks that fit sbrklazy's int argument.
static void
reserve(uint64 end)
{
  uint64 cur = (uint64)sbrk(0);
  CHECK(cur < end);
  while (cur < end) {
    int step = end - cur > (1U << 30) ? (1U << 30) : end - cur;
    CHECK((uint64)sbrklazy(step) == cur);
    cur += step;
  }
}

int
main(void)
{
  int fd = open("README", O_RDONLY);
  CHECK(fd >= 0 && shmattach() && mapfile(fd));
  reserve(MAPBASE);
  CHECK(sbrklazy(1) == SBRK_ERROR && sbrk(1) == SBRK_ERROR);
  CHECK(unmapfile() == 0);
  reserve(SHMVA);
  CHECK(!mapfile(fd) && sbrklazy(1) == SBRK_ERROR);
  CHECK(shmdetach() == 0);
  volatile char *top = sbrk(PGSIZE);
  CHECK((uint64)top == SHMVA && !shmattach() && shmdetach() == -1);
  *top = 42;
  CHECK(*top == 42 && sbrklazy(1) == SBRK_ERROR);
  printf("regiontest: PASS\n");
  exit(0);
}
