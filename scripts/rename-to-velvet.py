#!/usr/bin/env python3
# veltui is velvet now (2026-12-23). Run once on a branch made before that, commit, then merge main:
# the same lines are changed the same way on both sides, so nothing conflicts over the name.
import subprocess, sys, pathlib
root = pathlib.Path(subprocess.check_output(["git", "rev-parse", "--show-toplevel"], text=True).strip())
names = subprocess.check_output(["git", "ls-files", "-z"], cwd=root, text=True).split("\0")
changed = 0
for name in filter(None, names):
    path = root / name
    if path.is_symlink() or not path.is_file() or name == "scripts/rename-to-velvet.py":
        continue
    old = path.read_bytes()
    if b"\0" in old[:4096]:
        continue
    new = old.replace(b"veltui", b"velvet").replace(b"VELTUI", b"VELVET").replace(b"Veltui", b"Velvet")
    if new != old:
        path.write_bytes(new)
        changed += 1
print(f"{changed} files changed; now: velt install, scripts/check.sh")
