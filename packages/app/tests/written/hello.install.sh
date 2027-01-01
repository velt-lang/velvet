#!/bin/sh
# Puts Hello There among your programs, for you alone; ./install.sh --remove takes it out again. Your settings stay.
# To only try it: bin/hello runs from here too.
set -eu
from=$(cd "$(dirname "$0")" && pwd)
to=$HOME/.local/opt/hello
entry=${XDG_DATA_HOME:-$HOME/.local/share}/applications/hello.desktop
if [ "${1:-}" = --remove ]; then
  rm -f "$entry" "$to/bin/hello" "$to/share/hello.png" "$to/share/LICENCES.txt" "$to/share/velvet-variant"
  rm -rf "$to/share/assets" "$to/share/package-assets"
  rmdir "$to/bin" "$to/share" "$to"
  printf '%s\n' "Hello There is gone."
  exit
fi
# A .desktop file has rules of its own for these in a path.
case "$to" in *[\"\`\$\\%]*) echo "install.sh: can't write $to into a .desktop file" >&2; exit 1 ;; esac
mkdir -p "$to/bin" "$to/share" "${entry%/*}"
install -m 755 "$from/bin/hello" "$to/bin/"
install -m 644 "$from/share/hello.png" "$from/share/LICENCES.txt" "$to/share/"
# Which copy of the app this is: the program reads it there.
install -m 644 "$from/share/velvet-variant" "$to/share/"
rm -rf "$to/share/assets" "$to/share/package-assets"
for files in assets package-assets; do
  if [ -d "$from/share/$files" ]; then cp -R "$from/share/$files" "$to/share/"; fi
done
sed "s|^Exec=hello|Exec=\"$to/bin/hello\"|; s|^Icon=.*|Icon=$to/share/hello.png|" "$from/share/hello.desktop" > "$entry.new"
mv "$entry.new" "$entry"
printf '%s\n' "Hello There is among your programs now."
