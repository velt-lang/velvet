#!/usr/bin/env bash
# scripts/sound-web.sh [--check]: makes packages/sound/src/web/mixer.mjs, the mixer for a browser, of the C that all systems have and of
# packages/sound/native/web: a WebAssembly module of its own, as the browser's audio thread can't run the app's. It stands there as text, in the repository:
# who builds an app needs no clang. `--check` (scripts/check.sh): whether it was made of the C as it is now; that takes no clang either.
# It takes clang 18 with its wasm-ld ($CLANG): the same version makes the same bytes.
set -euo pipefail
cd "$(dirname "$0")/../packages/sound"
out=src/web/mixer.mjs
sources=(native/mix.c native/control.c native/lower.c native/common/bytes.c native/common/file.c native/web/web.c native/web/library.c)
flags=(--target=wasm32 -O2 -std=c11 -ffreestanding -fno-math-errno -fvisibility=hidden -mbulk-memory -nostdlib -Inative/web/include)
sum() {
  { printf '%s\n' "${flags[@]}"; for f in "${sources[@]}" native/*.h native/web/include/*.h native/common/dr_libs/*.h ../../scripts/sound-web.sh; do tr -d '\r' < "$f"; done; } | perl -MDigest::SHA=sha256_hex -0777 -ne 'print sha256_hex($_)'
}
now=$(sum)
if [ "${1:-}" = --check ]; then
  grep -qF "// Made of: $now" "$out" || { echo "sound-web: $out isn't made of the C as it is now: run scripts/sound-web.sh (clang 18)"; exit 1; }
  exit 0
fi
clang=${CLANG:-clang-18}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
exports=$(sed -n 's/^[a-z].*[ *]\(vsnd_[a-z_0-9]*\)(.*/\1/p' native/sound.h native/web/web.c | sort -u | grep -v '^vsnd_\(output_\|os_\|yield\|bytes_open\|file_open\)')
args=(); for e in $exports malloc free; do args+=("-Wl,--export-if-defined=$e"); done
"$clang" "${flags[@]}" -Wall -Wextra -Wno-unused-function "${sources[@]}" -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 "${args[@]}" -o "$tmp/mixer.wasm"
{
  echo "// sound, in a browser: the mixer as a WebAssembly module, for sound.mjs. Written by scripts/sound-web.sh, which says what it is made of: change nothing here."
  echo "// Made of: $now"
  echo "const CODE = \"$(base64 < "$tmp/mixer.wasm" | tr -d '\n')\";"
  cat <<'JS'

export default function mixer(host) {
  host.mixerCode = () => Uint8Array.from(atob(CODE), (c) => c.charCodeAt(0));
  const imports = {
    mixer_size: () => CODE.length,
  };
  return imports;
}
JS
} > "$out"
echo "sound-web: $(wc -c < "$tmp/mixer.wasm" | tr -d ' ') bytes, $(gzip -9c "$tmp/mixer.wasm" | wc -c | tr -d ' ') with gzip"
