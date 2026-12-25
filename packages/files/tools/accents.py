#!/usr/bin/env python3
"""Prints the table of src/accents.velt: for each accent the letters it goes with, each followed by the two as one sign."""
import unicodedata

pairs = {}
for sign in range(0xC0, 0x10000):
    parts = unicodedata.decomposition(chr(sign)).split()
    if len(parts) != 2 or parts[0].startswith("<"):
        continue
    letter, accent = (int(p, 16) for p in parts)
    if not (0x300 <= accent <= 0x36F or accent in (0x3099, 0x309A)):
        continue
    if unicodedata.normalize("NFC", chr(letter) + chr(accent)) == chr(sign):
        pairs.setdefault(accent, []).append(chr(letter) + chr(sign))

print("export const ACCENTS: readonly [i64, string][] = [")
for accent, letters in sorted(pairs.items()):
    text = "".join(letters).replace("\\", "\\\\").replace('"', '\\"')
    print(f'  [0x{accent:04x}, "{text}"],')
print("];")
