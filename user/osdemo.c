#define TEST "osdemo"
#include "user/lab.h"
#include "kernel/memstat.h"
#include "kernel/riscv.h"

static void
trial(int policy, volatile int *private)
{
  struct memstat before, after;
  *private = 7;
  CHECK(memstats(&before) == 0);
  volatile int *shared = shmattach();
  CHECK(shared && semnew(0, 1) == 0);
  *shared = 7;
  int pid = fork();
  CHECK(pid >= 0);
  if (pid == 0) {
    CHECK(*private == 7 && *shared == 7);
    *private = 9;
    *shared = 9;
    CHECK(*private == 9 && semsignal() == 0);
    exit(0);
  }
  CHECK(semwait() == 0);
  joinchildren(1);
  CHECK(*private == 7 && *shared == 9);
  int result = *shared;
  CHECK(shmdetach() == 0 && semclose() == 0);
  CHECK(memstats(&after) == 0 && after.freepages == before.freepages);
  printf("policy=%d private=%d shared=%d free=%lu/%lu\n",
         policy, *private, result, before.freepages, after.freepages);
}

int
main(void)
{
  volatile int *private = (int *)sbrk(PGSIZE);
  CHECK((char *)private != SBRK_ERROR);
  trial(BASELINE, private);
  if (schedpolicy(BASELINE, 1) == 0) {
    for (int mode = PRIORITY; mode <= LOTTERY; mode++) {
      CHECK(schedpolicy(mode, 42) == 0);
      trial(mode, private);
      CHECK(schedpolicy(BASELINE, 1) == 0);
    }
  }
  CHECK(sbrk(-PGSIZE) != SBRK_ERROR);
  printf("osdemo: PASS\n");
  exit(0);
}
