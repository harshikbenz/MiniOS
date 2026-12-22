# MiniOS

[![RISC-V guest tests](https://github.com/harshikbenz/MiniOS/actions/workflows/test.yml/badge.svg)](https://github.com/harshikbenz/MiniOS/actions/workflows/test.yml)

MiniOS is a sequence of kernel experiments built on [MIT's xv6 for RISC-V](https://github.com/mit-pdos/xv6-riscv). Start by following a boot from the first stack in assembly to the shell. Then look inside the scheduler, page allocator, synchronization primitives and filesystem.

**[First lesson](docs/phases/K00.md)** · **[Build plan](docs/ROADMAP.md)** · **[Baseline](docs/baseline.md)** · **[Verified results](docs/results/K15.md)** · **[CI runs](https://github.com/harshikbenz/MiniOS/actions)**

## Start with the final experiment

Build the guest, boot with `make CPUS=1 qemu` and run `osdemo`. A child writes 9 to two locations that both started at 7. The parent sees **7 in private memory and 9 in shared memory**. The demo repeats under the baseline, priority, feedback and lottery schedulers, checking free-page recovery every time. See [the experiment and bug investigation](docs/phases/K15.md).

**Image compatibility.** K13 changes the on-disk format. Preserve any files you need from older guest images before rebuilding. Building the filesystem replaces the local `fs.img`. The automated tests use temporary copies.

## Project map

| Phases | Experiments | Status |
| --- | --- | --- |
| [K00](docs/phases/K00.md) | Boot unchanged xv6, trace getpid and run regression tests | Baseline |
| [K01](docs/phases/K01.md) | Count scheduler dispatches with getdispatches() | Implemented |
| [K02](docs/phases/K02.md) | Inspect process state with getpstat() and pstat | Implemented |
| [K03](docs/phases/K03.md) | Strict priority with rotation among ties | Implemented |
| [K04](docs/phases/K04.md) | Three feedback levels, timer budgets and periodic boosts | Implemented |
| [K05](docs/phases/K05.md) | Seeded lottery scheduling | Implemented |
| [K06](docs/phases/K06.md) | Physical page ownership and allocator accounting | Implemented |
| [K07](docs/phases/K07.md) | First-touch accounting for lazy heap pages | Implemented |
| [K08](docs/phases/K08.md) | Copy-on-write fork and kernel writes | Implemented |
| [K09](docs/phases/K09.md) | FIFO, LRU and offline optimal page replacement on the host | Implemented |
| [K10](docs/phases/K10.md) | Sleeping semaphore with bounded permits | Implemented |
| [K11](docs/phases/K11.md) | A shared page inherited across fork | Implemented |
| [K12](docs/phases/K12.md) | Demand-loaded read-only file region | Implemented |
| [K13](docs/phases/K13.md) | Double-indirect addressing and reboot verification | Implemented |
| [K14](docs/phases/K14.md) | Bounded per-CPU event tracing | Implemented |
| [K15](docs/phases/K15.md) | Compare private and shared writes under four schedulers | Implemented |

**CPU scheduling lives here.** In [PulseIPC](https://github.com/harshikbenz/PulseIPC), a worker chooses which queued task to run. In MiniOS the kernel chooses which runnable process gets a CPU. The starting policy is xv6's existing scan of the process table.

## First kernel extension

Run `dispatchtest` inside the guest. The parent checks its dispatch count before and after sleeping, then starts and reaps three children. Each child has an independent counter. The [K01 walkthrough](docs/phases/K01.md) follows the value from the scheduler to a user program. K01 adds instrumentation to the original scheduling policy. [Verification on one and three virtual CPUs](https://github.com/harshikbenz/MiniOS/actions/runs/51071826767) passed, including the full single-CPU xv6 regression suite.

## Inspect processes

Run `pstat` at the guest prompt to see the PID, state, dispatch count and program name of each visible process. Try to explain why the shell is sleeping while `pstat` runs. Each row is sampled under its own process lock, so the table can span several instants. Run `pstattest` to check buffer limits, invalid addresses and what happens as a child exits. The [K02 walkthrough](docs/phases/K02.md) follows one row from the process table to the terminal.

## Compare schedulers

Boot with `make CPUS=1 qemu`. Run `schedtest` to observe starvation, `mlfqtest` to trace budgets and boosts, and `lotterytest` to compare dispatch shares across seeds. Each experiment restores the original xv6 scheduler. Only a single-CPU guest accepts policy changes. The multicore checks use the baseline.

## Follow a page

At the guest prompt use `pagestat` to check free pages, `lazytest` to trace first touches and `cowtest` to check private writes after fork. The final test intentionally faults two disposable children to exercise text protection and memory exhaustion. Look for `cowtest: PASS`.

Run `semtest`, `shmtest` and `maptest` to try blocking, explicit sharing and file-backed faults. The file test deliberately tries a write and a read after unmapping in separate children. Both user faults are expected. For the host-only replacement experiment, run `python3 -B tools/pager/test_pager.py`.

Run `traceview` to see event counts and overflow. Run `regiontest` to check mapping boundaries. From the host, `python3 -B tools/storage.py` checks a large file across boots and compares the allocation bitmap after deletion.

## Run it

You can read the serial output in [GitHub Actions](https://github.com/harshikbenz/MiniOS/actions) without installing a cross-compiler. For a local run, use Git, Make, a native C compiler, Perl, Python 3, bc, RISC-V GCC and binutils, and QEMU with the RISC-V system emulator. CI uses Ubuntu 26.04. On that system install the tools with

```sh
sudo apt-get update
sudo apt-get install -y git build-essential perl python3 bc gcc-riscv64-linux-gnu qemu-system-riscv
```

On a Mac with Command Line Tools and Homebrew, the corresponding cross-compiler and emulator can be installed with `brew install riscv64-elf-gcc qemu`. The [Makefile](Makefile) detects several tool prefixes. Check that `qemu-system-riscv64 --version` works before booting.

```sh
git clone https://github.com/harshikbenz/MiniOS.git
cd MiniOS
make -j2 kernel/kernel fs.img
python3 tools/guest.py
python3 tools/guest.py --full
python3 tools/guest.py --cpus 3
```

The [test driver](tools/guest.py) uses a temporary disk. The full run includes the 75 xv6 tests, the replacement simulator checks and the storage reboot test. K13 adapts the writebig workload to the teaching disk by testing 524 blocks across both indexing boundaries. For an interactive shell, run `make CPUS=1 qemu` on your host. At the xv6 prompt enter `echo ready`, `ls` or `usertests`. Leave interactive QEMU with Ctrl+A followed by X. The interactive guest uses the working disk image. Running `make clean` removes that image and any files you created inside it.

## Read the changes

The [K00 source snapshot](https://github.com/harshikbenz/MiniOS/tree/76aefb2fda49ba9fc6ad89963af141fffadd5254) uses MIT revision [fa2ddcb](https://github.com/mit-pdos/xv6-riscv/commit/fa2ddcb7ca87a77af579380a6eafd5aff163b44f). MiniOS has its own commit history. The original [license](LICENSE), guest [README](README) and upstream test script remain in the tree. The CI workflow is specific to MiniOS.

```sh
sh tools/upstream.sh
git log -5 mit-xv6
git diff mit-xv6 HEAD -- kernel user Makefile
```

The helper fetches the pinned upstream history into a local reference branch without switching your checkout. The [roadmap](docs/ROADMAP.md) documents how to test each proposed change. Keep an experiment record with [the phase template](docs/phases/TEMPLATE.md).
