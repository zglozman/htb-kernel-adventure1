import sys
import time
import struct

TARGET = 0x03319f75

def h(buf):
    r = 0
    for c in buf:
        c = c - 256 if c >= 128 else c  # buf[i] is `char` (signed) in the original C
        tmp = (r + c) & 0xffffffff
        tmp = (tmp * 0x401) & 0xffffffff
        r = (tmp ^ (tmp >> 6) ^ (c & 0xffffffff)) & 0xffffffff
    return r

def search(start, count):
    found = []
    for i in range(start, start + count):
        buf = struct.pack("<I", i)
        # emulate strlen() truncation at the first NUL byte, like the C version
        z = buf.find(b"\x00")
        if z != -1:
            buf = buf[:z]
        if h(buf) == TARGET:
            found.append(i)
    return found

if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 2_000_000
    start = time.perf_counter()
    matches = search(0, n)
    elapsed = time.perf_counter() - start
    rate = n / elapsed
    print(f"scanned {n} candidates in {elapsed:.3f}s ({rate:.0f}/s)")
    print(f"matches in range: {[hex(m) for m in matches]}")
    full = 2**32
    print(f"extrapolated full 2^32 sweep: {full/rate:.1f}s ({full/rate/60:.1f} min) at this rate")
