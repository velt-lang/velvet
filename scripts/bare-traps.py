#!/usr/bin/env python3
"""Says which functions of a built program are nothing but a trap: whoever calls one ends the program at once.

    scripts/bare-traps.py <program> …

Velt can compile a function to that by mistake, and which one it is changes with the rest of the program (docs/velt-gaps.md), so tests
that pass say nothing of the app beside them. Run it on each app as it was built, before its names are stripped.

A function is told of when its first trap comes before any call, branch or return. That is no proof that somebody calls it: look at
who does. Exit code 0: there is none, 1: some are told of, 2: the program can't be read. For programs of macOS on arm64 so far.
"""
import struct
import subprocess
import sys

MACHO_64, ARM64, SEGMENT_64 = 0xFEEDFACF, 0x0100000C, 0x19


class Unread(Exception):
    pass


def code_of(path):
    """The section __text: its address and its bytes."""
    with open(path, "rb") as f:
        data = f.read()
    if len(data) < 32 or struct.unpack_from("<II", data) != (MACHO_64, ARM64):
        raise Unread("no program of macOS on arm64")
    at = 32
    for _ in range(struct.unpack_from("<I", data, 16)[0]):
        command, size = struct.unpack_from("<II", data, at)
        if command == SEGMENT_64:
            for i in range(struct.unpack_from("<I", data, at + 64)[0]):
                section = at + 72 + i * 80
                if data[section:section + 16].rstrip(b"\0") == b"__text":
                    address, length, offset = struct.unpack_from("<QQI", data, section + 32)
                    return address, data[offset:offset + length]
        at += size
    raise Unread("it has no code")


def names_of(path):
    """Address and names of each function, in order: several names may be of one."""
    told = subprocess.run(["nm", "-n", path], check=True, capture_output=True, text=True).stdout
    found = {}
    local = False
    for line in told.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in "tT":
            local = local or parts[1] == "t"
            found.setdefault(int(parts[0], 16), []).append(parts[2])
    if not local:
        raise Unread("its functions have no names: take the program as it was built, before strip")
    return sorted(found.items())


def is_trap(word):
    """udf, brk"""
    return word >> 16 == 0 or word & 0xFFE0001F == 0xD4200000


def leaves(word):
    return (
        word & 0x7C000000 == 0x14000000  # b, bl
        or word & 0xFF000000 == 0x54000000  # b.cond
        or word & 0x7C000000 == 0x34000000  # cbz, cbnz, tbz, tbnz
        or word & 0xFE000000 == 0xD6000000  # br, blr, ret
    )


def traps_in(path):
    """How many functions it has, and the names of those that are a trap."""
    start, code = code_of(path)
    # (The file's own head has a name as well, and is no code.)
    functions = [f for f in names_of(path) if start <= f[0] < start + len(code)]
    bare = []
    for i, (address, names) in enumerate(functions):
        end = functions[i + 1][0] if i + 1 < len(functions) else start + len(code)
        for at in range(address - start, min(end - start, len(code) - 3), 4):
            word = struct.unpack_from("<I", code, at)[0]
            if is_trap(word):
                bare.append((address, " = ".join(names)))
            if is_trap(word) or leaves(word):
                break
    return len(functions), bare


def main(paths):
    if not paths:
        print(__doc__.strip(), file=sys.stderr)
        return 2
    worst = 0
    for path in paths:
        try:
            count, bare = traps_in(path)
        except (Unread, OSError, subprocess.CalledProcessError) as e:
            print(f"{path}: {e}", file=sys.stderr)
            worst = 2
            continue
        print(f"{path}: {len(bare)} of {count} functions are nothing but a trap")
        for address, name in bare:
            print(f"  {address:#x} {name}")
        worst = max(worst, 1 if bare else 0)
    return worst


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
