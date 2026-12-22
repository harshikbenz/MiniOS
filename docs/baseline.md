# K00 · Unmodified xv6 baseline

[CI run 51070784750](https://github.com/harshikbenz/MiniOS/actions/runs/51070784750) passed on 22 December 2026. Use this record to distinguish behavior inherited from xv6 from changes made in later phases.

| Field | Observed value |
| --- | --- |
| MIT branch and commit | [riscv at fa2ddcb](https://github.com/mit-pdos/xv6-riscv/commit/fa2ddcb7ca87a77af579380a6eafd5aff163b44f) |
| MiniOS baseline | [76aefb2](https://github.com/harshikbenz/MiniOS/commit/76aefb2fda49ba9fc6ad89963af141fffadd5254) |
| Source comparison | No differences in kernel, user, mkfs, Makefile, LICENSE, README or test-xv6.py |
| MiniOS-specific changes | Linux workflow, disposable guest test driver and upstream revision file |
| Host | GitHub-hosted Ubuntu 26.04 runner |
| Toolchain | riscv64-linux-gnu-gcc 15.2.0, GNU Make 4.4.1 |
| Emulator | qemu-system-riscv64 10.2.1, virt machine, 128 MiB of guest RAM |
| One virtual CPU | Boot, shell, echo, ls and full usertests passed, including the slow tests |
| Three virtual CPUs | Harts 1 and 2 started and the shell, echo and ls checks passed |
| Failures | None observed in those checks. The separate upstream filesystem crash suite was outside this run. |

## Selected serial output

```text
xv6 kernel is booting
init: starting sh
$ echo ready
ready
$ ls
usertests      2 15 213544
$ usertests
usertests starting
usertests slow tests starting
ALL TESTS PASSED
```

This is an excerpt. The directory listing and individual test progress are abbreviated. The [K00 exercise](phases/K00.md) includes commands for a detached worktree at the exact baseline.

## Existing functionality

- The scheduler scans the process table for RUNNABLE entries. It takes the individual process lock before marking a process RUNNING.
- Lazy page allocation is already present. Inspect [sys_sbrk](https://github.com/harshikbenz/MiniOS/blob/76aefb2/kernel/sysproc.c), [usertrap](https://github.com/harshikbenz/MiniOS/blob/76aefb2/kernel/trap.c) and [vmfault](https://github.com/harshikbenz/MiniOS/blob/76aefb2/kernel/vm.c) before K07.
- The syscall table already uses numbers 1 through 22. The generated getpid stub loads 11 into a7 and executes ecall. The kernel returns the process ID in a0.

## Verify provenance

In a full clone run `sh tools/upstream.sh`, then run the command below. Exit status zero confirms the K00 source matches the original for these paths.

```sh
git diff --exit-code mit-xv6 76aefb2fda49ba9fc6ad89963af141fffadd5254 -- kernel user mkfs Makefile LICENSE README test-xv6.py
```
