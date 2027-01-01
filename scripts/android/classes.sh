#!/usr/bin/env bash
# scripts/android/classes.sh <SDK> [<new folder>]: the host's Java (packages/platform/native/android/java) in Android's own form, classes.dex.
# Without a folder it is written beside the Java, for who packs an app without these tools (`velt pack android`), and classes.sums with it: what
# it was made of. Both are in Git: whoever changes the Java runs this and commits them, else velvet/platform's tests are red.
# It takes a JDK (17 or later), platforms/android-36 and build-tools.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
host=$(cd "$here/../../packages/platform/native/android" && pwd)
[ $# = 1 ] || [ $# = 2 ] || { echo "usage: classes.sh <SDK> [<new folder>]" >&2; exit 2; }
sdk=$(cd "$1" && pwd)
platform=$sdk/platforms/android-36/android.jar
tools=$(ls -d "$sdk"/build-tools/* | sort -V | tail -1)
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir "$work/classes" "$work/dex"
# (By their names and from their folder, so that no place on this machine and no order of a disk's is in what is made.)
(cd "$host/java" && javac -nowarn -encoding UTF-8 --release 17 -cp "$platform" -d "$work/classes" velvet/host/*.java)
(cd "$work/classes" && "$tools/d8" --release --min-api 29 --lib "$platform" --output "$work/dex" velvet/host/*.class)
if [ $# = 2 ]; then mkdir -p "$2"; cp "$work/dex/classes.dex" "$2/"; exit; fi
cp "$work/dex/classes.dex" "$host/classes.dex"
(cd "$host" && perl -MDigest::SHA -e 'print Digest::SHA->new(256)->addfile($_, "b")->hexdigest, " $_\n" for @ARGV' classes.dex java/velvet/host/*.java) > "$work/sums"
mv "$work/sums" "$host/classes.sums"
echo "$host/classes.dex: $(wc -c < "$host/classes.dex" | tr -d ' ') bytes, and classes.sums: commit both"
