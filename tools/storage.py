"""K13. Use two QEMU boots on a disposable copy and check the bitmap."""
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
from guest import Guest, ROOT

BSIZE = 1024
BLOCKS = 525


def bitmap(disk):
    with disk.open('rb') as f:
        f.seek(BSIZE)
        magic, size, _, _, _, _, _, start = struct.unpack('<8I', f.read(32))
        if magic != 0x10203041 or size > BSIZE * 8:
            raise ValueError("expected a K13 single-bitmap image")
        f.seek(start * BSIZE)
        return f.read(BSIZE)


def boot(disk, action):
    guest = Guest(1, disk)
    try:
        guest.wait_for(rb"^\$ ", 45)
        guest.command("bigtest " + action, rb"^bigtest: PASS$", 180)
    finally:
        guest.close()


def check():
    with tempfile.TemporaryDirectory(prefix='minios-storage-') as tmp:
        tmp = Path(tmp)
        disk = tmp / 'guest.img'
        shutil.copyfile(ROOT / 'fs.img', disk)
        initial = bitmap(disk)
        boot(disk, 'create')
        changes = sum(bin(a ^ b).count('1') for a, b in zip(initial, bitmap(disk)))
        if changes != BLOCKS + 4:
            raise RuntimeError(f"expected 525 data and 4 index blocks, got {changes}")
        boot(disk, 'verify')
        if bitmap(disk) != initial:
            raise RuntimeError("allocation bitmap changed after deletion")

        # Exercise mkfs's own double-indirect writer independently of bmap.
        for name in ('init', 'sh', 'bigtest'):
            shutil.copyfile(ROOT / 'user' / ('_' + name), tmp / ('_' + name))
        with (tmp / 'k13.data').open('wb') as f:
            for i in range(BLOCKS):
                f.write(struct.pack('<256I', *range(i * 256, (i + 1) * 256)))
        subprocess.run([ROOT / 'mkfs/mkfs', disk, '_init', '_sh', '_bigtest',
                        'k13.data'], cwd=tmp, check=True)
        boot(disk, 'verify')
        print("PASS K13 reboot, bitmap recovery and mkfs")


if __name__ == '__main__':
    check()
