#define TEST "lazytest"
#include "user/lab.h"
#include "kernel/memstat.h"
#include "kernel/riscv.h"

static uint64
touches(void)
{
  struct memstat s;
  CHECK(memstats(&s) == 0);
  return s.lazy;
}

int
main(void)
{
  uint64 before = touches();
  char *base = sbrklazy(8 * PGSIZE);
  CHECK(base != SBRK_ERROR && (uint64)base % PGSIZE == 0);
  CHECK(touches() == before);
  volatile char *p = base;
  CHECK(p[0] == 0);
  p[8 * PGSIZE - 1] = 9;
  CHECK(touches() == before + 2);
  p[0] = 7;
  CHECK(p[8 * PGSIZE - 1] == 9 && touches() == before + 2);

  int f[2];
  CHECK(pipe(f) == 0);
  CHECK(write(f[1], base + PGSIZE, 1) == 1 && touches() == before + 3);
  CHECK(read(f[0], base + 2 * PGSIZE, 1) == 1 && touches() == before + 4);
  CHECK(p[2 * PGSIZE] == 0);
  CHECK(write(f[1], base + 8 * PGSIZE, 1) == -1);
  CHECK(write(f[1], base - 2 * PGSIZE, 1) == -1); // Guard below user stack.
  CHECK(touches() == before + 4);
  CHECK(sbrk(-8 * PGSIZE) == base + 8 * PGSIZE);
  CHECK(sbrk(8 * PGSIZE) == base);
  p[0] = 1;
  CHECK(touches() == before + 4);
  printf("lazytest: PASS\n");
  exit(0);
}
