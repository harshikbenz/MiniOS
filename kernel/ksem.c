#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

// The object's address is also its wait channel. Each holder owns a
// physical page reference, including a holder asleep in semdown.
struct ksem {
  struct spinlock lock;
  int permits, limit, closed, owner;
};

int
semcreate(int value, int limit)
{
  struct proc *p = myproc();
  if (p->sem || value < 0 || value > limit || limit < 1 || limit > NPROC)
    return -1;
  struct ksem *s = kalloc();
  if (!s)
    return -1;
  initlock(&s->lock, "ksem");
  s->permits = value;
  s->limit = limit;
  s->closed = 0;
  s->owner = p->pid;
  p->sem = s;
  return 0;
}

int
semdown(void)
{
  struct proc *p = myproc();
  struct ksem *s = p->sem;
  if (!s)
    return -1;
  acquire(&s->lock);
  while (!s->closed && !s->permits) {
    // Lock order is semaphore then process, also used by wakeup.
    // Checking killed under the same lock as SLEEPING closes the kill race.
    acquire(&p->lock);
    if (p->killed) {
      release(&p->lock);
      release(&s->lock);
      return -1;
    }
    p->chan = s;
    release(&s->lock);
    p->state = SLEEPING;
    sched();
    p->chan = 0;
    release(&p->lock);
    acquire(&s->lock);
  }
  int ok = !s->closed && !killed(p);
  if (ok)
    s->permits--;
  release(&s->lock);
  return ok ? 0 : -1;
}

int
semup(void)
{
  struct ksem *s = myproc()->sem;
  if (!s)
    return -1;
  acquire(&s->lock);
  int ok = !s->closed && s->permits < s->limit;
  if (ok) {
    s->permits++;
    wakeup(s);
  }
  release(&s->lock);
  return ok ? 0 : -1;
}

int
semdrop(struct proc *p, int shutdown)
{
  struct ksem *s = p->sem;
  if (!s)
    return -1;
  p->sem = 0;
  if (shutdown || s->owner == p->pid) {
    acquire(&s->lock);
    s->closed = 1;
    wakeup(s);
    release(&s->lock);
  }
  kfree(s);
  return 0;
}
