#!/usr/bin/env bash
# scripts/rename/carry-3d.sh [--go-on]: carries the branch that one is on over to velvet/3d and packages/3d, in its folder, with everything committed:
#   git fetch origin
#   git show origin/main:scripts/rename/carry-3d.sh > ../carry-3d.sh
#   bash ../carry-3d.sh
# It merges the last commit with the old name, which may stop for a conflict as any merge does: settle it, commit, and call this with --go-on.
# Then it renames by rename-3d.pl, and says in Git that the outcome has the renaming in it (its second parent), so that nothing of it is merged line
# by line. At last it merges $NEW_NAMES (origin/main) as it is now. It pushes nothing.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
new=${NEW_NAMES:-origin/main}
said() { git log --fixed-strings --grep="$1" --format=%H "$new" | tail -1; }
named=$(said "The 3D packages are called velvet/3d: by scripts/rename alone")
moved=$(said "The 3D engine lies in packages/3d: by scripts/rename alone")
[ -n "$named" ] && [ -n "$moved" ] || { echo "carry-3d: $new hasn't the new name yet" >&2; exit 1; }
[ -z "$(git status --porcelain --untracked-files=no)" ] || { echo "carry-3d: commit first" >&2; exit 1; }
if [ "${1:-}" != --go-on ]; then
  git merge --no-edit "$named^" || { echo "carry-3d: settle that, commit, and go on: bash ../carry-3d.sh --go-on" >&2; exit 1; }
fi
git merge-base --is-ancestor "$named^" HEAD || { echo "carry-3d: the last commit with the old name isn't merged yet: call it without --go-on" >&2; exit 1; }
if ! git merge-base --is-ancestor "$moved" HEAD; then
  before=$(git rev-parse HEAD)
  perl scripts/rename/rename-3d.pl
  git add -A && git commit -q --no-verify -m "on its way"
  perl scripts/rename/rename-3d.pl --folder
  scripts/rename/after.sh > /dev/null
  git add -A
  # (Not a commit and a merge: this has both parents at once.)
  git reset -q --soft "$(git commit-tree "$(git write-tree)" -p "$before" -p "$moved" -m "The 3D engine is velvet/3d and lies in packages/3d: by scripts/rename alone")"
fi
git merge --no-edit "$new" || { echo "carry-3d: settle that and commit: it is the last step" >&2; exit 1; }
