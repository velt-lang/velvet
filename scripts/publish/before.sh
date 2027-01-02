#!/usr/bin/env bash
# scripts/publish/before.sh [--base <address>] <folder> <registry's address> <version>: on the day of publishing (docs/epics/E15-publish-day.md), before the first
# command that can't be taken back, and again before going on after a failure: whether this checkout, our release and what the registry has already are
# those of the last rehearsal, which left commit.txt and record.txt in the folder with the libraries; and that nothing here leads elsewhere.
# It publishes nothing and only reads. --base: a stand-in for our release on this machine.
set -euo pipefail
base=()
if [ "${1:-}" = --base ]; then base=(--base "$2"); shift 2; fi
[ $# = 3 ] || { echo "before: which folder, registry and version?" >&2; exit 2; }
[ -d "$1" ] || { echo "before: no folder $1" >&2; exit 2; }
folder=$(cd "$1" && pwd) registry=$2 version=$3
here=$(cd "$(dirname "$0")" && pwd)
cd "$here/../.."
bad=0
no() { echo "NO   $*" >&2; bad=1; }
# (Names alone: one of them holds a registry's token.)
names=$(env | sed -n 's/^\(VELT_[A-Z_]*\)=.*/\1/p' | sort | tr '\n' ' ')
[ -z "$names" ] || no "set here: $names: begin in a new terminal"
# What is in force from a folder above, and what lies here.
# (Under apps/ scripts/env.sh keeps a local file for the apps, which are never published: it has no force over packages/.)
[ ! -e package.local.velt ] || no "package.local.velt is in force here"
above=$PWD
while [ "$(dirname "$above")" != "$above" ]; do
  above=$(dirname "$above")
  for file in package.local.velt velt.workspace.velt; do [ ! -e "$above/$file" ] || no "$above/$file is in force here"; done
done
perl "$here/no-other-registry.pl" packages velt.workspace.velt || no "something here leads elsewhere"
# (`velt publish` itself makes the records of the C headers, in the packages with C.)
# (What git says is taken first: a git that fails says nothing either, and that is no clean checkout.)
if ! status=$(git status --short); then no "git can't say how this checkout is"; fi
changed=$(grep -vE '^(\?\? packages/[a-z0-9-]+/c-headers\.json)?$' <<< "$status" || true)
[ -z "$changed" ] || no "this checkout isn't the commit as it is: $changed"
if [ -s "$folder/commit.txt" ] && [ -s "$folder/record.txt" ]; then
  head=$(git rev-parse HEAD) || head='no commit'
  [ "$head" = "$(cat "$folder/commit.txt")" ] || no "this is $head, and the last rehearsal had $(cat "$folder/commit.txt")"
  perl "$here/record.pl" --against "$folder/record.txt" --partial "$registry" "$version" || no "what $registry has isn't what was rehearsed"
else no "the last rehearsal left no commit.txt and record.txt in $folder"; fi
grep -q "^  version: \"$version\"," velt.workspace.velt || no "velt.workspace.velt has another number than $version"
perl "$here/released.pl" ${base[@]+"${base[@]}"} . "$version" "$folder" || no "our release isn't what was made"
[ $bad = 0 ] && echo "ok   all is as it was rehearsed"
exit $bad
