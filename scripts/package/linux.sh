#!/usr/bin/env bash
# (internal) What scripts/package.sh makes on Linux of a built program: a folder that runs from anywhere, as .tar.gz, and the
# same as an AppImage where mksquashfs is installed.
#   bin/<name>  share/<name>.desktop, .png  share/LICENCES.txt  share/velvet-variant (which copy of the app it is)  install.sh
set -euo pipefail
here=$root/scripts/package
source "$here/common.sh"
folder=$title-$version-linux-x86_64 made=$out/$title-$version-linux-x86_64

# The oldest system it must run on is Ubuntu 22.04; what every desktop has beside glibc is opened at run time.
glibc=2.35
newest() { sort -V | tail -n 1; }
fits() {
  local asks strange
  asks=$(objdump -T "$1" | grep -o 'GLIBC_[0-9.]*' | sed 's/GLIBC_//' | newest)
  [ "$(printf '%s\n' $glibc "$asks" | newest)" = $glibc ] || { echo "package: $1 needs glibc $asks, more than $glibc" >&2; exit 1; }
  strange=$(objdump -p "$1" | awk '$1 == "NEEDED" { print $2 }' | grep -vE '^(libc|libm|libdl|libpthread|librt|libutil|ld-linux-x86-64|libgcc_s)\.so\.[0-9]+$') || return 0
  echo "package: $1 needs libraries that a system may not have: $strange" >&2; exit 1
}
fits "$built"
names_no_folder "$built"

# An app with an app.config.velt has its .desktop file and the name of its variant from its plan ($written, packages/app): then
# nothing of them is made up here. What follows is for an app that still has an app.txt.
# Our words for what an app is and opens, as freedesktop.org has them. Not here: m4a, which nothing decodes on Linux yet.
[ -n "${written:-}" ] || case "$category" in
  music) categories="AudioVideo;Audio;Player;" ;;
  game) categories="Game;" ;;
  developer) categories="Development;" ;;
  utility) categories="Utility;" ;;
  *) echo "package: no such category: $category" >&2; exit 1 ;;
esac
types=
[ -n "${written:-}" ] || for kind in $opens; do
  case "$kind" in
    wav) types+="audio/x-wav;" ;;
    flac) types+="audio/flac;" ;;
    mp3) types+="audio/mpeg;" ;;
    m4a) ;;
    *) echo "package: no such kind of file: $kind" >&2; exit 1 ;;
  esac
done

if [ -e "$made" ]; then rm -r "$made"; fi
mkdir -p "$made/bin" "$made/share"
install -m 755 "$built" "$made/bin/$name"
assets "$made/share/assets"
install -m 644 "$source/apps/$app/icon.png" "$made/share/$name.png"
# Called as the program is: by that name a desktop finds it for a window. install.sh writes whole paths into its copy.
if [ -n "${written:-}" ]; then
  install -m 644 "$written/share/$name.desktop" "$written/share/velvet-variant" "$made/share/"
else {
  printf '%s\n' "[Desktop Entry]" "Type=Application" "Name=$title" "Comment=$about" "Exec=$name${types:+ %F}" "Icon=$name" \
    "Terminal=false" "Categories=$categories" "StartupWMClass=$name"
  if [ -n "$types" ]; then echo "MimeType=$types"; fi
} > "$made/share/$name.desktop"; fi
# (Its line for the variant's name only where the package has one.)
sed "s/@NAME@/$name/g; s/@TITLE@/$title/g; ${written:+s/^@VARIANT@ //;} /^@VARIANT@ /d" "$here/install.sh" > "$made/install.sh"
chmod 755 "$made/install.sh"

licences "$made/share/LICENCES.txt"
{
  part "Wayland's protocols"
  for f in "$source"/packages/platform/native/linux/protocols/*.c; do echo "${f##*/}:"; sed -n '/^\/\*$/,/^ \*\/$/p' "$f"; done
} >> "$made/share/LICENCES.txt"

tar -C "$out" --owner=0 --group=0 --sort=name -czf "$made.tar.gz" "$folder"

if [ -n "${VELVET_NO_APPIMAGE:-}" ]; then
  : # (scripts/package-test.sh, which has no program to start)
elif ! command -v mksquashfs > /dev/null; then
  echo "package: no AppImage: this machine has no mksquashfs (squashfs-tools)"
else
  # Its start program is https://github.com/AppImage/type2-runtime's (MIT, with parts under other licences, which it names).
  tag=20251108 sum=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d
  start=$out/appimage-runtime-$tag
  if [ ! -f "$start" ]; then
    curl -fsSL "https://github.com/AppImage/type2-runtime/releases/download/$tag/runtime-x86_64" > "$start.new"
    mv "$start.new" "$start"
  fi
  echo "$sum  $start" | sha256sum -c - > /dev/null
  image=$built.AppDir
  if [ -e "$image" ]; then rm -r "$image"; fi
  cp -r "$made" "$image"
  rm "$image/install.sh"
  { part "AppImage's start program, https://github.com/AppImage/type2-runtime"; cat "$here/licences/appimage.txt"; } >> "$image/share/LICENCES.txt"
  cp "$made/share/$name.desktop" "$made/share/$name.png" "$image/"
  ln -s "$name.png" "$image/.DirIcon"
  # A script and no link: the program goes by its own name (see the .desktop file).
  printf '#!/bin/sh\nexec "${0%%/*}/bin/%s" "$@"\n' "$name" > "$image/AppRun"
  chmod 755 "$image/AppRun"
  mksquashfs "$image" "$built.squashfs" -all-root -noappend -comp zstd -quiet -no-progress
  cat "$start" "$built.squashfs" > "$made.AppImage"
  chmod 755 "$made.AppImage"
fi
du -sh "$made" "$made".*
