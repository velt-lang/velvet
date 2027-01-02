#!/usr/bin/env bash
# scripts/package-test.sh: what scripts/package.sh does on Linux around the packer of packages/app, with a made-up velt in its place;
# the AppImage that scripts/package/appimage.sh makes of an archive; and the parts of scripts/package/common.sh that the other
# systems' scripts share. Then each check is taken out in a copy, and this test must notice it. (What the packer itself makes and
# refuses: packages/app/tests. That a package runs: scripts/package/try-linux.sh.)
set -uo pipefail
cd "$(dirname "$0")/.."
[ "$(uname -s)" = Linux ] || { echo "package-test: for Linux alone"; exit 0; }
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
root=$work/root source=$work/source
mkdir -p "$work/tools" "$root/scripts" "$root/apps/one" "$root/apps/old" "$source/scripts/wgpu-native" "$source/packages/gpu" \
  "$source/apps/one/assets/deep" "$source/packages/sound/native/common/dr_libs" "$work/app/One-1.0.0-linux-x86_64/share"
cp -R scripts/package scripts/package.sh "$root/scripts/"
mkdir -p "$root/packages/app/src/tools"; cp -R packages/app/src/tools/notices "$root/packages/app/src/tools/"
echo 'export VELT_TOOLCHAIN=pinned' > "$root/scripts/env.sh"
touch "$root/apps/one/app.config.velt" "$root/apps/old/app.txt"
git -C "$root" init -q; git -C "$root" add .; git -C "$root" -c user.name=x -c user.email=x commit -qm x

# The made-up velt: says how it was called, and packs what $MAKES names, or stops as the packer does.
cat > "$work/tools/velt" << 'END'
#!/bin/sh
echo "$VELT_TOOLCHAIN in ${PWD##*/}: $*" >> "$CALLS"
[ "$1" = run ] || exit 0
[ -z "${STOPS:-}" ] || { echo "No package made." >&2; exit 1; }
mkdir -p target/store; [ -z "$MAKES" ] || echo packed > "target/store/$MAKES"
echo "Made target/store/One-1.0.0-linux-x86_64.tar.gz"
END
# What an AppImage is made with: the start program is a word, and the image a list of what is in it.
printf '#!/bin/sh\necho start\n' > "$work/tools/curl"
# (It reads what it is told, as the real one does: one that is gone at once breaks the pipe of who tells it now and then.)
printf '#!/bin/sh\ncat > /dev/null\n[ "$SUM" = right ]\n' > "$work/tools/sha256sum"
printf '#!/bin/sh\n(cd "$1" && find . | sort && cat AppRun share/LICENCES.txt) > "$2"\n' > "$work/tools/mksquashfs"
chmod 755 "$work/tools/"*

# package <app>: what package.sh says, its exit code in $code. The calls of velt are in $work/calls.
package() {
  rm -rf "$root/target" "$root/apps/one/target"; : > "$work/calls"
  env PATH="$work/tools:$PATH" CALLS="$work/calls" MAKES="${makes-One-1.0.0-linux-x86_64.tar.gz}" STOPS="${stops:-}" VELVET_NO_APPIMAGE=1 \
    VELVET_VARIANT_PACKED="${variant:-store}" VELVET_PACKAGE_TOOLCHAIN="${toolchain:-}" "$root/scripts/package.sh" "$1" > "$work/said" 2>&1
  code=$?
}
# is <name> <exit code wanted> <what it says, a pattern; "": nothing at all>, of the last one.
is() {
  if [ $code = "$2" ] && if [ -n "$3" ]; then grep -qE -- "$3" "$work/said"; else [ ! -s "$work/said" ]; fi; then echo "ok   $1"; else echo "FAIL $1: exit $code, not $2"; cat "$work/said"; bad=1; fi
}
calls() { cp "$work/calls" "$work/said"; code=0; }
there() { ls "$root/$1" > "$work/said" 2>&1; code=$?; }

packages() {
  package one; is "an app is packed" 0 'target/package/One-1.0.0-linux-x86_64.tar.gz'
  calls; is "by the packer, in the app's folder, with the pinned Velt" 0 '^pinned in one: run .*/src/tools/pack.velt -- linux --variant store$'
  there target/package; is "and lies where it always did" 0 '^One-1.0.0-linux-x86_64.tar.gz$'
  variant=staging package one; calls; is "another copy is asked for by its name" 0 '--variant staging$'
  there target/package/staging; is "and lies apart" 0 '^One-1.0.0-linux-x86_64.tar.gz$'
  toolchain=kit package one; calls; is "another Velt can be named" 0 '^kit in one: run'
  stops=1 package one; is "what the packer refuses isn't packed" 1 '^No package made\.$'
  makes='' package one; is "nor is an archive believed that isn't there" 1 'named no archive'
  package old; is "nor is an app that has an app.txt alone" 1 'has no app.config.velt'
  touch "$root/stray"; package one; is "it says so when something isn't committed" 0 "isn't committed goes along too"; rm "$root/stray"
}

image() {
  local folder=$work/app/One-1.0.0-linux-x86_64
  mkdir -p "$folder/bin"; touch "$folder/share/one.desktop" "$folder/share/one.png" "$folder/bin/one" "$folder/install.sh"; echo MIT > "$folder/share/LICENCES.txt"
  rm -f "$work/app/"*.AppImage "$work/app/"appimage-runtime-*
  tar -C "$work/app" -czf "$folder.tar.gz" One-1.0.0-linux-x86_64
  env PATH="$work/tools:$PATH" SUM="${sum:-right}" "$root/scripts/package/appimage.sh" "$folder.tar.gz" > "$work/said" 2>&1; code=$?
  [ $code != 0 ] || cp "$folder.AppImage" "$work/said"
}
images() {
  image; is "an AppImage begins with its start program" 0 '^start$'
  is "has the desktop's file where it is looked for" 0 '^\./one\.desktop$'; is "and the icon" 0 '^\./\.DirIcon$'
  is "starts the program by its own name" 0 '^exec "\$\{0%/\*\}/bin/one" "\$@"$'
  is "has the app's licences" 0 '^MIT$'; is "and its start program's" 0 "^AppImage's start program"
  ! grep -q 'install\.sh' "$work/said"; code=$?; is "but nothing to install it with" 0 '^start$'
  sum=wrong image; is "a start program of another sum stops it" 1 ''
  ls "$work/app" > "$work/said"; ! grep -q 'AppImage' "$work/said"; code=$?; is "and no AppImage is left of it" 0 'tar\.gz'
}

cp packages/gpu/LICENCE-wgpu-native.txt "$source/packages/gpu/"; cp LICENSE-MIT LICENSE-APACHE "$source/"
echo '  allowNative: ["velvet/sound"],' > "$source/apps/one/package.velt"
echo "public domain" > "$source/packages/sound/native/common/dr_libs/LICENSE"
echo here > "$source/apps/one/assets/deep/a.txt"; echo no > "$source/apps/one/assets/.kept"
version=$(sed -n 's/^version=\([^ ]*\).*/\1/p' scripts/wgpu-native/source.sh)
# shares <version of the graphics library> <command of common.sh …>
shares() {
  echo "version=$1 commit=1" > "$source/scripts/wgpu-native/source.sh"; shift
  (set -e; HOME=/home/somebody app=one title=One; source "$root/scripts/package/common.sh"; "$@") > "$work/said" 2>&1; code=$?
}
shared() {
  echo "at /usr/lib/one" > "$work/one"; shares "$version" names_no_folder "$work/one"; is "a program without a folder of this machine is fine" 0 ''
  echo "at /home/somebody/code/one.velt" > "$work/one"; shares "$version" names_no_folder "$work/one"
  is "one that names a home folder isn't" 1 'folder of this machine: /home/somebody/'
  rm -rf "$work/assets"; shares "$version" assets "$work/assets"; (cd "$work/assets" && find . -type f) > "$work/said" 2>&1; code=$?
  is "the app's files go along" 0 '^\./deep/a\.txt$'
  ! grep -q '\.kept' "$work/said"; code=$?; is "but none that begins with a point" 0 'a\.txt'
  shares v0.0.1 licences "$work/licences"; is "licences of another graphics library are refused" 1 'and v0.0.1 goes along'
  shares "$version" licences "$work/licences"; cp "$work/licences" "$work/said"
  is "the licences name the graphics library's crates" 0 "^wgpu-native $version, "
  is "and say what is changed in it" 0 "source of $version with one later change of their own"
  is "and have the sound decoders' where there is sound" 0 '^public domain$'
}
all() { bad=0; packages; images; shared; return $bad; }
all || exit 1

# without <group of cases that must notice> <file> <a text in it> <its replacement>: the same with that taken out.
missed=0
without() {
  local cases=$1 file=$root/scripts/$2
  cp "$file" "$work/kept"
  FROM=$3 TO=$4 perl -0pi -e '$n = s/\Q$ENV{FROM}\E/$ENV{TO}/; END { exit !$n }' "$file" || { echo "FAIL no \"$3\" in $2"; missed=1; }
  git -C "$root" -c user.name=x -c user.email=x commit -qam x
  if (bad=0; $cases; exit $bad) > "$work/all" 2>&1; then echo "FAIL nothing notices $2 without $3"; missed=1; else echo "ok   noticed: $2 without $3"; fi
  cp "$work/kept" "$file"; git -C "$root" -c user.name=x -c user.email=x commit -qam x
}
without packages package.sh 'cd "apps/$app"; velt run ../../' 'velt run '
without packages package.sh ' --variant "$variant")' ')'
without packages package.sh '[ "$variant" = store ] || out=$out/$variant' ':'
without packages package.sh '${VELVET_PACKAGE_TOOLCHAIN:-$VELT_TOOLCHAIN}' '$VELT_TOOLCHAIN'
without packages package.sh '${VELVET_PACKAGE_TOOLCHAIN:-$VELT_TOOLCHAIN}' 'velvet'
without packages package.sh ' && [ -f "apps/$app/$archive" ]' ''
without packages package.sh '[ -f "apps/$app/app.config.velt" ] || { echo "package: apps/$app has no' 'true || { echo "package: apps/$app has no'
without packages package.sh 'goes along too' 'goes'
without images package/appimage.sh 'rm "$image/install.sh"' ':'
without images package/appimage.sh 'cp "$entry" "$image/share/$name.png" "$image/"' 'cp "$image/share/$name.png" "$image/"'
without images package/appimage.sh 'ln -s' ': ln -s'
without images package/appimage.sh 'echo "$sum  $start" | sha256sum' 'true || sha256sum'
without images package/appimage.sh 'cat "$here/licences/appimage.txt"; } >> "$image/share/LICENCES.txt"' '} > /dev/null'
without images package/appimage.sh '/bin/%s' '/bin/it%s'
without shared package/common.sh '[ "$has" = "$made" ]' true
without shared package/common.sh 'cat "$graphics"' :
without shared package/common.sh '-exec rm -r {} +' ""
without shared package/common.sh "0) echo \"package: \${1##*/} names" "9) echo \"package: \${1##*/} names"
without shared package/common.sh "cat \"\$source/packages/sound/native/common/dr_libs/LICENSE\"" :
exit $missed
