# htb-kernel-adventure1

Notes, exploit code, and a benchmark writeup from HackTheBox's **kernel1** — the hardest box I've finished. Two things came out of it worth sharing on their own: a race-condition privesc against a custom kernel module, and a three-way benchmark of hash-cracking methods (C brute force, Python brute force, and `angr` symbolic execution) against a hash gate elsewhere in the box.

This repo does **not** include the machine's rootfs, compiled binaries, or the flag — just the code and analysis.

## `exploit/` — the kernel module race

`mysu.ko` is a small custom character-device driver that lets a process become uid `1000` or `1001` if it can supply the right 4-byte hash. `mysu.c` here is a corrected reconstruction of that driver, verified line-by-line against `objdump`/`readelf -r` output on the real `.ko`.

The actual bug: `dev_write()` never caches the requested uid in a local variable — it dereferences the raw userspace buffer pointer three separate times (once for each of the uid1/uid2 equality checks, once again right before `commit_creds`). `exploit.c` races a second thread that flips the first 4 bytes of the write buffer between a valid uid and `0` (root), timing it to land between the passing check and the final fetch.

```
run.sh          # qemu-system-x86_64 boot line for the challenge's initramfs kernel
poc.py          # end-to-end proof-of-concept: boots the kernel, runs the race, proves uid 1000 -> 0
```

### Running it end-to-end

`poc.py` boots the actual challenge kernel in QEMU, logs in as uid 1000, runs `exploit`, waits for
the race to land, and checks `id` before and after to prove the privesc actually happened. It does
**not** print the flag's contents — only its size, as evidence root was reached:

```
[*] booting the challenge kernel...
[*] shell is interactive
[*] before: uid=1000(user) gid=1000(user) groups=1000(user)
[*] racing /dev/mysu...
[+] System pwned!
[+] after:  uid=0(root) gid=0(root) groups=1000(user)
[+] read /flag as root: 23 bytes
[*] guest powered off cleanly
```

This repo doesn't ship the challenge's `bzImage` or `rootfs2.cpio` (see below), so to run it yourself:

```bash
pip install pexpect

# 1. Get the original challenge kernel + initramfs (not included here).
# 2. Make sure the initramfs has `exploit` (built from exploit.c) and `mysu.ko`
#    sitting at its root, exactly as the box shipped them — that's what
#    /init insmod's and what the uid-1000 shell finds on login.
# 3. Run it:
python3 exploit/poc.py --bzimage /path/to/bzImage --initrd /path/to/rootfs2.cpio
```

Synchronization with the guest shell is done with shell-arithmetic markers (`echo $((a+b))`) rather
than a naive prompt regex — QEMU's SeaBIOS/iPXE boot banner can contain stray `/`, `#`, or `$`
characters that a plain prompt match will trigger on before the real shell has even started, and a
literal text marker gets falsely matched against the terminal echoing back its own typed input. An
arithmetic marker's printed result never appears in the command that produced it, so it can only
match the real output.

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
