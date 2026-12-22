#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"
#include "memstat.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_getdispatches(void)
{
  struct proc *p = myproc();
  acquire(&p->lock);
  uint64 count = p->dispatches;
  release(&p->lock);
  return count;
}

uint64
sys_getpstat(void)
{
  uint64 dst;
  int capacity;
  argaddr(0, &dst);
  argint(1, &capacity);
  return kgetpstat(dst, capacity);
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > heaplimit(myproc()))
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_schedpolicy(void)
{
  int mode, seed;
  argint(0, &mode);
  argint(1, &seed);
  return setpolicy(mode, seed);
}

uint64
sys_setpriority(void)
{
  int priority;
  argint(0, &priority);
  if (priority < 0 || priority > MAX_PRIORITY)
    return -1;
  struct proc *p = myproc();
  acquire(&p->lock);
  p->priority = priority;
  release(&p->lock);
  return 0;
}

uint64
sys_schedyield(void)
{
  yield();
  return 0;
}

uint64
sys_settickets(void)
{
  int count;
  argint(0, &count);
  if (count < 1 || count > MAX_TICKETS)
    return -1;
  struct proc *p = myproc();
  acquire(&p->lock);
  p->tickets = count;
  release(&p->lock);
  return 0;
}

uint64
sys_memstats(void)
{
  struct proc *p = myproc();
  uint64 addr;
  argaddr(0, &addr);
  struct memstat stats;
  if (!addr || addr >= p->sz || sizeof(stats) > p->sz - addr)
    return -1;
  kmemstats(&stats);
  stats.lazy = p->lazy;
  stats.copies = p->copies;
  return copyout(p->pagetable, p->sz, addr, (char *)&stats, sizeof(stats));
}

uint64
sys_semnew(void)
{
  int value, limit;
  argint(0, &value);
  argint(1, &limit);
  return semcreate(value, limit);
}

uint64
sys_semwait(void)
{
  return semdown();
}

uint64
sys_semsignal(void)
{
  return semup();
}

uint64
sys_semclose(void)
{
  return semdrop(myproc(), 1);
}

uint64
sys_shmattach(void)
{
  struct proc *p = myproc();
  if (p->shared || p->sz > SHMVA)
    return 0;
  void *page = kalloc();
  if (!page)
    return 0;
  memset(page, 0, PGSIZE);
  if (mappages(p->pagetable, SHMVA, PGSIZE, (uint64)page,
               PTE_U | PTE_R | PTE_W) < 0) {
    kfree(page);
    return 0;
  }
  p->shared = 1;
  return SHMVA;
}

uint64
sys_shmdetach(void)
{
  struct proc *p = myproc();
  if (!p->shared)
    return -1;
  uvmunmap(p->pagetable, SHMVA, 1, 1);
  p->shared = 0;
  sfence_vma();
  return 0;
}

uint64
sys_mapfile(void)
{
  int fd;
  argint(0, &fd);
  return fmap(fd);
}

uint64
sys_unmapfile(void)
{
  return funmap(myproc());
}

uint64
sys_tracectl(void)
{
  int capacity;
  argint(0, &capacity);
  return tracectl(capacity);
}

uint64
sys_traceread(void)
{
  uint64 dst;
  argaddr(0, &dst);
  return traceread(dst);
}

uint64
sys_traceclock(void)
{
  return r_time();
}
