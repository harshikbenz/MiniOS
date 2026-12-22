#define TEST "schedtest"
#include "user/lab.h"

// Three workers share a start gate. The third can observe the two older PIDs.
static void
trial(int mode)
{
  int ready[2], gate[2], done[2], ids[3];
  CHECK(pipe(ready) == 0 && pipe(gate) == 0 && pipe(done) == 0);
  for (int i = 0; i < 3; i++) {
    ids[i] = fork();
    CHECK(ids[i] >= 0);
    if (ids[i] == 0) {
      char bytes[2];
      CHECK(setpriority(i == 2 ? 20 : 10) == 0);
      CHECK(write(ready[1], "r", 1) == 1);
      receive(gate[0], bytes, 1);
      if (i == 2) {
        uint64 a = sample(ids[0]).dispatches;
        uint64 b = sample(ids[1]).dispatches;
        for (int j = 0; j < 64; j++)
          schedyield();
        int da = sample(ids[0]).dispatches - a;
        int db = sample(ids[1]).dispatches - b;
        if (mode == PRIORITY)
          CHECK(da == 0 && db == 0);
        else
          CHECK(da > 0 && db > 0);
        // Block so the lower-priority pair can finish.
        receive(done[0], bytes, 2);
        printf("policy=%d peer dispatches during 64 yields: %d %d\n", mode, da, db);
      } else {
        for (int j = 0; j < 128; j++)
          schedyield();
        if (i == 1)
          CHECK(sample(ids[0]).dispatches > 100);
        CHECK(write(done[1], "d", 1) == 1);
        // Retain both counters until the observer has finished its sample.
        receive(gate[0], bytes, 1);
      }
      exit(0);
    }
  }
  char bytes[3];
  receive(ready[0], bytes, 3);
  CHECK(schedpolicy(mode, 1) == 0);
  CHECK(write(gate[1], "xxx", 3) == 3);
  int status;
  CHECK(wait(&status) == ids[2] && status == 0);
  CHECK(write(gate[1], "xx", 2) == 2);
  joinchildren(2);
  CHECK(schedpolicy(BASELINE, 1) == 0);
  for (int i = 0; i < 2; i++) {
    close(ready[i]);
    close(gate[i]);
    close(done[i]);
  }
}

int
main(void)
{
  CHECK(setpriority(-1) == -1 && setpriority(MAX_PRIORITY + 1) == -1);
  CHECK(setpriority(MAX_PRIORITY) == 0 && sample(getpid()).priority == MAX_PRIORITY);
  CHECK(schedpolicy(-1, 1) == -1);
  trial(BASELINE);
  trial(PRIORITY);
  printf("schedtest: PASS\n");
  exit(0);
}
