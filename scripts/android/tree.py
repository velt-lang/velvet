# scripts/android/tree.py <folder>: makes of a copy of this repository one that a coming Velt builds for Android as it is today (app.sh calls it). Our C
# isn't Velt's to build there, as library.sh links it: so package.velt says that the system has it. The app's turns are a phone's, and the
# numbers that Velt reads from C's headers elsewhere stand in the text. Nothing of it is for the repository itself.
import glob, re, subprocess, sys

root = sys.argv[1] + "/packages/"


def cut(text, key, opens, closes):
    """Without each `key: [...]` or `key: {...}`."""
    while m := re.search(r"\n\s*" + key + r"\s*" + re.escape(opens), text):
        i, deep = m.end(), 1
        while deep:
            deep += (text[i] == opens) - (text[i] == closes)
            i += 1
        text = text[: m.start()] + text[i + (text[i] == ",") :]
    return text


for file in glob.glob(root + "*/package.velt"):
    text = open(file).read()
    if "native: {" not in text:
        continue
    text = cut(cut(cut(cut(text, "platforms:", "{", "}"), "sources:", "[", "]"), "links:", "[", "]"), "targets:", "[", "]")
    text = re.sub(r'\n\s*crate: "[^"]*",', "", text)
    text = re.sub(r'(\n      \w+: \{)(?! headers: \["<)', r'\1 system: { default: "m" },', text)
    text = text.replace('default: "./src/hosting.velt"', 'default: "./src/phone/hosting.velt"')
    open(file, "w").write(text)

headers = {"platform": "platform/native/vui.h", "sound": "sound/native/sound.h"}
known = re.compile(r"(export )?declare c(?:\([^)]*\))? const (\w+): (\w+);")
for name, header in headers.items():
    file = f"{root}{name}/src/native.velt"
    text = open(file).read()
    asks = "".join(f'printf("{n} %lld\\n", (long long){n});' for _, n, _ in known.findall(text))
    program = f'#include <stdio.h>\n#include "{root}{header}"\nint main(void) {{ {asks} }}'
    at = sys.argv[1] + "/numbers"
    subprocess.run(["cc", "-w", "-x", "c", "-", "-o", at], input=program, text=True, check=True)
    numbers = dict(line.split() for line in subprocess.run([at], capture_output=True, text=True, check=True).stdout.splitlines())
    open(file, "w").write(known.sub(lambda m: f"{m[1] or ''}const {m[2]}: {m[3]} = {numbers[m[2]]};", text))

open(sys.argv[1] + "/apps/package.local.velt", "w").write(
    'import type { LocalPackage } from "velt/package";\n\nexport const local: LocalPackage = {\n'
    '  dependencies: { "velvet/native": { path: "../packages/native" } },\n};\n'
)
