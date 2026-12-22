#define TEST "pagestat"
#include "user/lab.h"
#include "kernel/memstat.h"
#include "kernel/riscv.h"

int
main(void)
{
  struct memstat before, during, after;
  CHECK(memstats(0) == -1);
  // Warm any page-table paths before measuring just the leaf pages.
  CHECK(sbrk(4 * PGSIZE) != SBRK_ERROR);
  CHECK(sbrk(-4 * PGSIZE) != SBRK_ERROR);
  CHECK(memstats(&before) == 0);
  CHECK(sbrk(4 * PGSIZE) != SBRK_ERROR && memstats(&during) == 0);
  CHECK(during.freepages + 4 == before.freepages);
  CHECK(sbrk(-4 * PGSIZE) != SBRK_ERROR);
  for (int i = 0; i < 20; i++) {
    int pid = fork();
    CHECK(pid >= 0);
    if (!pid)
      exit(0);
    joinchildren(1);
  }
  CHECK(memstats(&after) == 0 && after.freepages == before.freepages);
  CHECK(after.allocations > before.allocations &&
        after.allocations - before.allocations == after.releases - before.releases);
  printf("free pages %lu -> %lu -> %lu\n",
         before.freepages, during.freepages, after.freepages);
  printf("pagestat: PASS\n");
  exit(0);
}
