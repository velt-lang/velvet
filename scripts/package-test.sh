#!/usr/bin/env bash
# scripts/package-test.sh: what scripts/package.sh refuses to pack for Linux, on programs that are only made up: one that asks for
# too new a system, for a library that a system may lack, one that names a folder of this machine, and licences of another
# graphics library. Then each of these checks is taken out in a copy, and this test must notice it. (That a package runs:
# scripts/package/try-linux.sh.)
set -uo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/tools" "$work/out" "$work/root/scripts" "$work/source/third_party/bin" "$work/source/apps/one" \
  "$work/source/packages/platform/native/linux/protocols" "$work/source/packages/sound/native/common/dr_libs"
cp -R scripts/package "$work/root/scripts/"
echo '  allowNative: ["velvet-sound"],' > "$work/source/apps/one/package.velt"
cp apps/hello/icon.png LICENSE-MIT LICENSE-APACHE "$work/source/"; mv "$work/source/icon.png" "$work/source/apps/one/"
printf '/*\n * notice\n */\n' > "$work/source/packages/platform/native/linux/protocols/some.c"
echo "public domain" > "$work/source/packages/sound/native/common/dr_libs/LICENSE"
# A program here is a text of what objdump says of it, so that it needs no compiler, and no system that is new enough.
printf '#!/bin/sh\ncat "$2"\n' > "$work/tools/objdump"
printf '#!/bin/sh\n' > "$work/tools/strip"
chmod 755 "$work/tools/objdump" "$work/tools/strip"
version=$(sed -n 's/^version=//p' scripts/fetch-native.sh)

# packs <glibc> <library> <text> <version of the graphics library> [its glibc]: what linux.sh says to such a program, its exit code in $code.
packs() {
  printf '  NEEDED               libc.so.6\n  NEEDED               %s\n 0000 GLIBC_2.9 one\n 0000 GLIBC_%s two\n%s\n' "$2" "$1" "$3" > "$work/one"
  printf ' 0000 GLIBC_%s two\n' "${5:-2.28}" > "$work/source/third_party/bin/libwgpu_native.so"
  echo "$4" > "$work/source/third_party/bin/VERSION"
  env PATH="$work/tools:$PATH" HOME=/home/somebody VELVET_NO_APPIMAGE=1 root="$work/root" source="$work/source" built="$work/one" \
    out="$work/out" app=one name=one version=1.0.0 about=One title=One category=music opens="wav m4a" \
    bash "$work/root/scripts/package/linux.sh" > "$work/said" 2>&1
  code=$?
}
# is <name> <exit code wanted> <what it says, a pattern>, of the last one.
is() {
  if [ $code = "$2" ] && grep -qE -- "$3" "$work/said"; then echo "ok   $1"; else echo "FAIL $1: exit $code, not $2"; cat "$work/said"; bad=1; fi
}
# The licences in the package that was made last.
licences() { tar -xzOf "$work/out/One-1.0.0-linux-x86_64.tar.gz" One-1.0.0-linux-x86_64/share/LICENCES.txt > "$work/said" 2>&1; code=$?; }
all() {
  bad=0
  packs 2.35 libm.so.6 "" "$version"; is "a good one is packed" 0 'One-1.0.0-linux-x86_64.tar.gz'
  tar -xzOf "$work/out/One-1.0.0-linux-x86_64.tar.gz" One-1.0.0-linux-x86_64/share/one.desktop > "$work/said" 2>&1
  is "and says what it opens" 0 '^MimeType=audio/x-wav;$'
  packs 2.35 libm.so.6 "" "$version-small-blocks"; is "so is one with our own build of the graphics library" 0 'One-1.0.0-linux-x86_64.tar.gz'
  packs 2.36 libm.so.6 "" "$version"; is "one for newer systems isn't" 1 'needs glibc 2.36'
  packs 2.35 libm.so.6 "" "$version" 2.38; is "nor one whose graphics library is" 1 'libwgpu_native.so needs glibc 2.38'
  packs 2.35 libsome.so.1 "" "$version"; is "one with a library that may be missing isn't" 1 'may not have: libsome.so.1'
  packs 2.35 libm.so.6 "at /home/somebody/code/one.velt" "$version"; is "one that names a home folder isn't" 1 'folder of this machine: /home/somebody/'
  packs 2.35 libm.so.6 "" v0.0.1; is "one with licences of another library isn't" 1 'and v0.0.1 goes along'
  packs 2.35 libm.so.6 "" "$version"
  licences; [ $code = 0 ] && ! grep -q "Not as its makers released it" "$work/said"; code=$?
  is "the licences say nothing of changes in a library as its makers released it" 0 "^wgpu-native $version, "
  packs 2.35 libm.so.6 "" "$version-small-blocks"
  licences; is "those of our own build say what is changed in it" 0 "source of $version with one later change of their own"
  return $bad
}
all || exit 1

# without <file> <a text in it> <its replacement>: the same with that check taken out.
missed=0
without() {
  local file=$work/root/scripts/package/$1
  cp "$file" "$work/kept"
  FROM=$2 TO=$3 perl -0pi -e '$n = s/\Q$ENV{FROM}\E/$ENV{TO}/; END { exit !$n }' "$file" || { echo "FAIL no \"$2\" in $1"; missed=1; }
  if all > "$work/all" 2>&1; then echo "FAIL nothing notices $1 without $2"; missed=1; else echo "ok   noticed: $1 without $2"; fi
  cp "$work/kept" "$file"
}
without linux.sh 'fits "$built"' ':'
without linux.sh 'fits "$source/' ': "$source/'
without linux.sh 'glibc=2.35' 'glibc=2.40'
without linux.sh '|| return 0' '; return 0'
without linux.sh 'names_no_folder' ':'
without linux.sh 'm4a) ;;' 'm4a) types+="audio/mp4;" ;;'
without common.sh '%-small-blocks' ''
without common.sh '[ "$has" = "$made" ]' 'true'
without common.sh 'if grep -q' 'if ! grep -q'
without common.sh "if grep -q -e '-small-blocks\$'" 'if true || grep -q'
exit $missed
