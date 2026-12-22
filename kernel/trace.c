#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "trace.h"

// Odd generations accept events. Control never acquires a process lock.
static struct spinlock control;
static int owner, limit;
static uint generation;
static struct buffer {
  struct spinlock lock;
  int count, next, lost;
  struct event entries[TRACE_MAX];
} logs[NCPU];

void
traceinit(void)
{
  initlock(&control, "trace");
  for (int i = 0; i < NCPU; i++)
    initlock(&logs[i].lock, "events");
}

void
record(int kind, int pid)
{
  uint g = __atomic_load_n(&generation, __ATOMIC_ACQUIRE);
  if (!(g & 1))
    return;
  push_off();
  int cpu = cpuid();
  struct buffer *b = &logs[cpu];
  acquire(&b->lock);
  if (g == __atomic_load_n(&generation, __ATOMIC_ACQUIRE)) {
    if (b->count < limit)
      b->entries[b->count++] = (struct event){r_time(), pid, cpu, kind};
    else if (b->lost < 0x7fffffff / NCPU)
      b->lost++;
  }
  release(&b->lock);
  pop_off();
}

// Stop admission before synchronizing with in-flight writers.
static int
freeze(void)
{
  __atomic_add_fetch(&generation, 1, __ATOMIC_RELEASE);
  int lost = 0;
  for (int i = 0; i < NCPU; i++) {
    acquire(&logs[i].lock);
    lost += logs[i].lost;
    release(&logs[i].lock);
  }
  return lost;
}

int
tracectl(int capacity)
{
  int pid = myproc()->pid, result = -1;
  acquire(&control);
  int active = __atomic_load_n(&generation, __ATOMIC_RELAXED) & 1;
  if (capacity > 0 && capacity <= TRACE_MAX && !active &&
      (!owner || owner == pid)) {
    owner = pid;
    limit = capacity;
    for (int i = 0; i < NCPU; i++)
      logs[i].next = logs[i].count = logs[i].lost = 0;
    __atomic_add_fetch(&generation, 1, __ATOMIC_RELEASE);
    result = 0;
  } else if (capacity == 0 && owner == pid && active) {
    result = freeze();
  }
  release(&control);
  return result;
}

void
traceexit(int pid)
{
  acquire(&control);
  if (owner == pid) {
    if (__atomic_load_n(&generation, __ATOMIC_RELAXED) & 1)
      freeze();
    owner = 0;
  }
  release(&control);
}

int
traceread(uint64 dst)
{
  struct proc *p = myproc();
  if (!dst || dst >= p->sz || sizeof(struct event) > p->sz - dst)
    return -1;
  acquire(&control);
  int allowed = owner == p->pid &&
                !(__atomic_load_n(&generation, __ATOMIC_RELAXED) & 1);
  release(&control);
  // The sole reader owns this frozen session until its next start or exit.
  if (!allowed)
    return -1;
  for (int i = 0; i < NCPU; i++) {
    struct buffer *b = &logs[i];
    if (b->next < b->count) {
      if (copyout(p->pagetable, p->sz, dst, (char *)&b->entries[b->next],
                  sizeof(struct event)) < 0)
        return -1;
      b->next++;
      return 1;
    }
  }
  return 0;
}
