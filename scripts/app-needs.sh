#!/usr/bin/env bash
# scripts/app-needs.sh: a window's app has no code of components that it doesn't use. Looks into apps/hello as the compiler has it, before LLVM (10 seconds).
#
# Two ways of writing bring such code, wherever they stand in velvet/core, also where nothing calls them: `{ ...x }` of an `any`, and a field set by its
# name on an `any`, `x.model = …`. Velt then keeps code for every type in the program that the `any` could be. What to do instead: go through
# `Object.keys`, as `propsOf` in packages/core/src/component.velt does.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
mkdir -p target/common; out=target/common/hello.vir
# (One of an earlier run would be looked at in place of this one's.)
rm -f "$out"
scripts/limit.pl "${LIMIT:-120}" velt build --emit=vir apps/hello/src/main.velt -o "$out" > "$out.log" 2>&1 || { grep -a -m5 -A3 "error" "$out.log"; exit 1; }
[ -s "$out" ] || mv "$out.log" "$out"
# (A full disk cuts it off, and says nothing.)
grep -q "^fn#" "$out" && [ "$(tail -n 1 "$out")" = "}" ] || { echo "app-needs: $out isn't whole"; exit 2; }
# What an `any` can be has a function `_Ganyget_<its type>`. No toasts are in hello, and of what opens (dialogs, menus, popovers, tooltips) one type: that
# was so before there was a core.
types() { grep -aoE "^fn#[0-9]+ [a-z ]*_Ganyget_[^ (]*$1[^ (]*" "$out" | sed 's/.*_Ganyget_[0-9]*//; s/_[0-9a-f][0-9a-f]/ /g' | cut -c1-90 | sort -u; }
if grep -q "^fn#.*anyConstructor" "$out"; then
  echo "apps/hello has a list of every class there is: something asks an \`any\` for its \`constructor\`"; exit 1
fi
toasts=$(types toasts); opens=$(types defaultOpen)
if [ -z "$toasts" ] && [ "$(grep -c . <<< "$opens")" -le 1 ]; then echo "apps/hello has no code of components it doesn't use"; rm "$out"; exit; fi
echo "apps/hello has code for types of components that it doesn't use (the head of scripts/app-needs.sh says why that may be):"; echo "$toasts"; echo "$opens"; exit 1
