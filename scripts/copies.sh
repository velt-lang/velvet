# scripts/copies.sh: the throwaway copies of the repo in which scripts/mutate.sh makes its breaks. To be sourced;
# $ROOT is the repo, and `work` makes $WORK, the one folder that anything here writes to or deletes from.

work() { WORK=$(mktemp -d "${TMPDIR:-/tmp}/velvet-copies.XXXXXX") && export WORK; }
# Deletes what this run made: $WORK, or something in it. Anything else is refused, and so is all when $WORK isn't a
# folder of `work`'s.
remove() {
  local p
  for p in "$@"; do
    case "${WORK:-}" in */velvet-copies.??????) ;; *) p= ;; esac
    case "$p" in
      */../* | */..) ;;
      "${WORK:-none}" | "${WORK:-none}"/?*) rm -rf -- "$p"; continue ;;
    esac
    echo "copies.sh: \"$p\" isn't this run's: not deleted" >&2
    return 1
  done
}
# What differs between the repo and the copy $1, but for what is built.
differs() { diff -rq -x target -x .git -x third_party "$ROOT" "$1" 2>&1; }
# Takes a copy that nobody uses, byte for byte as the repo, and says where it is. There are $JOBS (3) of them.
take() {
  local i=1 d
  until mkdir "$WORK/taken$i" 2> /dev/null; do i=$((i % ${JOBS:-3} + 1)); done
  d=$WORK/copy$i
  if [ -e "$d/clean" ]; then
    rm "$d/clean"
    [ -n "$(differs "$d/repo")" ] || { echo "$d"; return; }
  fi
  # It is new, or a test or somebody else changed more than the break in it, or in the repo.
  remove "$d" || return
  mkdir -p "$d/repo"
  rsync -a --exclude target --exclude .git --exclude third_party "$ROOT/" "$d/repo/"
  ln -s "$ROOT/third_party" "$d/repo/third_party"
  echo "$d"
}
# Gives the copy $1 back, with its file $2 as it was, and written now: so it is newer than what was built of the break.
give() {
  local built
  cat "$ROOT/$2" > "$1/repo/$2" && touch "$1/clean"
  # The tests' own programs, hundreds of MB, are others for each break.
  for built in "$1"/repo/{packages,apps}/*/target/velt/test/debug/*_test_*; do
    [ ! -e "$built" ] || remove "$built"
  done
  rmdir "$WORK/taken${1##*/copy}"
}
export -f remove differs take give
