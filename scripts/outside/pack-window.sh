#!/usr/bin/env bash
# Called by start.sh for the last step of docs/window.md: pack-window.sh <checkout> <the trial's folder> <step>. The installed app, which has Velvet from the
# trial's registry alone, is packed for Linux, unpacked elsewhere, and looked at.
# (`velt pack` needs a coming Velt. Until then the packer is built from its file, as it was installed, and told.mjs says what Velt would.)
set -euo pipefail
root=$1 top=$2 n=$3
cd "$top/step$n"
said=$top/said/$n-pack.txt
fail() { echo "FAIL start: $1 ($said)" >&2; tail -n 20 "$said" >&2; exit 1; }
packer=$(find "$VELT_HOME" -path '*/src/tools/pack.velt' | head -n 1)
[ -n "$packer" ] || { : > "$said"; fail "velvet/app was installed without its packer"; }
"$root/scripts/limit.pl" "${LIMIT:-900}" velt build "$packer" -o "$top/pack$n" > "$said" 2>&1 || fail "the packer isn't built"
node "$root/scripts/outside/told.mjs" "$PWD" "$top/told$n.json"
VELT_TOOL_INFO="$top/told$n.json" "$root/scripts/limit.pl" "${LIMIT:-1800}" "$top/pack$n" linux > "$said" 2>&1 || {
  ! grep -q "no link kit for" "$said" || echo "pack-window: this Velt can't link for other Linux systems; scripts/outside/link-kit.sh makes one that can" >&2
  fail "the app isn't packed"
}
archive=$(sed -n 's/^Made //p' "$said")
[ -f "$archive" ] || fail "the packer named no archive"
mkdir "$top/unpacked"; tar -xzf "$archive" -C "$top/unpacked"
(cd "$top/unpacked" && find . -type f | LC_ALL=C sort) >> "$said"
program=$(find "$top/unpacked" -type f -perm -u+x -name '*books*' | head -n 1)
[ -n "$program" ] || fail "no program in $archive"
if ldd "$program" | grep "not found" >> "$said"; then fail "the program asks for a library that isn't here"; fi
# It starts, and draws its window: on a screen in memory, where there is one. (Its server is one that isn't there, whatever $BOOKS says here.)
if command -v xvfb-run > /dev/null; then
  mkdir "$top/screen"
  (cd "$top/unpacked" && env -u WAYLAND_DISPLAY BOOKS=http://127.0.0.1:9 "$root/scripts/limit.pl" 120 xvfb-run -a -s "-screen 0 800x900x24 -fbdir $top/screen" \
    bash "$root/scripts/outside/shown.sh" "$program" "$top/screen") >> "$said" 2>&1 || fail "the unpacked program shows no window"
  echo "ok   start: $n-pack.txt: the unpacked program shows its window"
else
  echo "note start: $n-pack.txt: packed and unpacked, but not started: there is no xvfb-run here"
fi
echo "ok   start: $n-pack.txt: ${archive##*/}"
