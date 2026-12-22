// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
#include "memstat.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
  uint refs[(PHYSTOP - KERNBASE) / PGSIZE];
  struct memstat stats;
} kmem;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  freerange(end, (void *)PHYSTOP);
  kmem.stats.releases = 0; // Boot inventory is not a runtime release.
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char *)PGROUNDUP((uint64)pa_start);
  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE) {
    kmem.refs[((uint64)p - KERNBASE) / PGSIZE] = 1;
    kfree(p);
  }
}

static uint
indexof(void *pa)
{
  uint64 addr = (uint64)pa;
  if (addr % PGSIZE || addr < (uint64)end || addr >= PHYSTOP)
    panic("invalid managed page");
  return (addr - KERNBASE) / PGSIZE;
}

// The caller already owns a reference, preventing reuse during acquisition.
void
kaddref(void *pa)
{
  uint i = indexof(pa);
  acquire(&kmem.lock);
  if (!kmem.refs[i] || kmem.refs[i] == ~0U)
    panic("bad page reference");
  kmem.refs[i]++;
  release(&kmem.lock);
}

uint
krefs(void *pa)
{
  uint i = indexof(pa);
  acquire(&kmem.lock);
  uint n = kmem.refs[i];
  release(&kmem.lock);
  return n;
}

void
kmemstats(struct memstat *out)
{
  acquire(&kmem.lock);
  *out = kmem.stats;
  release(&kmem.lock);
}

// Release one reference to the physical page pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  uint i = indexof(pa);
  acquire(&kmem.lock);
  if (!kmem.refs[i])
    panic("page reference underflow");
  int last = --kmem.refs[i] == 0;
  release(&kmem.lock);
  if (!last)
    return;

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run *)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  kmem.stats.freepages++;
  kmem.stats.releases++;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if (r) {
    kmem.freelist = r->next;
    kmem.refs[indexof(r)] = 1;
    kmem.stats.freepages--;
    kmem.stats.allocations++;
  }
  release(&kmem.lock);

  if (r)
    memset((char *)r, 5, PGSIZE); // fill with junk
  return (void *)r;
}
