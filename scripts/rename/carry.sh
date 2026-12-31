#!/usr/bin/env bash
# scripts/rename/carry.sh [--go-on]: carries the branch that one is on over to the new names, in its folder, with everything committed:
#   git fetch origin
#   git show origin/core/names:scripts/rename/carry.sh > ../carry.sh
#   bash ../carry.sh
# It merges the last commit with the old names, which may stop for a conflict as any merge does: settle it, commit, and call this with
# --go-on. Then it renames, and says in Git that the outcome has the renaming in it (its second parent), so that nothing of it is merged line by line.
# At last it merges the new names as they are now. It pushes nothing.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
new=${NEW_NAMES:-origin/core/names}
# "The packages are called velvet/x: by scripts/rename alone"
renamed=2b650372de76843a7482725475b7e9c389c1b225
[ -z "$(git status --porcelain --untracked-files=no)" ] || { echo "carry: commit first" >&2; exit 1; }
if [ "${1:-}" != --go-on ]; then
  git merge --no-edit "$renamed^" || { echo "carry: settle that, commit, and go on: bash ../carry.sh --go-on" >&2; exit 1; }
fi
git merge-base --is-ancestor "$renamed^" HEAD || { echo "carry: the last commit with the old names isn't merged yet: call it without --go-on" >&2; exit 1; }
if ! git merge-base --is-ancestor "$renamed" HEAD; then
  perl scripts/rename/rename.pl
  scripts/rename/after.sh > /dev/null
  git add -A
  # (Not a commit and a merge: this has both parents at once.)
  git reset -q --soft "$(git commit-tree "$(git write-tree)" -p HEAD -p "$renamed" -m "The packages are called velvet/x: by scripts/rename alone")"
fi
git merge --no-edit "$new" || { echo "carry: settle that and commit: it is the last step" >&2; exit 1; }
