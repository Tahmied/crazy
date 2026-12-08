#!/usr/bin/env python3
"""Write malformed WAL files and make sure the CLI survives opening them."""
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

def record(key, value, deleted=False, corrupt=False):
    k = key.encode()
    v = b"" if deleted else value.encode()
    crc = zlib.crc32(k + v) & 0xFFFFFFFF
    if corrupt:
        crc ^= 0xFF
    vlen = 0xFFFFFFFF if deleted else len(v)
    return struct.pack("<IIII", 0x5245434B, len(k), vlen, crc) + k + v

def main():
    cli = sys.argv[1] if len(sys.argv) > 1 else "./build/ckv"
    rng = random.Random(2024)
    for case in range(25):
        d = tempfile.mkdtemp(prefix="crazy-fuzz-")
        try:
            data = b"".join(
                record("k%d" % i, "v%d" % i, corrupt=(rng.random() < 0.2))
                for i in range(rng.randint(1, 20)))
            if rng.random() < 0.5:
                data = data[:rng.randrange(len(data) + 1)]
            with open(os.path.join(d, "wal.log"), "wb") as f:
                f.write(data)
            r = subprocess.run([cli, "--data", d, "list"],
                               stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL,
                               timeout=10)
            if r.returncode not in (0, 1):
                print("case %d: unexpected exit %d" % (case, r.returncode))
                return 1
        finally:
            shutil.rmtree(d)
    print("fuzz: 25 WAL cases survived")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
