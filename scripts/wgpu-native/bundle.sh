#!/usr/bin/env bash
# scripts/wgpu-native/bundle.sh: velvet-gpu's C libraries for others to install (`velt native build`), with no path of this machine in
# them: cargo writes the folder of its downloads and of the crate into a library, for the messages of a panic.
#   source scripts/env.sh; scripts/wgpu-native/bundle.sh [what velt native build takes]
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
cargo=${CARGO_HOME:-$HOME/.cargo} rust=$(rustc --print sysroot)
case "$(uname -s)" in MINGW*|MSYS*) root=$(cygpath -m "$root") cargo=$(cygpath -m "$cargo") rust=$(cygpath -m "$rust") ;; esac
s=$'\x1f'
unset RUSTFLAGS
export CARGO_ENCODED_RUSTFLAGS="--remap-path-prefix=$cargo=/cargo${s}--remap-path-prefix=$rust=/rust${s}--remap-path-prefix=$root=/build"
cd "$root/packages/gpu"
velt native build "$@"
if grep -rlaF -e "$cargo" -e "$root" -e "$HOME/" target/velt-native/*/shared target/velt-native/*/static; then
  echo "bundle.sh: these hold a path of this machine" >&2; exit 1
fi
