# velt-half.py <callgrind file> <divisor>: what of a page is the language's and not the framework's, per unit: the appends of text by who calls them, the
# blocks taken from the heap by who asks, and the counts (shares and drops) by the kind of value.
import re, sys

names = {}; fn = None; callee = None; own = {}; edges = {}; calls = {}; pending = None
for l in open(sys.argv[1]):
    m = re.match(r"(c?)fn=\((\d+)\)(?: (.*))?$", l)
    if m:
        if m[3]: names[m[2]] = m[3].strip()
        if m[1]: callee = m[2]
        else: fn = m[2]
        continue
    m = re.match(r"calls=(\d+)", l)
    if m:
        pending = int(m[1]); continue
    m = re.match(r"[+\-*\d]\S* (\d+)$", l)
    if m:
        if pending is not None:
            e = edges.setdefault((fn, callee), [0, 0]); e[0] += pending; e[1] += int(m[1])
            calls[callee] = calls.get(callee, 0) + pending; pending = None
        else:
            own[fn] = own.get(fn, 0) + int(m[1])
unit = float(sys.argv[2])
name = lambda i: re.sub(r"'\d+$", "", names[i])
short = lambda n: re.sub(r"_T\d.*", "", n)[-58:]

def total(pattern):
    ids = [i for i in names if re.search(pattern, name(i))]
    return sum(own.get(i, 0) for i in ids) / unit, sum(calls.get(i, 0) for i in ids) / unit

def by_caller(pattern, most=8):
    rows = {}
    for (f, c), (n, cost) in edges.items():
        if re.search(pattern, name(c)):
            r = rows.setdefault(short(name(f)), [0, 0]); r[0] += n; r[1] += cost
    for k, (n, cost) in sorted(rows.items(), key=lambda x: -x[1][0])[:most]:
        print(f"    {n / unit:9.1f} calls {cost / unit:10.0f} with all they call  {k}")

a, n = total(r"strAppend$"); print(f"strAppend: {n:.0f} calls, {a:.0f} own instructions, {a / max(n, 1):.0f} a call; by caller:"); by_caller(r"strAppend$")
a, n = total(r"^__memcpy"); print(f"memcpy: {n:.0f} calls, {a:.0f} instructions")
heap = r"^_?mi_|^velt\.heap\."
a, _ = total(heap); _, n = total(r"^mi_malloc$|^mi_calloc$|^mi_realloc$|^_mi_theap_realloc_zero$")
print(f"heap: {n:.0f} blocks, {a:.0f} instructions in malloc and free, {a / max(n, 1):.0f} a block; who asks:"); by_caller(r"^mi_malloc$|^velt\.heap\.alloc$|^velt\.heap\.realloc$", 12)
kinds = [("closures (environments)", r"_Genv_drop|_Genv_clone|_Gdyndrop_\d+closure"), ("texts", r"strDrop|strClone|_Gdyndrop_6string|_Gdynshare_6string|buffer__count"),
         ("lists", r"_G(drop|share|dyndrop|dynshare)_\d+.*_5b_5d"), ("unions and options", r"_G(drop|share|dyndrop|dynshare)_\d+.*(Option|_230_3d)"),
         ("objects and classes", r"_G(drop|share|dyndrop|dynshare|objdrop)_")]
seen = set(); print("counts (shares and drops), own instructions and calls, by kind:")
for label, p in kinds:
    ids = [i for i in names if re.search(p, name(i)) and i not in seen]; seen.update(ids)
    print(f"    {sum(own.get(i, 0) for i in ids) / unit:9.0f} {sum(calls.get(i, 0) for i in ids) / unit:9.1f} calls  {label}")
print(f"all: {sum(own.values()) / unit:.0f}")
