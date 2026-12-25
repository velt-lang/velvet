#!/usr/bin/env bash
# scripts/package/try-linux.sh <archive .tar.gz> [system]: whether a package runs where there is nothing of ours, in a container
# (docker) of `system` (debian:13-slim): unpacked, installed, started by its .desktop file from another folder, it shows a
# picture under its own name. Then the same once more without each of its files: each time something must be missed. The
# AppImage beside the archive is started too. Its last picture stays in target/package/try/.
# Hearth needs Mesa 23 or newer here, so not debian:12-slim: older ones show no see-through window on X11 when they draw on the
# processor (they hand X pictures of the wrong depth). With a graphics card that way isn't taken.
set -euo pipefail

# Inside the container from here on.
if [ "${1:-}" = --inside ]; then
  folder=$(basename "$2" .tar.gz) name=$3
  export HOME=/home/somebody XDG_RUNTIME_DIR=/run/somebody DISPLAY=:7
  mkdir -p "$HOME" "$XDG_RUNTIME_DIR" /somewhere /unpacked
  Xvfb :7 -screen 0 1000x800x24 -noreset > /dev/null 2>&1 &
  until xdpyinfo > /dev/null 2>&1; do sleep 0.1; [ $SECONDS -lt 20 ] || { echo "no X server"; exit 1; }; done
  ends() { kill "$1" 2> /dev/null || true; wait "$1" 2> /dev/null || true; }
  # shows <program …>: within 30 seconds a window with a picture and the program's name; else says why not.
  shows() {
    local until=$((SECONDS + 30)) it
    (cd /somewhere && exec "$@") > /tmp/said 2>&1 &
    it=$!
    while kill -0 $it 2> /dev/null; do
      import -window root /try/last.png
      if [ "$(identify -format %k /try/last.png)" -gt 100 ]; then
        ends $it
        grep -qF "WM_CLASS(STRING) = \"$name\", \"$name\"" /tmp/class && return
        echo "the window has another name: $(cat /tmp/class)"; return 1
      fi
      xwininfo -root -children | awk '/^ +0x/ { print $1 }' | while read -r w; do xprop -id "$w" WM_CLASS; done > /tmp/class 2> /dev/null || true
      if [ $SECONDS -ge $until ]; then ends $it; echo "no picture"; return 1; fi
      sleep 0.2
    done
    echo "it ended: $(head -c 300 /tmp/said)"; return 1
  }
  # whole: the package in /unpacked, as somebody would use it.
  whole() {
    local entry=$HOME/.local/share/applications/$name.desktop program icon licences
    (cd /somewhere && "/unpacked/$folder/install.sh") > /tmp/said 2>&1 || { echo "not installed: $(tail -n 1 /tmp/said)"; return 1; }
    desktop-file-validate "$entry" || return 1
    icon=$(sed -n 's/^Icon=//p' "$entry"); file "$icon" | grep -q "PNG image" || { echo "no icon"; return 1; }
    licences=$HOME/.local/opt/$name/share/LICENCES.txt
    for of in Velvet Velt wgpu-native; do grep -qx "$of" "$licences" || { echo "no licence of $of"; return 1; }; done
    program=$(sed -n 's/^Exec="\([^"]*\)".*/\1/p' "$entry")
    shows "$program" || return 1
    "/unpacked/$folder/install.sh" --remove > /dev/null
    [ -z "$(find "$HOME/.local" -type f)" ] || { echo "left behind: $(find "$HOME/.local" -type f)"; return 1; }
  }
  bad=0
  tar -xzf "$2" -C /unpacked
  if why=$(whole); then echo "ok   it runs"; else echo "FAIL it runs: $why"; exit 1; fi
  cp /try/last.png "/try/$name.png"
  if why=$(shows "/unpacked/$folder/bin/$name"); then echo "ok   it runs without being installed"; else echo "FAIL not installed: $why"; bad=1; fi
  while read -r f; do
    mv "/unpacked/$folder/$f" /tmp/away
    if [ -e "$HOME/.local" ]; then rm -r "$HOME/.local"; fi
    if why=$(whole); then echo "FAIL nothing misses $f"; bad=1; else echo "ok   without $f: $why"; fi
    mv /tmp/away "/unpacked/$folder/$f"
  done < <(cd "/unpacked/$folder" && find . -type f | sort)
  # (Installing misses each file by itself; that the library is found beside the program and nowhere else is seen by this.)
  mv "/unpacked/$folder/lib/libwgpu_native.so" /tmp/away
  if why=$(shows "/unpacked/$folder/bin/$name"); then echo "FAIL it runs without its library"; bad=1; else echo "ok   started without its library: $why"; fi
  mv /tmp/away "/unpacked/$folder/lib/libwgpu_native.so"
  image=${2%.tar.gz}.AppImage
  if [ ! -f "$image" ]; then
    echo "     there is no AppImage"
  else
    # As a double click starts it, where the container may mount; else unpacked by itself.
    if [ -c /dev/fuse ]; then how=mounted; else how=unpacked; export APPIMAGE_EXTRACT_AND_RUN=1; fi
    if why=$(shows "$image"); then echo "ok   the AppImage, $how"; else echo "FAIL the AppImage, $how: $why"; bad=1; fi
  fi
  rm -f /try/last.png
  exit $bad
fi

[ $# -ge 1 ] && [ -f "$1" ] || { echo "usage: scripts/package/try-linux.sh <archive .tar.gz> [system]" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd) archive=$(cd "$(dirname "$1")" && pwd)/$(basename "$1") system=${2:-debian:13-slim}
tag=velvet-clean-${system//[:\/]/-}
docker image inspect "$tag" > /dev/null 2>&1 ||
  docker build -q --network host --build-arg http_proxy --build-arg https_proxy --build-arg "SYSTEM=$system" -t "$tag" \
    -f "$here/clean.Dockerfile" "$here"
name=$(tar -tzf "$archive" | sed -n 's|^[^/]*/bin/\([^/]\{1,\}\)$|\1|p')
folder=$(dirname "$archive"); mkdir -p "$folder/try"
mount=(); if [ -c /dev/fuse ]; then mount=(--device /dev/fuse --cap-add SYS_ADMIN --security-opt apparmor=unconfined); fi
echo "$(basename "$archive") on $system:"
docker run --rm --init "${mount[@]}" -v "$folder:/packages:ro" -v "$folder/try:/try" -v "$here/try-linux.sh:/try-linux.sh:ro" "$tag" \
  bash /try-linux.sh --inside "/packages/$(basename "$archive")" "$name"
