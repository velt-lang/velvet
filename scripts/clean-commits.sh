#!/usr/bin/env bash
# scripts/clean-commits.sh <branch> [<base>]: before a merge, takes out of a branch's own commits what doesn't
# belong in this repository: lines that name a tool as co-author or link to its sessions, and a tool as author. Trees,
# dates and the shape of the history stay; commits of <base> (origin/main) and older aren't touched. It moves the
# local branch only, and prints how to push it. Says what it would do with DRY=1. With `all` as <base> it goes
# back to the first commit; two branches cleaned that way still share the commits they shared.
set -euo pipefail
branch=${1:?usage: scripts/clean-commits.sh <branch> [<base>]}
base=${2:-origin/main}
if [ "$base" = all ]; then range=(); else range=(--not "$base"); fi
here=$(cd "$(dirname "$0")" && pwd)
name=$(git config user.name) email=$(git config user.email)
old=$(git rev-parse --verify "refs/heads/$branch")
# (A commit's new one is in the variable new_<commit>, and an array that may be empty is read with +: a Mac has bash 3.2 alone.)
now() { local v=new_$1; echo "${!v:-$1}"; }
lower() { printf %s "$1" | tr A-Z a-z; }
changed=0
while read -r c parents; do
  args=() moved=0
  for p in $parents; do
    args+=(-p "$(now "$p")")
    [ "$(now "$p")" = "$p" ] || moved=1
  done
  message=$(git log -1 --format=%B "$c")
  clean=$(printf '%s\n' "$message" | "$here/hooks/clean-message")
  IFS=$'\t' read -r an ae cn ce < <(git log -1 --format='%an%x09%ae%x09%cn%x09%ce' "$c")
  who=0
  if [[ $(lower "$an") =~ ^(claude|codex) || $ae == *@anthropic.com ]]; then an=$name ae=$email who=1; fi
  if [[ $(lower "$cn") =~ ^(claude|codex) || $ce == *@anthropic.com ]]; then cn=$name ce=$email who=1; fi
  if [ $moved = 0 ] && [ $who = 0 ] && [ "$clean" = "$message" ]; then continue; fi
  if [ $who = 1 ] || [ "$clean" != "$message" ]; then
    changed=$((changed + 1))
    [ -z "${DRY:-}" ] || git log -1 --format='%h %s' "$c"
  fi
  made=$(printf '%s\n' "$clean" | GIT_AUTHOR_NAME=$an GIT_AUTHOR_EMAIL=$ae GIT_AUTHOR_DATE=$(git log -1 --format='%ad' --date=raw "$c") \
    GIT_COMMITTER_NAME=$cn GIT_COMMITTER_EMAIL=$ce GIT_COMMITTER_DATE=$(git log -1 --format='%cd' --date=raw "$c") \
    git commit-tree "$c^{tree}" ${args[@]+"${args[@]}"})
  eval "new_$c=\$made"
done < <(git rev-list --topo-order --reverse --parents "$old" ${range[@]+"${range[@]}"})
tip=$(now "$old")
[ "$(git rev-parse "$old^{tree}")" = "$(git rev-parse "$tip^{tree}")" ] || { echo "clean-commits: the files would differ: nothing done" >&2; exit 1; }
echo "clean-commits: $changed of $(git rev-list --count "$old" ${range[@]+"${range[@]}"}) commits of $branch"
if [ "$tip" = "$old" ] || [ -n "${DRY:-}" ]; then exit 0; fi
git update-ref -m "clean-commits" "refs/heads/$branch" "$tip" "$old"
echo "was $old, is $tip; then: git push --force-with-lease=$branch:$old origin $branch"
