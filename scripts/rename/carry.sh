#!/usr/bin/env bash
# scripts/rename/carry.sh [--go-on]: carries the branch that one is on over to the new names. Get this folder first, without a commit:
#   git fetch origin && git checkout origin/core/names -- scripts/rename && git reset -q scripts/rename
#   scripts/rename/carry.sh
# It merges the last commit with the old names, which may stop for a conflict as any merge does: settle it, commit, and call this with
# --go-on. Then it renames, and says in Git that the outcome has the renaming in it (its second parent), so that nothing of it is merged line by line.
# At last it merges the new names as they are now. It pushes nothing.
set -euo pipefail
cd "$(dirname "$0")/../.."
new=${NEW_NAMES:-origin/core/names}
renamed=$(git log --first-parent --format=%H --grep='by scripts/rename alone' -1 "$new")
[ -n "$renamed" ] || { echo "carry: $new has no commit of the renaming" >&2; exit 1; }
if [ "${1:-}" != --go-on ]; then
  here=$(mktemp -d); cp -R scripts/rename "$here/"; trap 'rm -rf "$here"' EXIT
  rm -r scripts/rename
  git merge --no-edit "$renamed^" || { echo "carry: settle that, commit, and go on: scripts/rename/carry.sh --go-on" >&2; exit 1; }
fi
perl scripts/rename/rename.pl
scripts/rename/after.sh > /dev/null
git add -A
git commit -q -m "The packages are called velvet/x: by scripts/rename alone"
git reset -q --soft "$(git commit-tree "HEAD^{tree}" -p HEAD^ -p "$renamed" -m "The packages are called velvet/x: by scripts/rename alone")"
git merge --no-edit "$new" || { echo "carry: settle that and commit: it is the last step" >&2; exit 1; }
