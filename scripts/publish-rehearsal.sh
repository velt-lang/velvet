#!/usr/bin/env bash
# scripts/publish-rehearsal.sh [folder that isn't there yet, to keep it]: publishes everything that is public, in one go and as one version, into a
# registry of this machine, which it starts and ends itself. Then:
# - looks into each archive: what may be in it, its licences, no folder of a machine and no name of a person (publish/archives.pl);
# - takes each package alone, in an empty folder with an empty cache, by the commands of its README.md, and compiles the example that README
#   begins with; what the example prints is compared with what README says (publish/first-example.pl);
# - publishes again with one number more, and an app that has the first gets the second by `velt update`, all of it.
# ALL=1: as if no package under packages/ were private. DAY=1: what publish/open.txt knows of is a fault too, as on the day itself.
# ONLY="velvet/math velvet/kit": those alone for the second part. $JOBS (2) packages at once. Sizes are written into said/sizes.txt and not shown.
# Nothing leaves this machine: the registry is the one that this starts, by the address that it says itself; every command has that address and a home of velt's
# that is this run's own; the public registry is denied; and with another address in $VELT_REGISTRY this stops before it has done anything.
# The libraries are this system's alone, and come from a stand-in for our release, which this starts too: an address on this machine, in place of GitHub's in the
# copies of the manifests. What that can't show is GitHub's own: https, and where it leads on to.
# RELEASE=<folder with the libraries of all systems>: the last one before the day (docs/epics/E15-publish-day.md): nothing is built or changed, and the libraries are
# those of the real release, which are first held against that folder. The second number is left out.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
stop() { echo "publish-rehearsal: $*" >&2; exit 2; }

# An address of this machine, written as a number, so that no name leads elsewhere. Without one the system chooses a port that is free.
here() { [[ $1 =~ ^http://127\.0\.0\.1:[0-9]+$ ]]; }
asked=${VELT_REGISTRY:-}
[ -z "$asked" ] || here "$asked" || stop "VELT_REGISTRY is $asked, and that isn't this machine (http://127.0.0.1:<port>). Nothing was published"
port=0; [ -z "$asked" ] || port=${asked##*:}
# (Nothing is there until the registry has started: a command before that would find nobody.)
export VELT_REGISTRY=http://127.0.0.1:9 VELT_DENY_DEFAULT_REGISTRY=1
unset VELT_REGISTRY_TOKEN
# (What is on this machine is asked directly, by every command below. A proxy stays for the rest: the C compiler, and with RELEASE our release on GitHub.)
export no_proxy="127.0.0.1${no_proxy:+,$no_proxy}" NO_PROXY="127.0.0.1${NO_PROXY:+,$NO_PROXY}"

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

serving='' releasing=''
keep=1
if [ $# = 0 ]; then top=$(mktemp -d) || stop "there is no new folder to work in"; else mkdir "$1"; top=$(cd "$1" && pwd); fi
[ -n "$top" ] && [ -d "$top" ] && [ -z "$(ls -A "$top")" ] || stop "there is no new folder to work in"
readonly top
[ $# != 0 ] || keep=''
# shellcheck disable=SC2329
end() {
  [ -z "$serving" ] || kill "$serving" 2> /dev/null || true
  [ -z "$releasing" ] || kill "$releasing" 2> /dev/null || true
  [ -n "$keep" ] || rm -rf "${top:?}"
}
trap end EXIT
case "$top/" in "$root"/*) stop "$top lies in the checkout" ;; esac
# A file above it that is in force for all below would lead elsewhere.
above=$top
while :; do
  for file in package.local.velt velt.workspace.velt; do [ ! -e "$above/$file" ] || stop "$above/$file is in force in $top"; done
  [ "$(dirname "$above")" != "$above" ] || break
  above=$(dirname "$above")
done
[ -z "${RELEASE:-}" ] || RELEASE=$(cd "$RELEASE" && pwd) || stop "no folder ${RELEASE:-}"
if [ -n "${RELEASE:-}" ]; then
  status=$(git -C "$root" status --short) || stop "git can't say how this checkout is"
  [ -z "$status" ] || stop "with RELEASE the checkout has to be its commit as it is"
fi
mkdir "$top/registry" "$top/said" "$top/alone" "$top/home" "$top/publisher"
# The publisher's own, and another one for who installs. Of the user's only the C compiler is used, where it is there: it takes a minute to fetch.
for zig in "${VELT_HOME:-$HOME/.velt}"/cache/zig/*/zig-*/zig; do [ ! -x "$zig" ] || export VELT_ZIG=$zig; done
export VELT_HOME=$top/publisher VELT_BUILD_CACHE=$top/cache

# <log> <command of velt …>: run with a limit; its output is shown when it fails.
quiet() {
  local log=$top/said/$1.txt; shift
  # (Ours still runs: another one that came to its port would be asked instead.)
  here "$VELT_REGISTRY" && kill -0 "$serving" || stop "the registry has ended"
  "$root/scripts/limit.pl" "${LIMIT:-900}" velt "$@" > "$log" 2>&1 && return
  echo "FAIL $log" >&2; tail -n 30 "$log" | cut -c1-400 >&2; return 1
}

# The packages as Git knows them, in a workspace without the apps. Of each library only this system's is made.
(cd "$root" && git ls-files -z -- packages velt.workspace.velt 'LICENSE*' 'LICENCE*' 'NOTICE*') > "$top/files"
mkdir "$top/source"; tar -C "$root" --null -T "$top/files" -cf - | tar -C "$top/source" -xf -
cd "$top/source"
# What is published is looked at as it lies here: nothing in it may name a registry, in whatever form, or bring a local file.
perl "$root/scripts/publish/no-other-registry.pl" "$top/source" || stop "nothing was published"
perl "$root/scripts/publish/released.pl" "$top/source" || stop "an address of our release is wrong. Nothing was published"
if [ -z "${RELEASE:-}" ]; then
  mkdir "$top/release"
  perl "$root/scripts/publish/local-files.pl" "$top/release" > "$top/said/release.txt" 2>&1 &
  releasing=$!
  until=$((SECONDS + 30))
  until [ -e "$top/release/port" ]; do
    kill -0 "$releasing" 2> /dev/null && [ $SECONDS -lt $until ] || stop "the stand-in for our release didn't start: $(cat "$top/said/release.txt")"
    sleep 0.1
  done
  base=http://127.0.0.1:$(cat "$top/release/port")
  HOST=$host BASE=$base perl -0pi -e 's/^    targets: \[.*?\],/    targets: ["$ENV{HOST}"],/ms; s{https://github\.com/velt-lang/velvet/releases/download/}{$ENV{BASE}/}' packages/*/package.velt
fi
perl -ni -e 'print unless m{"!?apps/}' velt.workspace.velt
[ "${ALL:-}" != 1 ] || perl -ni -e 'print unless /^  private: true,/' packages/*/package.velt
# (The graphics library takes most of the time. Velt holds it against its sources, so that one of this checkout is taken only where it is the same.)
[ -n "${RELEASE:-}" ] || bash "$root/scripts/take-graphics.sh" "$top/source"
number() { sed -n 's/^  version: "\([0-9.]*\)",\r*$/\1/p' velt.workspace.velt; }
first=$(number); [[ $first =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || stop "velt.workspace.velt has no version"
second=${first%.*}.$((${first##*.} + 1))
# (By perl: grep -L's answer depends on what is in the other files.)
public=$(perl -0ne '/^  name: "(.*?)",/m && !/^  private: true,/m && print "$1\n"' packages/*/package.velt | sort)
count=$(wc -l <<< "$public" | tr -d ' ')

# The address is the one that our own registry says, once it listens: what else answers on a port is none of ours.
velt registry serve --dir "$top/registry" --port "$port" > "$top/said/registry.txt" 2>&1 &
serving=$!
at='' until=$((SECONDS + ${READY:-30}))
while [ -z "$at" ]; do
  kill -0 "$serving" 2> /dev/null || { cat "$top/said/registry.txt" >&2; serving=''; stop "the registry didn't start. Nothing was published"; }
  at=$(sed -n 's#^velt registry: serving .* at \(http://127\.0\.0\.1:[0-9]*\) .*#\1#p' "$top/said/registry.txt")
  [ -n "$at" ] || [ $SECONDS -lt $until ] || stop "the registry said no address in ${READY:-30} s. Nothing was published"
  [ -n "$at" ] || sleep 0.1
done
here "$at" || stop "the registry is at $at"
[ -z "$asked" ] || [ "$at" = "$asked" ] || stop "the registry is at $at and not at $asked"
export VELT_REGISTRY=$at
readonly VELT_REGISTRY VELT_DENY_DEFAULT_REGISTRY

bad=0
# libraries <number>: makes those of this system and puts them into the stand-in, before the packages that name them go out.
libraries() {
  local folder
  for folder in $(grep -l '^    prebuilt: {' packages/*/package.velt); do
    (cd "${folder%/*}" && quiet "library-$(basename "${folder%/*}")-$1" native build --target "$host" --archive "$top/release/v$1")
  done
  perl "$root/scripts/publish/released.pl" --base "$base" "$top/source" "$1" "$top/release/v$1"
}
began=$SECONDS
if [ -n "${RELEASE:-}" ]; then made=$RELEASE; perl "$root/scripts/publish/released.pl" "$top/source" "$first" "$made" || stop "our release isn't what was made. Nothing was published"
else libraries "$first"; made=$top/release/v$first; fi
echo "ok   the libraries ($((SECONDS - began)) s)"
began=$SECONDS
quiet publish-first publish --workspace
echo "ok   $count packages published as $first ($((SECONDS - began)) s)"
if perl "$root/scripts/publish/archives.pl" ${DAY:+--day} --repository "$root" --prepared "$top/source" --libraries "$made" --sizes "$top/said/sizes.txt" "$at" "$first" "$top/archives" $public; then
  echo "ok   what the archives carry"
else echo "FAIL what the archives carry" >&2; bad=1; fi

perl "$root/scripts/publish/record.pl" "$at" "$first" $public > "$top/said/record.txt" || { echo "FAIL the record of what was published" >&2; bad=1; }
# What can't be tried yet, and has to be on the day: a page made of the installed packages alone, which takes over and answers a press.
if [ -n "${DAY:-}" ]; then echo "FAIL no page of the installed packages is tried here yet, in a browser, with a press (docs/framework/page-half-plan.md)" >&2; bad=1; fi

# Each alone. (xargs: $JOBS at once, each with its own log.)
began=$SECONDS
export ROOT=$root TOP=$top
printf '%s\n' ${ONLY:-$public} | xargs -P "${JOBS:-2}" -I NAME bash "$root/scripts/publish/alone.sh" NAME || bad=1
echo "     each package alone: $((SECONDS - began)) s"
# And the app that the repository's README.md begins with, by version, as the day's step 8 has it from the public registry. (A window isn't opened: outside-test.sh draws it.)
first_app() {
  local home=$top/first-home
  mkdir "$home" "$top/first-app"
  perl "$root/scripts/outside/first-app.pl" "$root/README.md" "$top/first-app" > "$top/said/first-app.txt" || return 1
  (cd "$top/first-app" && VELT_HOME=$home quiet first-app-install install && VELT_HOME=$home quiet first-app-build build) || return 1
  perl "$root/scripts/publish/locked.pl" "$top/first-app/velt.lock.json" "$first" > "$top/said/first-app-lock.txt" || { cat "$top/said/first-app-lock.txt" >&2; return 1; }
  rm -rf "${home:?}" "${top:?}/first-app/target"
}
if first_app; then echo "ok   README.md's first app, by version"
else echo "FAIL README.md's first app" >&2; bad=1; fi
# (A README.md goes out with its package and is never changed again.)
code=0; perl "$root/scripts/publish/until.pl" --packages "$root" > "$top/said/until.txt" || code=$?
if [ $code -gt 1 ]; then echo "FAIL the packages' README.md couldn't be looked at" >&2; bad=1
elif [ $code = 1 ]; then
  if [ -n "${DAY:-}" ]; then word=FAIL bad=1; else word=OPEN; fi
  sed "s/^/$word true only before the day: /" "$top/said/until.txt"
fi

if [ -n "${RELEASE:-}" ]; then
  [ $bad = 0 ] || exit 1
  cp "$top/said/record.txt" "$RELEASE/record.txt"; git -C "$root" rev-parse HEAD > "$RELEASE/commit.txt"; echo "ok   the record of it: $RELEASE/record.txt and commit.txt"; exit 0
fi
# The second number. The app has one package of each kind: a window's, a page's, a server's and a game's.
mkdir -p "$top/app/src"; cd "$top/app"
# installs <log> <command of velt …>: with the home that was empty.
installs() { VELT_HOME=$top/home quiet "$@"; }
perl "$root/scripts/publish/moving-app.pl" "$first" > package.velt
echo 'import { vec3 } from "velvet/math"; function main() { console.log(vec3(1.0, 2.0, 3.0).y); }' > src/main.velt
installs app-first install
(cd "$top/source" && sed -i.bak "s/^  version: \"$first\"/  version: \"$second\"/" velt.workspace.velt && libraries "$second" && quiet publish-second publish --workspace)
echo "ok   all published again as $second"
# <number>: whether the lock has all of Velvet's packages at that one.
all_at() { perl "$root/scripts/publish/locked.pl" velt.lock.json "$1"; }
installs app-again install
all_at "$first" || { echo "FAIL an install moved a locked app by itself" >&2; bad=1; }
installs app-update update
if all_at "$second" && installs app-run run && grep -qx 2 "$top/said/app-run.txt"; then echo "ok   velt update: nothing stays at $first"
else echo "FAIL velt update leaves something at $first" >&2; bad=1; fi
exit $bad
