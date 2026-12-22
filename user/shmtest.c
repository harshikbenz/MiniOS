#define TEST "shmtest"
#include "user/lab.h"
#include "kernel/memstat.h"

int
main(int argc, char **argv)
{
  if (argc == 2)
    exit(shmdetach() == -1 ? 0 : 1);
  struct memstat a, b;
  CHECK(memstats(&a) == 0);
  for (int first = 0; first < 2; first++) {
    volatile int *page = shmattach();
    CHECK(page && *page == 0 && !shmattach());
    *page = 7;
    CHECK(semnew(0, 1) == 0);
    int pid = fork();
    CHECK(pid >= 0);
    if (!pid) {
      if (first)
        CHECK(semwait() == 0);
      CHECK(*page == 7);
      *page = 9;
      if (!first)
        CHECK(semsignal() == 0);
      exit(0);
    }
    if (first) {
      CHECK(shmdetach() == 0);
      CHECK(semsignal() == 0);
    } else {
      CHECK(semwait() == 0 && *page == 9);
    }
    joinchildren(1);
    CHECK(semclose() == 0);
    if (!first)
      CHECK(*page == 9 && shmdetach() == 0);
    CHECK(shmdetach() == -1);
  }

  volatile int *page = shmattach();
  CHECK(page);
  *page = 12;
  int pid = fork();
  CHECK(pid >= 0);
  if (!pid) {
    char *args[] = {"shmtest", "exec", 0};
    CHECK(exec("missing", args) == -1 && *page == 12);
    exec(args[0], args);
    exit(1);
  }
  joinchildren(1);
  CHECK(*page == 12 && shmdetach() == 0);
  CHECK(memstats(&b) == 0 && b.freepages == a.freepages);
  printf("shmtest: PASS\n");
  exit(0);
}
