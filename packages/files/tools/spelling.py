#!/usr/bin/env python3
"""tools/spelling.py: prints src/signs.velt. tools/spelling.py --sums: prints what tests/spelling.test.velt compares with.
Both are Unicode's data as this Python has it."""
import sys
import unicodedata

KOREAN = range(0xAC00, 0xD7A4)  # It goes by a rule: src/spelling.velt.


def composed(text):
    return unicodedata.normalize("NFC", text)


def tables():
    pairs, apart, other, orders = {}, [], [], []
    for sign in range(0x110000):
        order = unicodedata.combining(chr(sign))
        if order and orders and orders[-1][1] == sign - 1 and orders[-1][2] == order:
            orders[-1][1] = sign
        elif order:
            orders.append([sign, sign, order])
        parts = unicodedata.decomposition(chr(sign)).split()
        if not parts or parts[0].startswith("<") or sign in KOREAN:
            continue
        signs = "".join(chr(int(p, 16)) for p in parts)
        if len(signs) == 1:
            other.append(chr(sign) + signs)
        elif composed(signs) == chr(sign):
            pairs.setdefault(ord(signs[1]), []).append(signs[0] + chr(sign))
        else:
            apart.append(chr(sign) + signs)
    return pairs, apart, other, orders


def text(parts):
    return '"' + "".join(parts).replace("\\", "\\\\").replace('"', '\\"') + '"'


def table():
    pairs, apart, other, orders = tables()
    print("// files (internal): letters and their marks, for spelling.velt. Made by tools/spelling.py from Unicode's data.\n")
    print("/** A mark, and the letters it goes with, each followed by the two as one sign. */")
    print("export const PAIRS: readonly [i64, string][] = [")
    for mark, letters in sorted(pairs.items()):
        print(f"  [0x{mark:04x}, {text(letters)}],")
    print("];\n")
    print("/** Signs that are always written as two, each followed by these. */")
    print(f"export const APART: string = {text(apart)};\n")
    print("/** Signs that stand for another, each followed by it. */")
    print("export const OTHER: string =")
    step = 60
    lines = [text(other[i : i + step]) for i in range(0, len(other), step)]
    print("  " + " +\n  ".join(lines) + ";\n")
    print("/** Marks have an order among themselves: the first and the last of a run, and its place, as hexadecimal numbers. */")
    print("export const ORDERS: string =")
    runs = [" ".join(f"{n:x}" for n in run) for run in orders]
    lines = [text([" ".join(runs[i : i + 12]) + " "]) for i in range(0, len(runs), 12)]
    print("  " + " +\n  ".join(lines) + ";")


def fnv(text):
    h = 0xCBF29CE484222325
    for b in text.encode():
        h = (h ^ b) * 0x100000001B3 % 2**64
    return h


def sums():
    every = [chr(c) for c in range(1, 0x110000) if not 0xD800 <= c <= 0xDFFF]
    print("every sign", fnv("".join(composed(c) + "\n" for c in every)))
    # Letters and marks that matter, by a chance the test can make too.
    pairs, apart, other, orders = tables()
    pool = [ord(s) for mark, letters in sorted(pairs.items()) for s in chr(mark) + "".join(letters)]
    pool += [ord(s) for s in "".join(apart)] + [run[0] for run in orders] + [0x1100, 0x1112, 0x1161, 0x11A8, 0x11C2, 0xAC00]
    seed, all_ = 1, []
    for _ in range(20000):
        word = ""
        for _ in range(6):
            seed = (seed * 6364136223846793005 + 1442695040888963407) % 2**64
            word += chr(pool[(seed >> 33) % len(pool)])
        all_.append(composed(word) + "\n")
    print("by chance", fnv("".join(all_)))


sums() if sys.argv[1:] == ["--sums"] else table()
