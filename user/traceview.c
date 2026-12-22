#define TEST "traceview"
#include "user/lab.h"
#include "kernel/trace.h"
#include "kernel/riscv.h"

static uint64
work(void)
{
  uint64 start = traceclock();
  for (int i = 0; i < 64; i++)
    schedyield();
  return traceclock() - start;
}

int
main(void)
{
  struct event e;
  CHECK(tracectl(TRACE_MAX + 1) == -1);
  CHECK(tracectl(1) == 0 && traceread(&e) == -1);
  work();
  int lost = tracectl(0);
  CHECK(lost >= 64 - NCPU);
  CHECK(traceread(0) == -1 && traceread(&e) == 1);
  uint64 off = work();
  CHECK(tracectl(TRACE_MAX) == 0);
  uint64 on = work();
  volatile char *page = sbrklazy(PGSIZE);
  CHECK(page != SBRK_ERROR);
  *page = 7;
  int pid = fork();
  CHECK(pid >= 0);
  if (!pid) {
    *page = 9;
    exit(0);
  }
  joinchildren(1);
  CHECK(*page == 7 && tracectl(0) == 0);
  uint64 last[NCPU] = {0};
  int dispatch = 0, lazy = 0, copies = 0, n;
  while ((n = traceread(&e)) == 1) {
    CHECK(e.cpu < NCPU && last[e.cpu] <= e.time);
    last[e.cpu] = e.time;
    dispatch += e.pid == getpid() && e.kind == DISPATCH;
    lazy += e.pid == getpid() && e.kind == LAZY_MAP;
    copies += e.pid == pid && e.kind == COW_COPY;
  }
  CHECK(n == 0 && dispatch >= 64 && lazy == 1 && copies >= 1);
  printf("dispatch=%d lazy=%d child copies=%d tiny-buffer losses=%d\n",
         dispatch, lazy, copies, lost);
  printf("64 yields in timebase units off=%lu on=%lu\n", off, on);
  printf("traceview: PASS\n");
  exit(0);
}
