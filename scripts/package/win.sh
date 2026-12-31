#!/usr/bin/env bash
# (internal) What scripts/package.sh makes on Windows (in Git Bash) of a built program: a folder that runs from anywhere, as .zip.
#   <Title>.exe  velt_c_*.dll  LICENCES.txt
set -euo pipefail
here=$root/scripts/package
source "$here/common.sh"
folder=$title-$version-windows-x64 made=$out/$title-$version-windows-x64

# What a file asks for must be a part of Windows itself: these come with Visual Studio or its redistributable.
asks() { perl "$here/pe.pl" tell "$1" | sed -n 's/^needs //p'; }
# But the graphics library may ask for this one until Velt links a crate without it (0.7.0): then these two lines go.
allowed="velt_c_velvet_gpu__wgpu.dll vcruntime140.dll"
fits() {
  local all strange
  all=$(asks "$1")
  if [ "${1##*/} $(grep -x "${allowed#* }" <<< "$all")" = "$allowed" ]; then
    echo "package: NOT for every Windows yet: ${allowed% *} needs ${allowed#* }, which comes with Visual Studio's redistributable"
    all=$(grep -vx "${allowed#* }" <<< "$all" || true)
  fi
  strange=$(grep -v '^velt_c_.*\.dll$' <<< "$all" | grep -E '^(vcruntime|msvcp|msvcr|concrt|vcomp|ucrtbased|velt)') || return 0
  echo "package: $1 needs libraries that a system may not have: $strange" >&2; exit 1
}
fits "$built"
names_no_folder "$built"

# On Windows Velt links the C of packages as libraries, in a release too, and lays them beside the program. They go along: those that
# the program asks for, and those that these ask for.
libraries=" "
take() {
  local all lib file
  all=$(asks "$1")
  for lib in $(grep '^velt_c_.*\.dll$' <<< "$all"); do
    case "$libraries" in *" $lib "*) continue ;; esac
    file=$(dirname "$built")/$lib libraries+="$lib "
    [ -f "$file" ] || { echo "package: $lib isn't beside the program" >&2; exit 1; }
    fits "$file"; names_no_folder "$file"; take "$file"
  done
}
take "$built"

# The sizes that Windows shows, from the lists to the desktop.
pictures=$built.icons
if [ -e "$pictures" ]; then rm -r "$pictures"; fi
mkdir "$pictures"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$here/icons.ps1" "$source/apps/$app/icon.png" "$pictures"

if [ -e "$made" ]; then rm -r "$made"; fi
mkdir -p "$made"
perl "$here/pe.pl" dress "$built" "$made/$title.exe" "$pictures"/*.png
for lib in $libraries; do cp "$(dirname "$built")/$lib" "$made/"; done
if [ -d "$source/apps/$app/assets" ]; then cp -RL "$source/apps/$app/assets" "$made/assets"; fi
licences "$made/LICENCES.txt"
if [ -e "$made.zip" ]; then rm "$made.zip"; fi
(cd "$out" && "$SYSTEMROOT/System32/tar.exe" -a -c -f "$folder.zip" "$folder") # Windows' own; Git Bash has no zip
du -sh "$made" "$made.zip"
