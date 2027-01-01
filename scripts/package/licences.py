#!/usr/bin/env python3
"""Writes the texts that go along with every package: packages/gpu/LICENCE-wgpu-native.txt (it is a part
of that package, as the source is) and packages/app/src/tools/notices/velt.txt.

    scripts/package/licences.py <wgpu-native's source> <Velt's source>

Run once for each version that is pinned: of wgpu-native the tag that scripts/wgpu-native/source.sh names, of Velt the commit in
README.md. It takes cargo and the network. What is in each is read from its own Cargo.lock, for all systems together. A crate
without a text of its own is named with its licence.
"""
import collections
import json
import pathlib
import subprocess
import sys

SYSTEMS = ["x86_64-unknown-linux-gnu", "aarch64-apple-darwin", "x86_64-pc-windows-msvc"]
HERE = pathlib.Path(__file__).resolve().parent
OUT = {"wgpu-native": HERE.parents[1] / "packages/gpu/LICENCE-wgpu-native.txt", "velt": HERE.parents[1] / "packages/app/src/tools/notices/velt.txt"}


def inside(source, root):
    """The crates that a program holds with the crate `root`: not those that only build or test it."""
    found = {}
    for system in SYSTEMS:
        told = subprocess.run(
            ["cargo", "metadata", "--format-version", "1", "--locked", "--filter-platform", system],
            cwd=source, check=True, stdout=subprocess.PIPE).stdout
        meta = json.loads(told)
        nodes = {n["id"]: n for n in meta["resolve"]["nodes"]}
        crates = {p["id"]: p for p in meta["packages"]}
        todo = [i for i, p in crates.items() if p["name"] == root]
        seen = set()
        while todo:
            at = todo.pop()
            if at in seen:
                continue
            seen.add(at)
            if crates[at]["source"]:
                found[at] = crates[at]
            for d in nodes[at]["deps"]:
                if any(k["kind"] is None for k in d["dep_kinds"]):
                    todo.append(d["pkg"])
    return sorted(found.values(), key=lambda p: (p["name"], p["version"]))


def texts(folder):
    names = ("licen", "copying", "notice", "copyright")
    files = [f for f in sorted(folder.iterdir()) if f.is_file() and f.name.lower().startswith(names)]
    return ["\n".join(line.rstrip() for line in f.read_text("utf-8", "replace").strip().splitlines()) for f in files]


def write(name, head, own, crates):
    users = collections.OrderedDict()
    for text in own:
        users.setdefault(text, [name])
    lines = [head, ""]
    for p in crates:
        lines.append(f"  {p['name']} {p['version']}: {p['license']}")
        for text in texts(pathlib.Path(p["manifest_path"]).parent):
            users.setdefault(text, []).append(f"{p['name']} {p['version']}")
    for text, of in users.items():
        lines += ["", "-" * 80, "Of " + ", ".join(of) + ":", "", text]
    OUT[name].write_text("\n".join(lines) + "\n", "utf-8")
    bare = [p["name"] for p in crates if not texts(pathlib.Path(p["manifest_path"]).parent)]
    print(f"{OUT[name].name}: {len(crates)} crates, {len(users)} texts; without one: {', '.join(bare) or 'none'}")


def main():
    wgpu, velt = (pathlib.Path(a) for a in sys.argv[1:3])
    tag = subprocess.run(["git", "describe", "--tags", "--exact-match"], cwd=wgpu, check=True, stdout=subprocess.PIPE, text=True)
    # (scripts/package/common.sh and a test of packages/app hold the version against that of the source.)
    version = tag.stdout.strip()
    write("wgpu-native", f"wgpu-native {version}, https://github.com/gfx-rs/wgpu-native: MIT or Apache 2.0.\n"
          f"Not as its makers released it: built for Velvet from their source of {version} with one later change of their own,\n"
          "https://github.com/gfx-rs/wgpu-native/pull/619, by which a program can ask for small blocks of memory.\n\n"
          "It holds these crates:",
          texts(wgpu), inside(wgpu, "wgpu-native"))
    runtime = inside(velt, "velt_support")
    write("velt", "Velt's runtime and standard library, https://github.com/velt-lang/velt: MIT or Apache 2.0. They hold these crates:",
          texts(velt), runtime)


main()
