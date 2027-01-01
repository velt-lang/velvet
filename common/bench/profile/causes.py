# causes.py <callgrind file> <divisor>: a page's own instructions per unit, gathered by what they are for. The first kind whose
# pattern a function's name has takes it; what none takes is "the rest" (the program's start is in there).
# The file has to have the functions' NAMES: the program that scripts/budgets.sh builds has none, and then nearly all of a page is "the rest". Build one
# with them first, in target/common/bench (which `scripts/budgets.sh server` has made): velt build --release -g -o b, then
# VELT_THREADS=1 valgrind --tool=callgrind --dump-instr=no --callgrind-out-file=cg ./b shop velvet 100, and causes.py cg 100. (common/README.md, "What a page costs".)
import re, sys

if len(sys.argv) != 3:
    sys.exit("usage: causes.py <callgrind file> <divisor: the pages that were written>")

KINDS = [
    ("router: places, paths, links", r"P6routerP|P3webP6router|own_2dpath|encodeURIComponent|P3netP3url|stringP5split|stringM5split|array__join|P6searchN|stringM8includes|stringM7indexOf|byte__scan|needle__scan|stringM5slice|byte__slice|stringM10startsWith|T_5b_5dM8includes|text__parts|well__formed"),
    ("the data for the page's script", r"json|P4wireP|JSON"),
    ("a model worked into its tag", r"ServerOutM6finish|ServerOutM4take|ServerOutM6unseal|ServerOutM4seal|withModel|withChosen|withLines|utf8Substring|standsAt|byteOf|P9positionsN|utf8__text|P5bytesP"),
    ("attributes", r"ServerOutM9attribute|jsxWriteAttr|P10attributesN|ServerOutM7refused|P5styleN"),
    ("escaping: is a text plain, and its marks", r"kindOf|ServerOutM4text|escape|ServerOutM6marked"),
    ("a child looked at, elements as values", r"ServerOutM5child|jsxWriteChild|WrittenTag|jsx_2druntimeN|Written"),
    ("a component's call: closure, context, slots, signal, inject", r"N9componentN|_Gthunk_env|signalOf|P5cellsN|slotsOnce|P5slotsN|_Gmodule_state|injectOf|P6injectN|P5givenN|ServerOutM3run|ServerOutM9component"),
    ("counts: drops and shares", r"_Gdrop|_Genv_drop|_Gdyndrop|_Gobjdrop|_Gshare|strDrop|strClone|_Genv_clone|buffer__count"),
    ("memory: malloc and free", r"^_?mi_|velt\.heap|P6cyclesN|cycles__"),
    ("text appended", r"strAppend|memcpy|strPushText|P6appendN|strbufNew|strbufAdopt|strPushByte|finishBuilder|strConcat|P7builderN|copyText|P6crumbsN"),
    ("numbers as text", r"pushI64|i64Text|appendNumber|frem|P6numberP"),
    ("the page's own functions (with what was inlined into them)", r"^_V5pagesN|^_V4shopN|^_V4mainN|by_2dhand|shop_2dhand|shop_2ddata"),
    ("the request: promises, headers, abort", r"promise|P3netP4http|P4taskP|sched|P6renderN|P6settleN|P4headN|ServerOutM11constructor|P4lateN"),
]
names = {}; fn = None; own = {}; skip = False
for l in open(sys.argv[1]):
    m = re.match(r"(c?)fn=\((\d+)\)(?: (.*))?$", l)
    if m:
        if m[3]: names[m[2]] = m[3].strip()
        if not m[1]: fn = m[2]
        continue
    if l.startswith("calls="):
        skip = True; continue
    m = re.match(r"[+\-*\d]\S* (\d+)$", l)
    if m:
        if skip: skip = False
        else: own[fn] = own.get(fn, 0) + int(m[1])
unit = float(sys.argv[2]); sums = {}
for i, v in own.items():
    kind = next((k for k, p in KINDS if re.search(p, names[i])), "the rest")
    sums[kind] = sums.get(kind, 0) + v
for k in [k for k, _ in KINDS] + ["the rest"]:
    print(f"{sums.get(k, 0) / unit:10.0f}\t{k}")
print(f"{sum(own.values()) / unit:10.0f}\tall")
