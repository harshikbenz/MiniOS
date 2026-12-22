// MiniOS K01: exercise the user/kernel boundary and process-slot reuse.
#include "kernel/types.h"
#include "user/user.h"

static void
fail(char *why)
{
  fprintf(2, "dispatchtest: FAILED %s\n", why);
  exit(1);
}

int
main(void)
{
  uint64 first = getdispatches();
  if (first == 0)
    fail("running process was never dispatched");

  // Make the parent's count distinguishable from a fresh child's count.
  if (pause(4) < 0)
    fail("parent pause");
  uint64 after = getdispatches();
  if (after <= first)
    fail("no dispatch after pause");
  printf("parent before=%lu after=%lu\n", first, after);

  // Reaping each child makes the same slot eligible for reuse.
  for (int i = 0; i < 3; i++) {
    int tick = uptime();
    int pid = fork();
    if (pid < 0)
      fail("fork");
    if (pid == 0) {
      uint64 start = getdispatches();
      // Only compare within one tick. Preemption can add more dispatches.
      if (start == 0 || (uptime() == tick && start >= after))
        fail("child did not start with an independent count");
      if (pause(2) < 0 || getdispatches() <= start)
        fail("child did not resume");
      printf("child %d first read=%lu\n", i, start);
      exit(0);
    }
    int status = -1;
    if (wait(&status) != pid || status != 0)
      fail("child");
  }
  if (getdispatches() < after)
    fail("parent counter went backwards");
  printf("dispatchtest: PASS\n");
  exit(0);
}
