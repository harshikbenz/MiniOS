#define TEST "mlfqtest"
#include "user/lab.h"

int
main(void)
{
  CHECK(schedpolicy(MLFQ, 1) == 0);
  int me = getpid();
  for (int t = 1; t <= 7; t++) {
    struct pstat s;
    do {
      // Give up the CPU many times without resetting the budget.
      schedyield();
      s = sample(me);
    } while (s.runtime < t);
    int level = t < 3 ? 1 : 2;
    int used = t < 3 ? t - 1 : (t - 3) % 4;
    CHECK(s.runtime == t && s.level == level && s.used == used);
    printf("tick=%d level=%d budget used=%d\n", t, s.level, s.used);
  }

  int ids[2];
  for (int i = 0; i < 2; i++) {
    ids[i] = fork();
    CHECK(ids[i] >= 0);
    if (ids[i] == 0) {
      for (;;) {
        if (i)
          schedyield();
        // Leave time in user mode for a timer interrupt.
        for (volatile int j = 0; j < 20000; j++)
          ;
      }
    }
  }

  // A sleeper must wake and make progress even under CPU pressure.
  int start = uptime();
  struct pstat parent;
  do {
    CHECK(pause(4) == 0);
    parent = sample(me);
    CHECK(uptime() - start < 100);
  } while (!parent.boosts);
  CHECK(parent.level == 0 && parent.boosts == 1);
  for (int i = 0; i < 2; i++) {
    struct pstat s = sample(ids[i]);
    CHECK(s.runtime >= 3 && s.boosts == 1);
    printf("worker=%d ticks=%u dispatches=%lu boosts=%d\n",
           i, s.runtime, s.dispatches, s.boosts);
    CHECK(kill(ids[i]) == 0);
  }
  CHECK(schedpolicy(BASELINE, 1) == 0);
  for (int i = 0; i < 2; i++) {
    int status;
    CHECK(wait(&status) > 0 && status == -1);
  }
  printf("mlfqtest: PASS\n");
  exit(0);
}
