// Helpers for guest experiments. Each test runs as one small executable.
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

#define CHECK(expr) do { if (!(expr)) { \
  fprintf(2, "%s: FAILED line %d (%s)\n", TEST, __LINE__, #expr); \
  exit(1); \
} } while (0)

static inline void
joinchildren(int count)
{
  int status;
  while (count-- > 0)
    CHECK(wait(&status) > 0 && status == 0);
}

static inline void
receive(int fd, void *buf, int size)
{
  char *ptr = buf;
  while (size > 0) {
    int n = read(fd, ptr, size);
    CHECK(n > 0);
    ptr += n;
    size -= n;
  }
}

static inline struct pstat
sample(int pid)
{
  static struct pstat rows[NPROC];
  int n = getpstat(rows, NPROC);
  for (int i = 0; i < n; i++)
    if (rows[i].pid == pid)
      return rows[i];
  CHECK(0);
  return (struct pstat){0};
}
