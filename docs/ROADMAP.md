# MiniOS build plan

All sixteen lessons are linked in the [phase index](../README.md#project-map). The [final experiment](phases/K15.md) ties together the scheduler and memory results.

Follow [the repository overview](../README.md) for current implementation status and [the baseline record](baseline.md) for the pinned kernel.

Extend MIT’s xv6 teaching kernel. Show how it chooses the next process, manages a physical page and decides whether two processes can see each other’s writes.

You change kernel behavior and build user programs to test it. Keep the upstream boot code, drivers and build system. Identify your changes against a pinned xv6 revision.

## Repository map

- `kernel/` — Implement scheduling, memory, traps and files.

- `user/` — Add small programs that expose kernel behavior.

- `Makefile + mkfs/` — Register test programs and build a disk image.

- `tools/ + docs/` — Keep host experiments, design notes and evidence.

## K00 — [First session](phases/K00.md)

You can repeat the boot, distinguish the host from the guest, explain one system call and show the upstream test result. Resolve baseline failures before changing scheduling or memory.

## From a user call to the scheduler

How does a C function in a program ask the kernel for information?

### K01 — Add one system call

[Lesson and test](phases/K01.md) · [Guest program](../user/dispatchtest.c)

A user program cannot directly inspect kernel state. A system call provides a controlled entry point.

**Build**  Follow getpid from user declarations through the generated stub, trap and dispatch table. Add getdispatches() to return a count of how many times the caller was selected to run. Initialize and update it under the process lock.

**Likely files**  `user/usys.pl` · `kernel/syscall.c` · `kernel/sysproc.c` · `kernel/proc.c`

**Pass when**  A running program sees at least one dispatch. After sleeping and resuming, the count increases. A new child has its own counter.

### K02 — Inspect process state

[Lesson and results](phases/K02.md) · [Process viewer](../user/pstat.c) · [Guest tests](../user/pstattest.c)

The scheduler keeps state on each process. Reading that state consistently requires the same care as changing it.

**Build**  Add a bounded snapshot call and a small ps-like tool. Copy selected fields while holding one process lock, then release it before copying to user memory. Document that rows may reflect different instants.

**Key files**  `kernel/pstat.h` · `kernel/proc.c` · `kernel/exec.c` · `user/pstat.c`

**Pass when**  Test a short buffer, an invalid user address and a child that exits during scanning. Reject bad input without a kernel panic or leaking kernel data.

### K03 — Choose by priority

A scheduler chooses from processes ready to run. A sleeping process should never win just because its priority is high.

**Build**  Keep the original scheduler selectable. Add bounded priorities and rotate among equal priorities. Start with one emulated CPU and a common start barrier for child tasks. Preserve the lock handoff across context switches.

**Likely files**  `kernel/proc.c` · `user/schedtest.c`

**Pass when**  Run two equal workers and one high-priority worker. Check ties make progress, observe starvation under strict priority and confirm a sleeping worker yields the CPU.

## Comparing policies and tracking pages

How do we compare schedulers without changing the workload?

### K04 — Add feedback scheduling

A multilevel feedback queue (MLFQ) uses recent CPU consumption to choose which task runs next.

**Build**  Use three levels with 1, 2 and 4 tick budgets. Carry consumed budget across voluntary yields, demote on exhaustion and boost every 64 ticks. Keep the policy selectable beside the baseline.

**Likely files**  `kernel/proc.c` · `kernel/trap.c` · `user/mlfqtest.c`

**Pass when**  Trace a CPU-bound task, a sleeper and a frequent yielder. Confirm demotion, periodic boosts and eventual progress. Distinguish timer ticks from dispatches.

### K05 — Run a lottery scheduler

A ticket is a weight. More tickets increase a runnable process's chance of selection over many draws.

**Build**  Select only runnable processes. Validate ticket limits, bound the sum and use a fixed seed for repeatable tests. Record wins over the interval in which all measured tasks are runnable.

**Likely files**  `kernel/proc.c` · `user/lotterytest.c`

**Pass when**  Try weights 1, 2 and 7 across several seeds. Compare observed shares with 10%, 20% and 70%. Explain variation, reject zero tickets and run the original policy again.

### K06 — Track physical page ownership

The allocator hands out physical pages. A virtual mapping may later share its page with another mapping.

**Build**  Instrument allocation and free counts, then introduce synchronized per-page reference counts. Specify how boot initializes free pages and when a page may rejoin the free list. Avoid counting device mappings.

**Likely files**  `kernel/kalloc.c` · `kernel/defs.h` · `user/pagestat.c`

**Pass when**  Check a controlled allocate and release cycle. Repeatedly start and reap children. At the same idle point free pages should return to the baseline. Catch underflow in a debug build.

## Following memory through a fault

How can the same address have a different meaning after fork?

### K07 — Trace demand allocation

Reserving space in a process does not require every physical page to exist immediately.

**Build**  The pinned version already has lazy allocation in vmfault. Trace that path, add first-touch counters and compare eager and lazy growth. Check user buffers passed to the kernel too.

**Likely files**  `kernel/vm.c` · `kernel/trap.c` · `kernel/sysproc.c`

**Pass when**  Reserve eight aligned pages, touch only the first and last and count new heap pages. Repeated access must not allocate again. Invalid and guard-page accesses stay invalid.

### K08 — Implement copy-on-write fork

Ordinary writable pages can be shared after fork until one process writes. Truly read-only pages must stay protected.

**Build**  Share eligible pages, tag formerly writable mappings, adjust references and invalidate stale translations. Resolve writes from both user faults and kernel copyout. Undo partial changes on allocation failure.

**Likely files**  `kernel/vm.c` · `kernel/kalloc.c` · `kernel/trap.c`

**Pass when**  Child changes 7 to 9 while parent keeps 7. Also test parent-first writes, kernel writes through a pipe, repeated forks, failed allocation and writes to read-only text.

### K09 — Compare page eviction strategies

A simulator lets you study replacement decisions independently of the live fault handler.

**Build**  Write a host-side trace simulator for FIFO, LRU and an offline optimal reference. Print hit and miss counts by capacity. Keep it separate from kernel code and describe the missing disk and swap mechanisms.

**Likely files**  `tools/pager/` · `docs/experiments/replacement.md`

**Pass when**  For the trace A B A C A B with two frames, expect FIFO 5 misses, LRU 4 and optimal 4. Verify an empty trace and a capacity large enough for all pages.

## Blocking, sharing and storage

When does one process want another to see its writes?

### K10 — Build a sleeping semaphore

A waiter must check availability and go to sleep without leaving a gap in which a wakeup can be lost.

**Build**  Build a bounded kernel semaphore over xv6 spinlocks, sleep and wakeup. Recheck conditions in a loop. Specify lock order, interruption and teardown. Run on one CPU before testing several.

**Likely files**  `kernel/ksem.c` · `kernel/defs.h` · `user/semtest.c`

**Pass when**  With one permit, check exclusive access. Kill a blocked task and verify shutdown. Stress repeated wait and signal cycles with a timeout.

### K11 — Map an explicitly shared page

Copy-on-write preserves private changes. Explicit sharing does the opposite. These mappings need distinct fork rules.

**Build**  Start with one page created by a parent and inherited by a child. Define attach, detach, exec and exit behavior. Reuse reference counts, protect metadata, exclude this page from copy-on-write and order access with a semaphore.

**Likely files**  `kernel/vm.c` · `kernel/proc.c` · `user/shmtest.c`

**Pass when**  Child writes 9, then signals. Parent reads 9 in the shared page and 7 in the private one. Repeat with opposite exit order and verify all references are released.

### K12 — Map a file on demand

A mapping ties part of an address space to a file. A fault can bring the corresponding file bytes into memory.

**Build**  Limit version one to page-aligned, read-only, private mappings of regular files. Retain a file reference, zero the final partial page and define whole-region unmap. Handle close, fork, exec and exit explicitly.

**Likely files**  `kernel/file.c` · `kernel/vm.c` · `user/maptest.c`

**Pass when**  Map a file spanning two pages and close the descriptor. Compare reads to file data, reject writes, then unmap. An access after unmap must fail only in the test child.

## Storage and the final kernel study

Can you separate a real improvement from the cost of observing it?

### K13 — Extend the filesystem

Block pointers determine how large a file can grow. Releasing them matters as much as allocating them.

**Build**  Add doubly indirect addressing, preserving the on-disk inode size by trading one direct slot. Update the image builder as needed. Use a disposable new image and release every level on truncate.

**Likely files**  `kernel/fs.h` · `kernel/fs.c` · `mkfs/mkfs.c`

**Pass when**  Write across both addressing boundaries. Verify contents after reboot. Delete and recreate a large file repeatedly without steadily losing disk blocks.

### K14 — Make kernel behavior visible

Printing inside a critical path changes its timing and can obscure the event you want to see.

**Build**  Collect bounded per-CPU events for dispatches, faults and page copies. Include timestamp, PID and event type. Count overflow. Drain after each run and compare with tracing disabled.

**Likely files**  `kernel/trace.c` · `user/traceview.c` · `tools/`

**Pass when**  Trigger a known sequence of faults. Check counts and force a tiny trace buffer to overflow. Compare tracing on and off under the same workload.

### K15 — Demonstrate memory semantics

A single experiment can connect system calls, fault handling, synchronization and resource ownership.

**Build**  Build one parent-child demo with private and explicitly shared pages. Run regression tests under the baseline policy, then repeat targeted workloads under each scheduler. Record any unsupported combinations.

**Likely files**  `user/osdemo.c` · `docs/results/` · `README.md`

**Pass when**  Reboot from a fresh image, reproduce the 7 versus 9 result and show pages returning to baseline. Include a scheduler comparison, a memory diagram and one bug investigation.

## One address, two outcomes

**Set up the test**  Place 7 in an ordinary writable page and 7 in a deliberately shared page. Fork a child. Keep the parent waiting until the child has written 9 to each location and exited.

**Private page**  At fork both mappings can point at the same physical page with writes disabled. A child write faults. The kernel gives the child a writable private copy. The parent still reads 7.

**Shared page**  The kernel deliberately preserves the shared mapping across fork. The child’s write updates the common physical page. Once wait returns, the parent reads 9.

**Find the bug**  If both values are 9, inspect copy-on-write protection. If both are 7, inspect whether the shared page was copied. If values are correct but free memory declines, inspect unmap and exit reference counts.

## Scope and extensions

Treat K04 and K05 as selectable policy experiments. K09 runs on the host and implements no kernel swap. Keep K12 and K13 as separate storage milestones. Repeat tests on multiple CPUs before claiming multicore support.

## References

- [MIT xv6 source and build prerequisites](https://github.com/mit-pdos/xv6-riscv)

- [MIT operating systems lectures and xv6 readings](https://pdos.csail.mit.edu/6.1810/2025/schedule.html)

- [Upstream virtual memory implementation](https://github.com/mit-pdos/xv6-riscv/blob/riscv/kernel/vm.c)
