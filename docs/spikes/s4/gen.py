#!/usr/bin/env python3
"""gen.py <dir> <components>: an app of that many TSX components in files of 10, about 24 lines each."""
import os, sys
d, n = sys.argv[1], int(sys.argv[2])
os.makedirs(d + "/src", exist_ok=True)
open(d + "/package.velt", "w").write('''import type { Package } from "velt/package";

export const pkg: Package = {
  name: "%s",
  version: "0.1.0",
  jsx: { importSource: "veltui" },
  allowNative: ["veltui-gpu", "veltui-platform", "veltui-text"],
  dependencies: { veltui: "workspace" },
};
''' % os.path.basename(d))
part = '''export type P%(i)d = { start: i64; title: string; onPick?: (n: i64) => void };

export const C%(i)d = component<P%(i)d>(({ props }) => {
  const count = signal(props.start + %(i)d);
  const open = signal(false);
  const twice = computed(() => count.value * 2 + %(i)d);
  const items = signal<i64[]>([1, 2, %(i)d]);
  const pick = (n: i64) => {
    count.value += n;
    props.onPick?.(count.value);
  };
  return (
    <view style={() => ({ padding: 4.0, gap: 2.0, background: open.value ? DARK.raised : DARK.surface })}>
      <text style={{ fontSize: 16.0 }}>{props.title}: {() => count.value} / {() => twice.value}</text>
      <view role="button" onPress={() => { open.value = !open.value; pick(%(i)d); }}>
        <text>Open %(i)d</text>
      </view>
      <Show when={() => open.value}>
        {() => <For each={() => items.value} by={(x) => x}>{(x) => <text>item {x}</text>}</For>}
      </Show>
    </view>
  );
});
'''
files = [range(i, min(i + 10, n)) for i in range(0, n, 10)]
for f, r in enumerate(files):
    page = f"\nexport const Page{f} = component<{{}}>((_) => (\n  <view>\n"
    page += "".join(f'    <C{i} start={{1}} title="c{i}" />\n' for i in r) + "  </view>\n));\n"
    open(f"{d}/src/part{f}.velt", "w").write(
        'import { component, computed, DARK, For, Show, signal } from "veltui";\n\n'
        + "\n".join(part % {"i": i} for i in r) + page)
main = 'import { run } from "veltui";\n'
main += "".join(f'import {{ Page{f} }} from "./part{f}";\n' for f in range(len(files)))
main += '\nasync function main() {\n  await run({ title: "s4" }, () => (\n    <view>\n'
main += "".join(f"      <Page{f} />\n" for f in range(len(files)))
main += '    </view>\n  ));\n}\n'
open(d + "/src/main.velt", "w").write(main)
