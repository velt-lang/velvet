#!/usr/bin/env bash
# (internal) What scripts/package.sh makes on Windows (in Git Bash) of a built program: a folder that runs from anywhere, as .zip.
#   <Title>.exe  wgpu_native.dll  LICENCES.txt
set -euo pipefail
here=$root/scripts/package
source "$here/common.sh"
folder=$title-$version-windows-x64 made=$out/$title-$version-windows-x64

# What a file asks for must be a part of Windows itself: these come with Visual Studio or its redistributable.
fits() {
  local strange
  strange=$(perl "$here/pe.pl" tell "$1" | sed -n 's/^needs //p' | grep -E '^(vcruntime|msvcp|msvcr|concrt|vcomp|ucrtbased|velt)') || return 0
  echo "package: $1 needs libraries that a system may not have: $strange" >&2; exit 1
}
fits "$built"
fits "$source/third_party/bin/wgpu_native.dll"
names_no_folder

# The sizes that Windows shows, from the lists to the desktop.
pictures=$built.icons
if [ -e "$pictures" ]; then rm -r "$pictures"; fi
mkdir "$pictures"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$here/icons.ps1" "$source/apps/$app/icon.png" "$pictures"

if [ -e "$made" ]; then rm -r "$made"; fi
mkdir -p "$made"
perl "$here/pe.pl" dress "$built" "$made/$title.exe" "$pictures"/*.png
cp "$source/third_party/bin/wgpu_native.dll" "$made/"
licences "$made/LICENCES.txt"
if [ -e "$made.zip" ]; then rm "$made.zip"; fi
(cd "$out" && "$SYSTEMROOT/System32/tar.exe" -a -c -f "$folder.zip" "$folder") # Windows' own; Git Bash has no zip
du -sh "$made" "$made.zip"
