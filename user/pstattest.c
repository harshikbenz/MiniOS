// Exercise the snapshot boundary and a child changing state during scans.
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "kernel/riscv.h"
#include "user/user.h"

static struct pstat rows[NPROC];

static void
fail(char *why)
{
  fprintf(2, "pstattest: FAILED %s\n", why);
  exit(1);
}

static void
buffers(void)
{
  struct pstat guard;
  memset(&guard, 0xa5, sizeof(guard));
  rows[1] = guard;
  if (getpstat(0, 0) != 0 || getpstat(rows, -1) != -1 ||
      getpstat(rows, NPROC + 1) != -1)
    fail("capacity");
  if (getpstat(rows, 1) != 1 || rows[0].pid <= 0 ||
      memcmp(&rows[1], &guard, sizeof(guard)) != 0)
    fail("one-row limit");

  // Text is mapped but read-only. The last byte of the heap is too short.
  if (getpstat(0, 1) != -1 || getpstat((struct pstat *)-1, 1) != -1 ||
      getpstat((struct pstat *)buffers, 1) != -1 ||
      getpstat((struct pstat *)(sbrk(0) - 1), 1) != -1)
    fail("destination checks");

  char *base = sbrklazy(2 * PGSIZE);
  if (base == SBRK_ERROR)
    fail("lazy allocation");
  struct pstat *split = (struct pstat *)(base + PGSIZE - sizeof(*split) / 2);
  if (getpstat(split, 1) != 1 || split->pid <= 0 ||
      strcmp(split->name, rows[0].name) != 0)
    fail("copy across lazy pages");
  if (sbrk(-2 * PGSIZE) == SBRK_ERROR)
    fail("release lazy pages");
}

// Check every row, then return the requested child's state or UNUSED if absent.
static enum procstate
scan(int child)
{
  int me = getpid();
  uint64 before = getdispatches();
  int n = getpstat(rows, NPROC);
  uint64 after = getdispatches();
  int self = 0;
  enum procstate state = UNUSED;

  if (n < 1 || n > NPROC)
    fail("row count");
  for (int i = 0; i < n; i++) {
    struct pstat *r = &rows[i];
    if (r->pid <= 0 || r->state < SLEEPING || r->state > ZOMBIE)
      fail("invalid row");
    int j = 0;
    while (j < sizeof(r->name) && r->name[j])
      j++;
    if (j == sizeof(r->name))
      fail("unterminated name");
    for (; j < sizeof(r->name); j++)
      if (r->name[j])
        fail("stale name bytes");

    if (r->pid == me) {
      self++;
      if (r->state != RUNNING || strcmp(r->name, "pstattest") != 0 ||
          r->dispatches < before || r->dispatches > after)
        fail("caller row");
    }
    if (r->pid == child) {
      if (state != UNUSED || strcmp(r->name, "pstattest") != 0)
        fail("child row");
      state = r->state;
    }
  }
  if (self != 1)
    fail("missing or duplicate caller");
  return state;
}

static void
awaitstate(int pid, enum procstate wanted)
{
  int start = uptime();
  while (scan(pid) != wanted) {
    if (uptime() - start > 30)
      fail("state timeout");
    pause(1);
  }
}

static void
reap(int pid)
{
  int status;
  if (wait(&status) != pid || status != 0 || scan(pid) != UNUSED)
    fail("reap");
}

int
main(void)
{
  buffers();
  int fds[2];
  if (pipe(fds) < 0)
    fail("pipe");
  int pid = fork();
  if (pid < 0)
    fail("fork");
  if (pid == 0) {
    char ch;
    close(fds[1]);
    exit(read(fds[0], &ch, 1) == 1 ? 0 : 1);
  }
  close(fds[0]);
  awaitstate(pid, SLEEPING);
  if (write(fds[1], "x", 1) != 1)
    fail("wake child");
  close(fds[1]);
  awaitstate(pid, ZOMBIE);
  reap(pid);

  // Race immediate exits against scans. The child remains visible until wait.
  for (int i = 0; i < 16; i++) {
    pid = fork();
    if (pid < 0)
      fail("fork during scan");
    if (pid == 0)
      exit(0);
    if (scan(pid) == UNUSED)
      fail("lost child before wait");
    reap(pid);
  }
  printf("pstattest: PASS\n");
  exit(0);
}
