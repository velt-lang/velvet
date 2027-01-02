#!/usr/bin/env bash
# scripts/publish-rehearsal.sh [folder that isn't there yet, to keep it]: publishes everything that is public, in one go and as one version, into a
# registry of this machine, which it starts and ends itself. Then:
# - looks into each archive: what may be in it, its licences, no folder of a machine and no name of a person (publish/archives.pl);
# - takes each package alone, in an empty folder with an empty cache, by the commands of its README.md, and compiles the example that README
#   begins with; what the example prints is compared with what README says (publish/first-example.pl);
# - publishes again with one number more, and an app that has the first gets the second by `velt update`, all of it.
# ALL=1: as if no package under packages/ were private. DAY=1: what publish/open.txt knows of is a fault too, as on the day itself.
# ONLY="velvet/math velvet/kit": those alone for the second part. $JOBS (2) packages at once. Sizes are written into said/sizes.txt and not shown.
# Nothing leaves this machine: every command has the address of its own registry, the public one is denied, and with another address in
# $VELT_REGISTRY this stops before it has done anything.
# The libraries are this system's alone: the other systems' are made there (docs/epics/E15-publish-day.md).
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
stop() { echo "publish-rehearsal: $*" >&2; exit 2; }

# The address, before anything else: this machine's, written as a number, so that no name leads elsewhere.
at=${VELT_REGISTRY:-http://127.0.0.1:$(perl -MIO::Socket::INET -e 'print IO::Socket::INET->new(Listen => 1, LocalAddr => "127.0.0.1")->sockport')}
here() { [[ $1 =~ ^http://127\.0\.0\.1:[0-9]+$ ]]; }
here "$at" || stop "VELT_REGISTRY is $at, and that isn't this machine (http://127.0.0.1:<port>). Nothing was published"
grep -lE '^ *registry:' "$root"/velt.workspace.velt "$root"/packages/*/package.velt && stop "these name a registry of their own, which would be asked instead"
export VELT_REGISTRY=$at VELT_DENY_DEFAULT_REGISTRY=1
unset VELT_REGISTRY_TOKEN
readonly VELT_REGISTRY VELT_DENY_DEFAULT_REGISTRY

case "$(uname -s)/$(uname -m)" in
  MINGW*/x86_64 | MSYS*/x86_64) host=x86_64-pc-windows-msvc ;;
  Linux/x86_64) host=x86_64-unknown-linux-gnu ;;
  Darwin/arm64) host=aarch64-apple-darwin ;;
  *) stop "no native packages for this system" ;;
esac
# (The compiler is chosen before the home is another one.)
# shellcheck source=/dev/null
source "$root/scripts/env.sh"
for name in $(env | sed -n 's/^\(VELVET_[A-Z_]*\)=.*/\1/p'); do
  case $name in VELVET_MEMORY | VELVET_COMPILER_MEMORY | VELVET_SLOTS | VELVET_FIRST) ;; *) unset "$name" ;; esac
done

serving=''
if [ $# = 0 ]; then top=$(mktemp -d) keep=''; else mkdir "$1"; top=$(cd "$1" && pwd) keep=1; fi
# shellcheck disable=SC2329
end() {
  [ -z "$serving" ] || kill "$serving" 2> /dev/null || true
  [ -n "$keep" ] || rm -rf "$top"
}
trap end EXIT
case "$top/" in "$root"/*) stop "$top lies in the checkout" ;; esac
mkdir "$top/registry" "$top/said" "$top/alone" "$top/home"
# What publishes does it with the user's own home of velt's, which has the C compiler already: it installs nothing. What installs has an empty one.
export VELT_BUILD_CACHE=$top/cache

# <log> <command of velt …>: run with a limit; its output is shown when it fails.
quiet() {
  local log=$top/said/$1.txt; shift
  here "$VELT_REGISTRY" || exit 2
  "$root/scripts/limit.pl" "${LIMIT:-900}" velt "$@" > "$log" 2>&1 && return
  echo "FAIL $log" >&2; tail -n 30 "$log" | cut -c1-400 >&2; return 1
}

# The packages as Git knows them, in a workspace without the apps. Of each library only this system's is made.
(cd "$root" && git ls-files -z -- packages velt.workspace.velt 'LICENSE*' 'LICENCE*' 'NOTICE*') > "$top/files"
mkdir "$top/source"; tar -C "$root" --null -T "$top/files" -cf - | tar -C "$top/source" -xf -
cd "$top/source"
HOST=$host perl -0pi -e 's/^    targets: \[.*?\],/    targets: ["$ENV{HOST}"],/ms' packages/*/package.velt
perl -ni -e 'print unless m{"!?apps/}' velt.workspace.velt
[ "${ALL:-}" != 1 ] || perl -ni -e 'print unless /^  private: true,/' packages/*/package.velt
# (The graphics library takes half the time. Velt holds it against its sources, so that one of this checkout is taken only where it is the same.)
bash "$root/scripts/take-graphics.sh" "$top/source"
number() { sed -n 's/^  version: "\([0-9.]*\)",\r*$/\1/p' velt.workspace.velt; }
first=$(number); [[ $first =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || stop "velt.workspace.velt has no version"
second=${first%.*}.$((${first##*.} + 1))
# (By perl: grep -L's answer depends on what is in the other files.)
public=$(perl -0ne '/^  name: "(.*?)",/m && !/^  private: true,/m && print "$1\n"' packages/*/package.velt | sort)
count=$(wc -l <<< "$public" | tr -d ' ')

velt registry serve --dir "$top/registry" --port "${at##*:}" > "$top/said/registry.txt" 2>&1 &
serving=$!
# (Until it answers, or has ended, or half a minute is over.)
for _ in $(seq 150); do
  perl -MIO::Socket::INET -e 'exit !IO::Socket::INET->new(PeerAddr => "127.0.0.1", PeerPort => shift)' "${at##*:}" && break
  kill -0 "$serving" 2> /dev/null || { cat "$top/said/registry.txt" >&2; stop "the registry didn't start"; }
  sleep 0.2
done

bad=0
began=$SECONDS
quiet publish-first publish --workspace
echo "ok   $count packages published as $first ($((SECONDS - began)) s)"
if perl "$root/scripts/publish/archives.pl" ${DAY:+--day} --repository "$root" --sizes "$top/said/sizes.txt" "$at" "$first" "$top/archives" $public; then
  echo "ok   what the archives carry"
else echo "FAIL what the archives carry" >&2; bad=1; fi

# Each alone. (xargs: $JOBS at once, each with its own log; "no" is written beside the ones that failed.)
began=$SECONDS
export ROOT=$root TOP=$top
printf '%s\n' ${ONLY:-$public} | xargs -P "${JOBS:-2}" -I NAME bash "$root/scripts/publish/alone.sh" NAME || bad=1
echo "     each package alone: $((SECONDS - began)) s"

# The second number. The app has one package of each kind: a window's, a page's, a server's and a game's.
mkdir -p "$top/app/src"; cd "$top/app"
# installs <log> <command of velt …>: with the home that was empty.
installs() { VELT_HOME=$top/home quiet "$@"; }
perl "$root/scripts/publish/moving-app.pl" "$first" > package.velt
echo 'import { vec3 } from "velvet/math"; function main() { console.log(vec3(1.0, 2.0, 3.0).y); }' > src/main.velt
installs app-first install
(cd "$top/source" && sed -i.bak "s/^  version: \"$first\"/  version: \"$second\"/" velt.workspace.velt && quiet publish-second publish --workspace)
echo "ok   all published again as $second"
# <number>: whether the lock has all of Velvet's packages at that one.
all_at() { perl "$root/scripts/publish/locked.pl" velt.lock.json "$1"; }
installs app-again install
all_at "$first" || { echo "FAIL an install moved a locked app by itself" >&2; bad=1; }
installs app-update update
if all_at "$second" && installs app-run run && grep -qx 2 "$top/said/app-run.txt"; then echo "ok   velt update: nothing stays at $first"
else echo "FAIL velt update leaves something at $first" >&2; bad=1; fi
exit $bad
