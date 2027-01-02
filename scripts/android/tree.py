# scripts/android/tree.py <folder>: makes of a copy of this repository one that a coming Velt builds for Android as it is today (app.sh calls it). Our C
# isn't Velt's to build there, as library.sh links it: so package.velt says that the system has it. The app's turns are a phone's, and the
# numbers that Velt reads from C's headers elsewhere stand in the text. Nothing of it is for the repository itself: it takes only a folder that stage.sh made.
import glob, os, re, shutil, subprocess, sys

made = os.path.join(os.path.dirname(os.path.realpath(sys.argv[1])), "made-by")
if not os.path.isfile(made) or open(made).read().strip() != "scripts/android/stage.sh":
    sys.exit(f"tree.py: {sys.argv[1]} is no copy that stage.sh made: it stays as it is")
root = sys.argv[1] + "/packages/"
# What this Velt does by itself already, of "numbers", "c" and "crate": then it isn't done here ($VELT_DOES, words with a space between).
does = os.environ.get("VELT_DOES", "").split()

# Our C for Android, where Velt builds it.
COMMON = "app window input ghost test pads wishes ime edit clipboard choose heard heard_text heard_table life"
ANDROID = {
    "files": (["native/posix/file.c", "native/android/packed.c"], []),
    "media": (["native/linux/decode.c"], []),
    "sound": (["native/android/device.c", "native/linux/thread.c", "native/linux/file.c"], ["aaudio", "m"]),
    "gpu": (["native/android/vulkan.c", "native/phone/handle.c"], ["android", "mediandk", "dl", "m"]),
    "text": ([f"native/linux/{n}.c" for n in ("faces", "shape", "raster", "colour", "marks")] + ["native/android/fonts.c", "native/android/libs.c"], ["android", "dl", "m"]),
    "platform": (
        [f"native/common/{n}.c" for n in COMMON.split()] + ["native/phone/host.c", "native/phone/library.c", "native/phone/reader.c", "native/linux/file.c"]
        + ["native/android/host.c", "native/android/system.c", "native/android/heard.c", "native/android/sound.c"],
        ["android", "log", "m"],
    ),
}


def cut(text, key, opens, closes):
    """Without each `key: [...]` or `key: {...}`."""
    while m := re.search(r"\n\s*" + key + r"\s*" + re.escape(opens), text):
        i, deep = m.end(), 1
        while deep:
            deep += (text[i] == opens) - (text[i] == closes)
            i += 1
        text = text[: m.start()] + text[i + (text[i] == ",") :]
    return text


# The turns of an app on a phone, which only a coming Velt reads.
os.makedirs(root + "platform/src/phone", exist_ok=True)
shutil.copyfile(os.path.join(os.path.dirname(os.path.abspath(__file__)), "hosting.velt"), root + "platform/src/phone/hosting.velt")

for file in glob.glob(root + "*/package.velt"):
    text = open(file).read()
    if "native: {" not in text:
        continue
    # (A release's ready-made libraries are for who installs the package, never for a phone; and Velt refuses them without `targets`.)
    text = cut(text, "prebuilt:", "{", "}")
    name = file.split("/")[-2]
    if "c" in does and name in ANDROID:
        sources, links = ANDROID[name]
        entry = f"android: {{ sources: {sources}, links: {links} }},".replace("'", '"')
        text = text.replace("platforms: {", "platforms: {\n          " + entry, 1)
        if name == "text":
            text = text.replace(entry, entry.replace("sources:", 'includes: ["native/linux/include"], defines: { VTEXT_LIBS_OWN: "1" }, sources:'))
        if "crate" not in does:
            text = re.sub(r'crate: "[^"]*",', 'system: { default: "m" },', text)
        text = text.replace('default: "./src/hosting.velt"', 'default: "./src/phone/hosting.velt"')
        text = text.replace('default: "./src/assets-folder.velt"', 'default: "./src/android/assets-packed.velt"')
        open(file, "w").write(text)
        continue
    text = cut(cut(cut(cut(text, "platforms:", "{", "}"), "sources:", "[", "]"), "links:", "[", "]"), "targets:", "[", "]")
    text = re.sub(r'\n\s*crate: "[^"]*",', "", text)
    text = re.sub(r'(\n      \w+: \{)(?! headers: \["<)', r'\1 system: { default: "m" },', text)
    text = text.replace('default: "./src/hosting.velt"', 'default: "./src/phone/hosting.velt"')
    text = text.replace('default: "./src/assets-folder.velt"', 'default: "./src/android/assets-packed.velt"')
    open(file, "w").write(text)

headers = {"platform": "platform/native/vui.h", "sound": "sound/native/sound.h"}
known = re.compile(r"(export )?declare c(?:\([^)]*\))? const (\w+): (\w+);")
for name, header in ({} if "numbers" in does else headers).items():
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
