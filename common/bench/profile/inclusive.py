# inclusive.py <callgrind file> <divisor> <part of a name> …: for each function whose name has one of the parts, its own
# instructions, those of all it calls, and its calls, per unit. (A function that calls itself counts what it calls more than once.)
# The file has to have the functions' names: causes.py says how such a program is built.
import re, sys

if len(sys.argv) < 4:
    sys.exit("usage: inclusive.py <callgrind file> <divisor: the pages that were written> <part of a name> …")

names = {}; fn = None; callee = None; own = {}; below = {}; calls = {}; pending = False
for l in open(sys.argv[1]):
    m = re.match(r"(c?)fn=\((\d+)\)(?: (.*))?$", l)
    if m:
        if m[3]: names[m[2]] = m[3].strip()
        if m[1]: callee = m[2]
        else: fn = m[2]
        continue
    m = re.match(r"calls=(\d+)", l)
    if m:
        calls[callee] = calls.get(callee, 0) + int(m[1]); pending = True; continue
    m = re.match(r"[+\-*\d]\S* (\d+)$", l)
    if m:
        if pending:
            below[fn] = below.get(fn, 0) + int(m[1]); pending = False
        else:
            own[fn] = own.get(fn, 0) + int(m[1])
unit = float(sys.argv[2])
rows = {}
for i, n in names.items():
    n = re.sub(r"'\d+$", "", n)
    r = rows.setdefault(n, [0, 0, 0])
    r[0] += own.get(i, 0); r[1] += below.get(i, 0); r[2] += calls.get(i, 0)
for part in sys.argv[3:]:
    for n, (a, b, c) in sorted(rows.items(), key=lambda x: -(x[1][0] + x[1][1])):
        if part in n and a + b > 0:
            print(f"{(a + b) / unit:10.1f} {a / unit:9.1f} {c / unit:8.2f}  {n[:120]}")
