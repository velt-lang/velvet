#!/usr/bin/env bash
# scripts/package/appimage.sh <archive .tar.gz>: the same app as an AppImage, one file that needs no installing, beside its archive.
# Made of the packed archive and of nothing else, so that what the packer refused is in no AppImage. Without mksquashfs there is
# none, and it says so.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
source "$here/common.sh"
archive=$1
made=${archive%.tar.gz}
if ! command -v mksquashfs > /dev/null; then
  echo "package: no AppImage: this machine has no mksquashfs (squashfs-tools)"; exit
fi

# Its start program is https://github.com/AppImage/type2-runtime's (MIT, with parts under other licences, which it names).
tag=20251108 sum=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d
start=$(dirname "$archive")/appimage-runtime-$tag
if [ ! -f "$start" ]; then
  curl -fsSL "https://github.com/AppImage/type2-runtime/releases/download/$tag/runtime-x86_64" > "$start.new"
  mv "$start.new" "$start"
fi
echo "$sum  $start" | sha256sum -c - > /dev/null

work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
tar -xzf "$archive" -C "$work"
image=$work/$(basename "$made")
entry=$(echo "$image"/share/*.desktop)
name=$(basename "$entry" .desktop)
rm "$image/install.sh"
{ part "AppImage's start program, https://github.com/AppImage/type2-runtime"; cat "$here/licences/appimage.txt"; } >> "$image/share/LICENCES.txt"
cp "$entry" "$image/share/$name.png" "$image/"
ln -s "$name.png" "$image/.DirIcon"
# A script and no link: the program goes by its own name (see the .desktop file).
printf '#!/bin/sh\nexec "${0%%/*}/bin/%s" "$@"\n' "$name" > "$image/AppRun"
chmod 755 "$image/AppRun"
mksquashfs "$image" "$work/squashfs" -all-root -noappend -comp zstd -quiet -no-progress
# (Whole or not at all, as the archive is.)
cat "$start" "$work/squashfs" > "$made.AppImage.new"
chmod 755 "$made.AppImage.new"
mv "$made.AppImage.new" "$made.AppImage"
