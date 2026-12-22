#define TEST "lotterytest"
#include "user/lab.h"

static int weight[] = {1, 2, 7};
static int ids[3];

// One snapshot provides all three endpoints. Only the workers count.
static void
counts(uint64 *out)
{
  static struct pstat rows[NPROC];
  int n = getpstat(rows, NPROC);
  int found = 0;
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < 3; j++) {
      if (rows[i].pid == ids[j]) {
        CHECK(rows[i].state == RUNNABLE && rows[i].tickets == weight[j]);
        out[j] = rows[i].dispatches;
        found++;
      }
    }
  }
  CHECK(found == 3);
}

static void
trial(int mode, int seed)
{
  uint64 before[3], after[3];
  CHECK(schedpolicy(mode, seed) == 0);
  counts(before);
  for (int i = 0; i < 500; i++)
    schedyield();
  counts(after);
  int wins[3], total = 0;
  for (int i = 0; i < 3; i++) {
    wins[i] = after[i] - before[i];
    total += wins[i];
  }
  CHECK(total > 1000);
  for (int i = 0; i < 3; i++) {
    int target = mode == LOTTERY ? 10 * weight[i] : 33;
    int share = 100 * wins[i] / total;
    CHECK(share >= target - 4 && share <= target + 4);
  }
  printf("mode=%d seed=%d wins=%d %d %d\n", mode, seed, wins[0], wins[1], wins[2]);
}

int
main(void)
{
  CHECK(settickets(0) == -1 && settickets(MAX_TICKETS + 1) == -1);
  CHECK(schedpolicy(LOTTERY, 0) == -1);
  int ready[2];
  CHECK(pipe(ready) == 0);
  for (int i = 0; i < 3; i++) {
    ids[i] = fork();
    CHECK(ids[i] >= 0);
    if (ids[i] == 0) {
      CHECK(settickets(weight[i]) == 0);
      CHECK(write(ready[1], "r", 1) == 1);
      for (;;)
        schedyield();
    }
  }
  char bytes[3];
  receive(ready[0], bytes, 3);
  trial(LOTTERY, 1);
  trial(LOTTERY, 42);
  trial(LOTTERY, 2026);
  trial(BASELINE, 1);
  for (int i = 0; i < 3; i++)
    CHECK(kill(ids[i]) == 0);
  for (int i = 0; i < 3; i++) {
    int status;
    CHECK(wait(&status) > 0 && status == -1);
  }
  printf("lotterytest: PASS\n");
  exit(0);
}
