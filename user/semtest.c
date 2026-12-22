#define TEST "semtest"
#include "user/lab.h"

static void
blocked(int interrupt)
{
  CHECK(semnew(0, 1) == 0);
  int pid = fork();
  CHECK(pid >= 0);
  if (!pid)
    exit(semwait() == -1 ? 0 : 1);
  int start = uptime();
  while (sample(pid).state != SLEEPING) {
    CHECK(uptime() - start < 20);
    schedyield();
  }
  if (interrupt) {
    CHECK(kill(pid) == 0);
    int status;
    CHECK(wait(&status) == pid && status == -1);
    CHECK(semclose() == 0);
  } else {
    CHECK(semclose() == 0);
    joinchildren(1);
  }
}

int
main(void)
{
  CHECK(semnew(-1, 1) == -1 && semnew(2, 1) == -1);
  CHECK(semnew(1, 1) == 0 && semsignal() == -1);
  int f[2];
  CHECK(pipe(f) == 0);
  for (int i = 0; i < 3; i++) {
    int pid = fork();
    CHECK(pid >= 0);
    if (!pid) {
      char tag = 'A' + i;
      for (int j = 0; j < 50; j++) {
        CHECK(semwait() == 0);
        CHECK(write(f[1], &tag, 1) == 1);
        schedyield();
        CHECK(write(f[1], &tag, 1) == 1);
        CHECK(semsignal() == 0);
      }
      exit(0);
    }
  }
  char data[300];
  receive(f[0], data, sizeof(data));
  for (int i = 0; i < sizeof(data); i += 2)
    CHECK(data[i] == data[i + 1]);
  joinchildren(3);
  CHECK(semclose() == 0 && semwait() == -1);
  blocked(1);
  blocked(0);
  printf("semtest: PASS\n");
  exit(0);
}
