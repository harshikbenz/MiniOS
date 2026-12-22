#!/usr/bin/env python3
"""Check a disposable xv6 guest over QEMU's serial console."""
import argparse
import os
from pathlib import Path
import re
import selectors
import shutil
import signal
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


class Guest:
    def __init__(self, cpus, disk):
        # Pass an alternate drive through the same machine and device options as make qemu.
        # The temporary disk is a copy, so even a killed test cannot alter a learner's fs.img.
        args = ["qemu-system-riscv64", "-machine", "virt", "-bios", "none",
                "-kernel", "kernel/kernel", "-m", "128M", "-smp", str(cpus),
                "-nographic", "-monitor", "none", "-serial", "stdio",
                "-global", "virtio-mmio.force-legacy=false",
                "-drive", f"file={disk},if=none,format=raw,id=x0",
                "-device", "virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0"]
        self.proc = subprocess.Popen(args, cwd=ROOT, stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        self.buffer = bytearray()

    def wait_for(self, pattern, seconds):
        until = time.monotonic() + seconds
        with selectors.DefaultSelector() as selector:
            selector.register(self.proc.stdout, selectors.EVENT_READ)
            while True:
                if any(marker in self.buffer for marker in
                       (b"panic:", b"SOME TESTS FAILED", b"FAILED -- lost", b"dispatchtest: FAILED",
                        b"pstattest: FAILED", b"pstat: snapshot failed")):
                    raise RuntimeError("kernel panic or guest test failure")
                if re.search(rb"^\w+: FAILED", self.buffer, re.MULTILINE):
                    raise RuntimeError("guest experiment failed")
                match = re.search(pattern, self.buffer, re.MULTILINE)
                if match:
                    del self.buffer[:match.end()]
                    return
                left = until - time.monotonic()
                if left <= 0 or not selector.select(left):
                    raise TimeoutError(f"guest did not produce {pattern!r}")
                part = os.read(self.proc.stdout.fileno(), 8192)
                if not part:
                    raise RuntimeError("QEMU exited early")
                print(part.decode("utf-8", errors="replace"), end="", flush=True)
                self.buffer.extend(part.replace(b"\r", b""))

    def command(self, command, expected, seconds=20):
        self.proc.stdin.write(command.encode("ascii") + b"\n")
        self.proc.stdin.flush()
        self.wait_for(expected, seconds)
        self.wait_for(rb"^\$ ", seconds)

    def close(self):
        if self.proc.poll() is None:
            self.proc.send_signal(signal.SIGTERM)
            try:
                self.proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait()
        self.proc.stdin.close()
        self.proc.stdout.close()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cpus", type=int, choices=(1, 2, 3), default=1)
    parser.add_argument("--full", action="store_true", help="run all upstream usertests")
    args = parser.parse_args()
    print(f"MiniOS boot check, CPUS={args.cpus}, full={args.full}", flush=True)
    with tempfile.TemporaryDirectory(prefix="minios-") as tmp:
        disk = Path(tmp) / "guest.img"
        shutil.copyfile(ROOT / "fs.img", disk)
        guest = Guest(args.cpus, disk)
        try:
            guest.wait_for(rb"^xv6 kernel is booting$", 45)
            guest.wait_for(rb"^init: starting sh$", 45)
            guest.wait_for(rb"^\$ ", 15)
            guest.command("echo ready", rb"^ready$")
            guest.command("ls", rb"^usertests +[0-9]+ ")
            guest.command("dispatchtest", rb"^dispatchtest: PASS$")
            guest.command("pstat", rb"^[0-9]+[ \t]+RUNNING[ \t]+[1-9][0-9]*[ \t]+pstat$")
            guest.command("pstattest", rb"^pstattest: PASS$")
            if args.cpus == 1:
                guest.command("schedtest", rb"^schedtest: PASS$", 20)
                guest.command("mlfqtest", rb"^mlfqtest: PASS$", 35)
                guest.command("lotterytest", rb"^lotterytest: PASS$", 40)
            guest.command("pagestat", rb"^pagestat: PASS$", 20)
            guest.command("lazytest", rb"^lazytest: PASS$", 20)
            guest.command("cowtest", rb"^cowtest: PASS$", 50)
            guest.command("semtest", rb"^semtest: PASS$", 20)
            guest.command("shmtest", rb"^shmtest: PASS$", 20)
            guest.command("maptest", rb"^maptest: PASS$", 20)
            guest.command("traceview", rb"^traceview: PASS$", 20)
            guest.command("regiontest", rb"^regiontest: PASS$", 90)
            guest.proc.stdin.write(b"osdemo\n")
            guest.proc.stdin.flush()
            for mode in range(4 if args.cpus == 1 else 1):
                guest.wait_for(fr"^policy={mode} private=7 shared=9 free=(\d+)/\1$".encode(), 20)
            guest.wait_for(rb"^osdemo: PASS$", 15)
            guest.wait_for(rb"^\$ ", 15)
            if args.full:
                guest.command("usertests", rb"^ALL TESTS PASSED$", 720)
        finally:
            guest.close()
    if args.full:
        for script in ["tools/pager/test_pager.py", "tools/storage.py"]:
            subprocess.run([sys.executable, "-B", script], cwd=ROOT, check=True)
    print(f"\nPASS MiniOS guest, CPUS={args.cpus}, full={args.full}")


if __name__ == "__main__":
    main()
