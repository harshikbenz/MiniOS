#define TEST "maptest"
#include "user/lab.h"
#include "kernel/fcntl.h"
#include "kernel/memstat.h"
#include "kernel/riscv.h"

static char data[PGSIZE + 17];

int
main(int argc, char **argv)
{
  if (argc == 2)
    exit(unmapfile() == -1 ? 0 : 1);
  CHECK(!mapfile(-1) && !mapfile(1));
  int fd = open("map.tmp", O_CREATE | O_TRUNC | O_RDWR);
  CHECK(fd >= 0 && !mapfile(fd));
  for (int i = 0; i < sizeof(data); i++)
    data[i] = i % 113 + 1;
  CHECK(write(fd, data, sizeof(data)) == sizeof(data));
  struct memstat a, b;
  CHECK(memstats(&a) == 0);
  volatile char *p = mapfile(fd);
  CHECK(p && !mapfile(fd) && (uint64)p % PGSIZE == 0);
  CHECK(close(fd) == 0 && unlink("map.tmp") == 0);
  CHECK(memstats(&b) == 0 && b.freepages == a.freepages);
  CHECK(p[0] == data[0]);
  CHECK(memstats(&b) == 0 && b.freepages + 1 == a.freepages);

  for (int i = 0; i < 4; i++) {
    int pid = fork();
    CHECK(pid >= 0);
    if (!pid) {
      if (i == 0) {
        for (int j = 0; j < sizeof(data); j++)
          CHECK(p[j] == data[j]);
        CHECK(p[sizeof(data)] == 0 && p[2 * PGSIZE - 1] == 0);
        exit(0);
      }
      if (i == 1)
        p[0] = 0;
      if (i == 2) {
        CHECK(unmapfile() == 0);
        (void)p[0];
      }
      if (i == 3) {
        char *args[] = {"maptest", "exec", 0};
        exec(args[0], args);
      }
      exit(1);
    }
    int status;
    CHECK(wait(&status) == pid && status == ((i == 1 || i == 2) ? -1 : 0));
  }
  CHECK(p[0] == data[0] && p[PGSIZE] == data[PGSIZE]);
  CHECK(unmapfile() == 0 && unmapfile() == -1);
  CHECK(memstats(&b) == 0 && a.freepages == b.freepages);
  printf("maptest: PASS\n");
  exit(0);
}
