#!/bin/sh
# Puts @TITLE@ among your programs, for you alone; ./install.sh --remove takes it out again. Your settings stay.
# To only try it: bin/@NAME@ runs from here too.
set -eu
from=$(cd "$(dirname "$0")" && pwd)
to=$HOME/.local/opt/@NAME@
entry=${XDG_DATA_HOME:-$HOME/.local/share}/applications/@NAME@.desktop
if [ "${1:-}" = --remove ]; then
  rm -f "$entry" "$to/bin/@NAME@" "$to/lib/libwgpu_native.so" "$to/share/@NAME@.png" "$to/share/LICENCES.txt"
  rmdir "$to/bin" "$to/lib" "$to/share" "$to"
  echo "@TITLE@ is gone."
  exit
fi
# A .desktop file has rules of its own for these in a path.
case "$to" in *[\"\`\$\\%]*) echo "install.sh: can't write $to into a .desktop file" >&2; exit 1 ;; esac
mkdir -p "$to/bin" "$to/lib" "$to/share" "${entry%/*}"
install -m 755 "$from/bin/@NAME@" "$to/bin/"
install -m 755 "$from/lib/libwgpu_native.so" "$to/lib/"
install -m 644 "$from/share/@NAME@.png" "$from/share/LICENCES.txt" "$to/share/"
sed "s|^Exec=@NAME@|Exec=\"$to/bin/@NAME@\"|; s|^Icon=.*|Icon=$to/share/@NAME@.png|" "$from/share/@NAME@.desktop" > "$entry.new"
mv "$entry.new" "$entry"
echo "@TITLE@ is among your programs now."
