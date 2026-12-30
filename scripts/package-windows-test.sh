#!/usr/bin/env bash
# scripts/package-windows-test.sh: what scripts/package/win.sh and pe.pl make of a program, on every system: the program is made up
# here, and so is what only Windows has. Then each of these things is taken out in a copy, and this test must notice it.
# (That a package runs: scripts/package/try-windows.sh.)
set -uo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/tools" "$work/windows/System32" "$work/out" "$work/root/scripts" "$work/source/third_party/bin" "$work/source/apps/one"
cp -R scripts/package "$work/root/scripts/"
echo '  allowNative: [],' > "$work/source/apps/one/package.velt"
cp LICENSE-MIT LICENSE-APACHE "$work/source/"
version=$(sed -n 's/^version=//p' scripts/fetch-native.sh)
echo "$version" > "$work/source/third_party/bin/VERSION"
# Two sizes, of which only the heads are there; and a tar that packs whatever the name asks for.
cat > "$work/tools/powershell.exe" << 'END'
#!/bin/sh
for into; do :; done
printf '\211PNG\r\n\032\n\0\0\0\rIHDR\0\0\0\020\0\0\0\020' > "$into/16.png"
printf '\211PNG\r\n\032\n\0\0\0\rIHDR\0\0\1\0\0\0\1\0' > "$into/256.png"
END
printf '#!/bin/sh\n[ "$1 $2 $3" = "-a -c -f" ] && exec tar -cf "$4" "$5"\n' > "$work/windows/System32/tar.exe"
chmod 755 "$work/tools/powershell.exe" "$work/windows/System32/tar.exe"

# program <file> <library it asks for> <text in it, \0 for a zero byte>: the smallest one that has all that pe.pl looks at.
program() {
  perl -e 'my ($lib, $text) = @ARGV; $text =~ s/\\0/\0/g; binmode STDOUT;
    my $code = pack("V5", 0, 0, 0, 0x1028, 0) . "\0" x 20 . "$lib\0$text"; $code .= "\0" x (512 - length $code);
    my @dirs = (0) x 32; @dirs[2, 3] = (0x1000, 40);
    my $opt = pack("vCCV5", 0x20b, 0, 0, 0, 512, 0, 0, 0) . pack("Q<VVv6V4vv", 0x140000000, 4096, 512, 6, 0, 0, 0, 6, 0, 0, 0x2000, 512, 0, 3, 0)
      . pack("Q<4VV", 1, 1, 1, 1, 0, 16) . pack("V32", @dirs);
    my $head = "MZ" . "\0" x 58 . pack("V", 64) . "PE\0\0" . pack("vvV3vv", 0x8664, 1, 0, 0, 0, length $opt, 0x22) . $opt
      . pack("a8V4V2vvV", ".text", 512, 0x1000, 512, 512, 0, 0, 0, 0, 0x60000020);
    print $head, "\0" x (512 - length $head), $code' "$2" "$3" > "$1"
}
packs() {
  program "$work/one.exe" "$1" "$2"; program "$work/source/third_party/bin/wgpu_native.dll" "${3:-d3d12.dll}" ""
  env PATH="$work/tools:$PATH" SYSTEMROOT="$work/windows" HOME=/home/somebody root="$work/root" source="$work/source" built="$work/one.exe" \
    out="$work/out" app=one name=one version=1.2.3 about="Ett litet, för två" title=One category=music opens= \
    bash "$work/root/scripts/package/win.sh" > "$work/said" 2>&1
  code=$?
}
is() {
  if [ $code = "$2" ] && grep -qE -- "$3" "$work/said"; then echo "ok   $1"; else echo "FAIL $1: exit $code, not $2"; cat "$work/said"; bad=1; fi
}
# The one that was packed last, as a file of Windows' tells of itself; $1: with which pe.pl.
tells() { perl "$1" tell "$work/out/One-1.2.3-windows-x64/One.exe" > "$work/said" 2>&1; code=$?; }
all() {
  bad=0
  rm -rf "$work/out/One-1.2.3-windows-x64" "$work/out/One-1.2.3-windows-x64.zip"
  packs KERNEL32.dll ""; is "a good one is packed" 0 'One-1.2.3-windows-x64.zip'
  tar -tf "$work/out/One-1.2.3-windows-x64.zip" 2>&1 | sort | tr '\n' ' ' > "$work/said"; is "with its library and licences" 0 'x64/LICENCES.txt .*x64/One.exe .*x64/wgpu_native.dll'
  tells scripts/package/pe.pl
  is "it opens no console window" 0 '^windowed$'
  is "it has the icon in each size" 0 '^icon 16x16$'; is "also the largest" 0 '^icon 256x256$'
  is "it says its version" 0 '^FileVersion: 1\.2\.3$'; is "and what it is, in any letters" 0 '^Comments: Ett litet, för två$'
  is "it still finds its libraries" 0 '^needs kernel32\.dll$'
  packs VCRUNTIME140.dll ""; is "one that needs Visual Studio's library isn't packed" 1 'may not have: vcruntime140.dll'
  packs KERNEL32.dll "" MSVCP140.dll; is "nor one whose graphics library does" 1 'wgpu_native.dll needs libraries .*msvcp140.dll'
  packs KERNEL32.dll "at /home/somebody/one.velt"; is "nor one that names a home folder" 1 'folder of this machine'
  packs KERNEL32.dll "at /Home/SomeBody/one.velt"; is "in any letters" 1 'folder of this machine'
  packs KERNEL32.dll "$(sed 's/./&\\0/g' <<< "at /home/somebody/one.velt")"; is "nor with two bytes a letter" 1 'folder of this machine'
  return $bad
}
all || exit 1

# The folder that package.sh builds in, made by its own line: nobody else's to write in, and Git Bash must be able to make it.
line=$(grep -F '[ -d "$work" ] ||' scripts/package.sh)
(set -e; work=$work/built; eval "$line"; ls -ld "$work") > "$work/said" 2>&1; code=$?
case "$(uname -s)" in MINGW*|MSYS*) rights='^d' ;; *) rights='^drwx------' ;; esac # (Windows has rights of another kind)
is "the folder it is built in can be made" 0 "$rights"
[ $bad = 0 ] || exit 1

missed=0
without() {
  local file=$work/root/scripts/package/$1
  cp "$file" "$work/kept"
  FROM=$2 TO=$3 perl -0pi -e '$n = s/\Q$ENV{FROM}\E/$ENV{TO}/; END { exit !$n }' "$file" || { echo "FAIL no \"$2\" in $1"; missed=1; }
  if all > "$work/all" 2>&1; then echo "FAIL nothing notices $1 without $2"; missed=1; else echo "ok   noticed: $1 without $2"; fi
  cp "$work/kept" "$file"
}
without win.sh 'fits "$built"' ':'
without win.sh 'fits "$source/' ': "$source/'
without win.sh 'names_no_folder' ':'
without win.sh 'licences "$made' ': "$made'
without common.sh 'lc <$f>' '<$f>'
without common.sh ' && index($all, $wide) < 0' ''
without common.sh 'exit(index(' 'exit 5; exit(index('
without common.sh '0) echo "package: the program names' '9) echo "package: the program names'
without pe.pl "pack 'v', WINDOWED" "pack 'v', CONSOLE"
without pe.pl 'push @all, [ICON, $n, $png];' ''
without pe.pl "decode('UTF-8', \$t)" '$t'
without pe.pl '[VERSION, 1, version_of(%says)]' ''
exit $missed
