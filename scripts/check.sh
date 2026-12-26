#!/usr/bin/env bash
# scripts/check.sh [--full]: what a change must pass before it is merged: format, no OS's code outside
# its place, no file too long, every package's tests (they build and type-check it), the apps' builds.
# --full: also proves the tests can fail (scripts/mutate.sh, about a minute).
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
bad=0
step() { local name=$1; shift; if "$@"; then echo "ok   $name"; else echo "FAIL $name"; bad=1; fi; }
format() { velt fmt packages apps --check; }
# Apple's headers and frameworks belong in native/mac folders and package manifests only.
apple() { ! grep -rnE '#import|<(Cocoa|Metal|CoreText|QuartzCore)/|objc_msgSend' packages apps \
  --include='*.velt' --include='*.c' --include='*.h' --include='*.m' --exclude-dir=mac --exclude-dir=target; }
# So do Windows' in native/win folders.
windows() { ! grep -rniE '#include +<(windows|windowsx|winuser|dwrite|d3d1[12]|dxgi[0-9_]*|dwmapi|imm|mmdeviceapi|wincodec|xinput)\.h>' \
  packages apps --include='*.velt' --include='*.c' --include='*.h' --exclude-dir=win --exclude-dir=target; }
# As are Linux's in native/linux.
linux() { ! grep -rnE '#include <(wayland-|X11/|xcb/|sys/(epoll|eventfd|timerfd)|linux/|ft2build|hb|fontconfig/|alsa/|pipewire/)' \
  packages apps --include='*.c' --include='*.h' --exclude-dir=linux --exclude-dir=target --exclude-dir=webgpu; }
# Each line of a mutations.txt names a piece of code (scripts/mutate.sh) that must still be there.
breaks() {
  cat packages/*/mutations.txt apps/*/mutations.txt 2>/dev/null | perl -CSD -ne 'next if /^#|^\s*$/; chomp; s/^@\w+ //;
    my ($file, $rest) = split / \| /, $_, 2; my ($from) = split / \| /, $rest // "", 2; if (!defined $from) { print "no break: $_\n"; $bad = 1; next } $from =~ s/ \|\s*$//;
    my $code = do { local $/; open my $f, "<:utf8", $file; $f ? <$f> : "" };
    if (index($code, $from) < 0) { print "no \"$from\" in $file\n"; $bad = 1 } END { exit($bad ? 1 : 0) }'
}
step format format
step "macOS code in its place" apple
step "Windows code in its place" windows
step "Linux code in its place" linux
step "breaks match the code" breaks
step "file sizes" scripts/file-sizes.pl
step "file sizes are checked" scripts/file-sizes-test.sh
step limits scripts/limit-test.sh
step "what breaks tell" scripts/mutate-test.sh
step "what doesn't build" scripts/dev-test.sh
if [ "$(uname -s)" = Linux ]; then step "what isn't packed" scripts/package-test.sh; fi
step "what is packed for Windows" scripts/package-windows-test.sh
step tests scripts/dev.sh test
step builds scripts/dev.sh build hello bench gallery
step "the gallery tuned" scripts/tune.sh test
[ "${1:-}" = --full ] && step mutations scripts/mutate.sh
exit $bad
