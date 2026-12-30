#!/usr/bin/env bash
# scripts/package/try-windows.sh <archive .zip>: in Git Bash, whether a package runs: unpacked elsewhere and started from another
# folder, on a desktop that nobody sees, it shows a picture and no console window, and says its name, version and icon. Then
# the same without each of its files: each time something must be missed. It proves less than try-linux.sh does: this machine
# isn't a clean one.
set -euo pipefail
[ $# = 1 ] && [ -f "$1" ] || { echo "usage: scripts/package/try-windows.sh <archive .zip>" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd) archive=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir "$work/unpacked" "$work/somewhere"
zig=$(ls "${VELT_HOME:-$HOME/.velt}"/cache/zig/*/zig-*/zig.exe | tail -n 1)
"$zig" cc -o "$work/try.exe" "$here/try-windows.c" -target x86_64-windows-gnu -municode -std=gnu11 -luser32 -lgdi32
"$SYSTEMROOT/System32/tar.exe" -x -f "$(cygpath -w "$archive")" -C "$(cygpath -w "$work/unpacked")"
folder=$work/unpacked/$(basename "$archive" .zip)
program=$(cd "$folder" && ls ./*.exe) program=${program#./}
version=$(basename "$archive" .zip); version=${version%-windows-x64}; version=${version##*-}

whole() {
  local says of
  "$work/try.exe" "$(cygpath -w "$folder/$program")" "$(cygpath -w "$work/somewhere")" || return 1
  says=$(perl "$here/pe.pl" tell "$folder/$program")
  for of in windowed "icon 256x256" "icon 16x16" "ProductName: ${program%.exe}" "ProductVersion: $version"; do
    grep -qxF "$of" <<< "$says" || { echo "it doesn't say: $of"; return 1; }
  done
  for of in Velvet Velt wgpu-native; do grep -qx "$of" "$folder/LICENCES.txt" || { echo "no licence of $of"; return 1; }; done
}
bad=0
echo "$(basename "$archive"):"
# (It is found here if this machine has it, so that the program runs tells nothing about another one.)
for f in "$folder"/*.exe "$folder"/*.dll; do
  if [ -f "$f" ] && perl "$here/pe.pl" tell "$f" | grep -qx 'needs vcruntime140.dll'; then echo "NOTE $(basename "$f") needs vcruntime140.dll, which not every Windows has"; fi
done
if why=$(whole); then echo "ok   it runs: $why"; else echo "FAIL it runs: $why"; exit 1; fi
while read -r f; do
  mv "$folder/$f" "$work/away"
  if why=$(whole 2>&1); then echo "FAIL nothing misses $f"; bad=1; else echo "ok   without $f: $(tail -n 1 <<< "$why")"; fi
  mv "$work/away" "$folder/$f"
done < <(cd "$folder" && find . -type f | sort)
exit $bad
