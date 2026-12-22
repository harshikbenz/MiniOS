#include "types.h"
#include "trace.h"
#include "riscv.h"
#include "param.h"
#include "memlayout.h"
#include "defs.h"
#include "spinlock.h"
#include "proc.h"
#include "fs.h"
#include "sleeplock.h"
#include "file.h"
#include "stat.h"

uint64
fmap(int fd)
{
  struct proc *p = myproc();
  if (p->mapping || p->sz > MAPBASE || fd < 0 || fd >= NOFILE)
    return 0;
  struct file *f = p->ofile[fd];
  if (!f || f->type != FD_INODE || !f->readable)
    return 0;
  ilock(f->ip);
  uint len = f->ip->type == T_FILE ? f->ip->size : 0;
  iunlock(f->ip);
  if (!len || len > MAP_PAGES * PGSIZE)
    return 0;
  p->maplen = len;
  p->mapping = filedup(f);
  return MAPBASE;
}

int
fmapfault(struct proc *p, uint64 va)
{
  uint64 base = PGROUNDDOWN(va);
  if (!p->mapping || base < MAPBASE || base - MAPBASE >= p->maplen ||
      ismapped(p->pagetable, base))
    return -1;
  uint offset = base - MAPBASE;
  uint n = p->maplen - offset;
  if (n > PGSIZE)
    n = PGSIZE;
  char *page = kalloc();
  if (!page)
    return -1;
  memset(page, 0, PGSIZE);
  struct inode *ip = p->mapping->ip;
  ilock(ip);
  int got = readi(ip, 0, (uint64)page, offset, n);
  iunlock(ip);
  if (got != n || mappages(p->pagetable, base, PGSIZE, (uint64)page,
                           PTE_U | PTE_R) < 0) {
    kfree(page);
    return -1;
  }
  record(FILE_MAP, p->pid);
  return 0;
}

int
fmapfork(struct proc *p, struct proc *child)
{
  if (!p->mapping)
    return 0;
  // Child page-table teardown rolls back a partially installed region.
  for (uint off = 0; off < p->maplen; off += PGSIZE) {
    uint64 va = MAPBASE + off;
    uint64 pa = walkaddr(p->pagetable, va);
    if (pa) {
      if (mappages(child->pagetable, va, PGSIZE, pa, PTE_U | PTE_R) < 0)
        return -1;
      kaddref((void *)pa);
    }
  }
  child->maplen = p->maplen;
  child->mapping = filedup(p->mapping);
  return 0;
}

int
funmap(struct proc *p)
{
  if (!p->mapping)
    return -1;
  uvmunmap(p->pagetable, MAPBASE, MAP_PAGES, 1);
  sfence_vma();
  struct file *f = p->mapping;
  p->mapping = 0;
  p->maplen = 0;
  fileclose(f);
  return 0;
}
