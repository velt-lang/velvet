#!/usr/bin/env bash
# What this machine's card gives of textures (probe.c): run.sh [how many textures [low]]; `low`: the card that
# takes less power, where there are two. Some seconds, no window. On Windows from Git Bash, which has no clang on its PATH: add the
# bin folder of LLVM first. It needs the library that scripts/fetch-native.sh fetches; VELVET_WGPU_LIB names another.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
case "$(uname -s)" in
  MINGW*|MSYS*) here=$(cygpath -m "$here") root=$(cygpath -m "$root") lib=wgpu_native.dll exe=probe.exe also= ;;
  Darwin) lib=libwgpu_native.dylib exe=probe also= ;;
  *) lib=libwgpu_native.so exe=probe also=-ldl ;;
esac
mkdir -p "$here/target"
clang -std=c11 -O2 -Wall -Wextra -D_CRT_SECURE_NO_WARNINGS -I "$root/packages/gpu/native/include" "$here/probe.c" -o "$here/target/$exe" $also
perl "$root/scripts/limit.pl" 300 "$here/target/$exe" "${VELVET_WGPU_LIB:-$root/third_party/bin/$lib}" "$@"
