# htb-kernel-adventure1

Notes, exploit code, and a benchmark writeup from HackTheBox's **kernel1** — the hardest box I've finished. Two things came out of it worth sharing on their own: a race-condition privesc against a custom kernel module, and a three-way benchmark of hash-cracking methods (C brute force, Python brute force, and `angr` symbolic execution) against a hash gate elsewhere in the box.

This repo does **not** include the machine's rootfs, compiled binaries, or the flag — just the code and analysis.

## `exploit/` — the kernel module race

`mysu.ko` is a small custom character-device driver that lets a process become uid `1000` or `1001` if it can supply the right 4-byte hash. `mysu.c` here is a corrected reconstruction of that driver, verified line-by-line against `objdump`/`readelf -r` output on the real `.ko`.

The actual bug: `dev_write()` never caches the requested uid in a local variable — it dereferences the raw userspace buffer pointer three separate times (once for each of the uid1/uid2 equality checks, once again right before `commit_creds`). `exploit.c` races a second thread that flips the first 4 bytes of the write buffer between a valid uid and `0` (root), timing it to land between the passing check and the final fetch.

```
run.sh          # qemu-system-x86_64 boot line for the challenge's initramfs kernel
```

## `hash-race/` — three ways to crack a hash

A separate, unrelated part of the box: a compiled checker (`hash.c`) reads 4 bytes from stdin and prints `Flag` only if a hand-rolled hash of those bytes matches a constant compiled into the binary (`0x03319f75`). 2³² possible inputs — small enough to brute-force outright, so I timed three approaches:

| method | wall time | notes |
|---|---:|---|
| C, brute force, single-threaded (`-O2`) | 126.7s | exhaustive, found both preimages |
| C, brute force, 4 threads (`brute_mt.c`) | 63.0s | same sweep, sharded across cores |
| Python, brute force (`brute.py`) | ~314 min (extrapolated) | measured 227,797 hashes/sec over a 3M sample, not run to completion |
| `angr`, symbolic execution (`solve.py`) | 7.9s | solves the compiled binary directly, first satisfying input only |

Full breakdown — including a signed-vs-unsigned `char` bug that quietly broke both brute-force ports, and a diagram of why `angr` wins architecturally (not just numerically) — is in [`writeup/racing-the-hash.html`](writeup/racing-the-hash.html).

To reproduce the `angr` run:

```bash
python3.12 -m venv venv        # angr needs Python <= 3.12
source venv/bin/activate
pip install angr
python hash-race/solve.py <path-to-the-hash-binary>
```

(The `hash` binary itself isn't in this repo — it's a compiled artifact from the challenge. This is the source used to reason about it and reproduce the constant.)

## `notes.txt`

A note-to-self from partway through the box, kept as-is for context.
