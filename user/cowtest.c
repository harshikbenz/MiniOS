#define TEST "cowtest"
#include "user/lab.h"
#include "kernel/memstat.h"
#include "kernel/riscv.h"

static void
expectfault(void)
{
  int status;
  CHECK(wait(&status) > 0 && status == -1);
}

int
main(void)
{
  char *page = sbrk(PGSIZE);
  CHECK(page != SBRK_ERROR);
  volatile char *v = page;
  *v = 7;
  int f[2];
  CHECK(pipe(f) == 0);
  struct memstat a, b;
  int pid = fork();
  CHECK(pid >= 0);
  if (!pid) {
    CHECK(memstats(&a) == 0 && *v == 7);
    *v = 9;
    CHECK(memstats(&b) == 0 && b.copies == a.copies + 1 && *v == 9);
    exit(0);
  }
  joinchildren(1);
  CHECK(*v == 7);

  // Last owner may reclaim write permission without copying.
  CHECK(memstats(&a) == 0);
  *v = 8;
  CHECK(memstats(&b) == 0 && a.copies == b.copies);
  pid = fork();
  CHECK(pid >= 0);
  if (!pid) {
    char token;
    receive(f[0], &token, 1);
    CHECK(*v == 8);
    exit(0);
  }
  *v = 7;
  CHECK(write(f[1], "x", 1) == 1);
  joinchildren(1);

  // A kernel pipe read must also split the child's mapping.
  CHECK(write(f[1], "z", 1) == 1);
  pid = fork();
  CHECK(pid >= 0);
  if (!pid) {
    receive(f[0], page, 1);
    CHECK(*v == 'z');
    int grandchild = fork();
    CHECK(grandchild >= 0);
    if (!grandchild) {
      *v = 5;
      exit(0);
    }
    joinchildren(1);
    CHECK(*v == 'z');
    exit(0);
  }
  joinchildren(1);
  CHECK(*v == 7);
  pid = fork();
  CHECK(pid >= 0);
  if (!pid) {
    *(volatile char *)main = 1;
    exit(1);
  }
  expectfault();

  // Allocate to exhaustion in a disposable child. The shared page still
  // needs a copy. The failed fault must leave the parent intact.
  CHECK(memstats(&a) == 0);
  pid = fork();
  CHECK(pid >= 0);
  if (!pid) {
    while (sbrk(32 * PGSIZE) != SBRK_ERROR)
      ;
    while (sbrk(PGSIZE) != SBRK_ERROR)
      ;
    *v = 9;
    exit(1);
  }
  expectfault();
  CHECK(*v == 7 && memstats(&b) == 0 && b.freepages == a.freepages);
  printf("cowtest: PASS\n");
  exit(0);
}
