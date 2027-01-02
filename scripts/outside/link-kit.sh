#!/usr/bin/env bash
# scripts/outside/link-kit.sh <new folder>: a copy of the pinned compiler that can also link for older Linux systems, as a release of Velt can and
# as packing asks for. scripts/framework-toolchain.sh makes the compiler without that (a program here is linked by the system's linker), so the kit is
# built from the same source. It fetches Velt's source, and the copy stays and is known to velt by
# a name of its own, which is said at the end: VELVET_TOOLCHAIN=<it> takes it for one command. To be rid of it: `velt toolchain remove <name>`, and delete the folder.
# Linux only. Needs what framework-toolchain.sh needs, and Rust's own rust-lld, which stands in for Velt's linker.
set -euo pipefail
top=${1:?link-kit: which new folder?}
root=$(cd "$(dirname "$0")/../.." && pwd)
commit=$(sed -n 's/^commit=\([0-9a-f]*\).*/\1/p' "$root/scripts/framework-toolchain.sh")
name=velvet-${commit:0:4}
from=$(cat "${VELT_HOME:-$HOME/.velt}/links/$name" 2> /dev/null) || { echo "link-kit: there is no $name (scripts/framework-toolchain.sh)" >&2; exit 2; }
[ ! -e "$top" ] || { echo "link-kit: $top is there already" >&2; exit 2; }
mkdir -p "$top"; top=$(cd "$top" && pwd)
target=$(uname -m)-unknown-linux-gnu
git init -q "$top/source"
git -C "$top/source" fetch -q --depth 1 https://github.com/velt-lang/velt "$commit"
git -C "$top/source" checkout -q --detach FETCH_HEAD
cp -R "$from" "$top/velt"
(
  cd "$top/source"
  cargo build -q --release -p velt_link --bin velt-kit
  target/release/velt-kit build --target "$target" --lld "$(find "$(rustc --print sysroot)" -name rust-lld | head -n 1)" --out "$top/velt/lib/targets/$target"
)
velt toolchain link "$name-kit" "$top/velt"
echo "link-kit: VELVET_TOOLCHAIN=$name-kit takes it"
