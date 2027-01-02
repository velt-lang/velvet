#!/usr/bin/env bash
# scripts/framework-toolchain.sh [--full] [--linker] [--again]: builds the Velt that the framework's packages need, from its public source, and links it under a name
# of its own, `velvet-` and the commit's first four letters. The one called `velvet` stays as it is. When the right one is there it does nothing. scripts/env.sh takes it
# from then on, on a branch that has this file; $VELVET_TOOLCHAIN names another.
# It may run in the background while one works: it is built with the least priority, and nothing changes before it is ready.
# --full: the compiler as Velt's releases have it; it checks and builds a little faster and takes longer to make. (The runtime, which goes into every program, is
# always as in a release, so what is measured with it counts.) --again: builds it though it is there.
# --linker: with Velt's own linker, as its releases have it: `velt pack` takes no other. That is LLVM's, built once for its version and kept in
# ~/.cache/velt: half an hour more, cmake and 6 GB more of room. A compiler that is there without it is built again.
# Velt's own packages of that commit (its packages/, and nothing else of its source) are kept in the compiler's folder: velt/net/http/server is in no registry
# before Velt 0.7.0. scripts/env.sh names them. Where the compiler is there without them, only they are fetched.
# Needs: Linux or macOS, rustup, clang 16 or newer, git, 6 GB of room. $VELVET_BUILT: the folder where it is built and stays (~/.cache/velvet/toolchains).
set -euo pipefail
commit=42d93977c23872f90067e469f7f7a9f1264483be # another one: here, and where scripts/velt-rev.pl says
source_of=https://github.com/velt-lang/velt
name=velvet-${commit:0:4}
root=$(cd "$(dirname "$0")/.." && pwd)
full='' again='' linker=''
for a in "$@"; do case $a in --full) full=1 ;; --linker) linker=1 ;; --again) again=1 ;; *) echo "framework-toolchain: what is $a?" >&2; exit 2 ;; esac; done
say() { echo "framework-toolchain: $*"; }
stop() { say "$*" >&2; exit 1; }
begun=$SECONDS
part=$SECONDS
# <what>: says how long it took.
done_with() { say "$1: $((SECONDS - part)) s"; part=$SECONDS; }
version() { VELT_TOOLCHAIN=$name velt --version 2> /dev/null || true; }
# (It says as many digits of it as git thinks fit, which are fewer in a small clone.)
right() { local says; says=$(version | sed -n 's/.*(\([0-9a-f]\{7,\}\) .*/\1/p'); [ -n "$says" ] && [[ $commit == "$says"* ]]; }

built=${VELVET_BUILT:-$HOME/.cache/velvet/toolchains}
mkdir -p "$built"
# The folder that the name leads to, wherever it was built; nothing: there is none.
# (On Windows Velt's folder is among the programs' data, as scripts/env.sh says: there a finished compiler is linked by hand, and only the packages are fetched here.)
links=${VELT_HOME:-$HOME/.velt}/links
[ -n "${VELT_HOME:-}" ] || [ -z "${LOCALAPPDATA:-}" ] || ! command -v cygpath > /dev/null || links=$(cygpath -m "$LOCALAPPDATA")/velt/links
linked() { { cat "$links/$name" 2> /dev/null || true; } | tr '\\' /; }
# Velt's packages/ of the commit into the compiler's folder $1, out of a clone that has nothing else. They are taken out beside their place and put there
# whole: what was begun and not ended is never taken for them.
fetch_packages() {
  local at=$built/$name.packages part=$1/packages.part
  rm -rf "$at" "$part"; git init -q "$at"; mkdir "$part"
  git -C "$at" fetch -q --depth 1 "$source_of" "$commit" || { rm -rf "$at" "$part"; stop "Velt's source at ${commit:0:10} can't be fetched from $source_of"; }
  git -C "$at" archive FETCH_HEAD packages | tar -x -C "$part" || { rm -rf "$at" "$part"; stop "Velt's packages couldn't be taken out into $1"; }
  [ -d "$part/packages/http-server" ] || { rm -rf "$at" "$part"; stop "Velt at ${commit:0:10} has no packages/http-server"; }
  rm -rf "${1:?}/packages"
  mv "$part/packages" "$1/packages"
  rm -rf "$at" "$part"
}
if [ -n "$linker" ] && [ ! -e "$(linked)/lib/velt/lld" ]; then again=1; fi
if [ -z "$again" ] && command -v velt > /dev/null && right; then
  say "$name is there: $(version)"
  where=$(linked)
  if [ -n "$where" ] && [ ! -d "$where/packages/http-server" ]; then
    command -v git > /dev/null || stop "there is no git, which fetches Velt's packages"
    fetch_packages "$where"; say "Velt's packages of that commit are beside it now"
  fi
  exit 0
fi
for tool in git cargo rustup clang ${linker:+cmake}; do command -v $tool > /dev/null || stop "there is no $tool (README.md, \"Velt\", says what building it takes)"; done
room=$(df -Pk "$built" | awk 'NR == 2 { print int($4 / 1048576) }')
needs=6; [ -z "$linker" ] || needs=12
[ "$room" -ge $needs ] || stop "only $room GB of room in $built, and it takes $needs"
# (One at a time: whoever comes second waits for nothing and says so.)
work=$built/$name.work
mkdir "$work" 2> /dev/null || stop "$work is there: another one is building, or one was stopped; in that case delete it"
trap 'rm -rf "$work"' EXIT
log=$built/$name.log; : > "$log"
# <command …>: its output is kept, and its end shown when it fails.
quiet() { nice -n 19 "$@" >> "$log" 2>&1 || { tail -n 30 "$log" >&2; stop "that failed: $*; the whole output is in $log"; }; }

say "building Velt ${commit:0:10} as $name, in $work"
velt=$work/velt
quiet git init -q "$velt"
cd "$velt"
quiet git remote add origin "$source_of"
quiet git fetch -q --depth 1 origin "$commit"
quiet git checkout -q --detach FETCH_HEAD
[ "$(git rev-parse HEAD)" = "$commit" ] || stop "the source isn't at $commit"
done_with "its source"
quiet cargo fetch
done_with "Rust and what it needs"
quiet cargo build --release -p velt_support
quiet cargo build --release -p velt_support --target wasm32-unknown-unknown
done_with "the runtime"
if [ -n "$full" ]; then
  quiet cargo build --release -p veltc
else
  # Without the work across all of its parts at the end, and each part in many pieces side by side.
  quiet env CARGO_TARGET_DIR="$velt/target/quick" CARGO_PROFILE_RELEASE_LTO=off CARGO_PROFILE_RELEASE_CODEGEN_UNITS=16 cargo build --release -p veltc
  cp target/quick/release/velt target/release/velt
fi
done_with "the compiler"
if [ -n "$linker" ]; then
  quiet cargo build --release -p velt_link --bin velt-kit
  # (Velt's script lays this one's runtime beside the linker too, where it is built.)
  if [ "$(uname -sm)" = "Linux x86_64" ]; then
    quiet rustup target add wasm32-wasip1
    quiet cargo build --release -p velt_support --target wasm32-wasip1
  fi
  quiet env LLD_WORK="$work/lld" scripts/package.sh --skip-build --no-musl --no-archive
else
  quiet scripts/package.sh --skip-build --no-bundled-linker --no-archive
fi
done_with "its programs and std"

rm -rf "${built:?}/$name"
mv dist/velt-*-*/ "$built/$name"
# (Whole or not at all, as above.)
cp -R packages "$built/$name/packages.part"
mv "$built/$name/packages.part" "$built/$name/packages"
cd "$root"
if ! command -v velt > /dev/null; then
  mkdir -p "$HOME/.velt/bin"; cp "$built/$name/bin/velt-launcher" "$HOME/.velt/bin/velt"
  export PATH="$HOME/.velt/bin:$PATH"
  say "there was no velt: it is in ~/.velt/bin now, which has to be in \$PATH"
fi
quiet velt toolchain link "$name" "$built/$name"
right || stop "\`velt --version\` says \"$(version)\", not ${commit:0:10}"
say "$(version)"
# What only this one can: JSX that is written straight to an \`Out\`.
export VELVET_TOOLCHAIN=$name
quiet bash -c 'source scripts/env.sh && velt install && cd packages/web-ssr && velt test'
tests=$(grep '^test result' "$log" | tail -n 1)
[[ $tests == "test result: ok"* ]] || stop "the tests of packages/web-ssr: ${tests:-none ran}"
done_with "packages/web-ssr, ${tests#test result: }"
say "$name is ready after $((SECONDS - begun)) s; scripts/env.sh takes it from now on"
