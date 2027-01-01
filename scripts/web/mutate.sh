#!/usr/bin/env bash
# scripts/web/mutate.sh <package> [text]: makes each break of scripts/web/<package>-mutations.txt (those with `text` in it) by itself, in a
# copy, and runs the browser test it names: that must fail. $JOBS (2) at once, each for $LIMIT (15) seconds. Each of these tests runs unbroken
# first, in such a copy and with the same limit: what is missing in the copy, or is only slow, would make every break "noticed" and says nothing.
# The breaks of a test that doesn't come through are left out, and named.
# (A row may name its test by its path from the root, which says where it lies, or by its name alone.)
set -uo pipefail
[ "$#" -ge 1 ] || { echo "usage: scripts/web/mutate.sh <package> [text]" >&2; exit 2; }
here=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export here work package=$1
export LIMIT=${LIMIT:-15}
# What the runner of these tests needs of the repository, in $1.
copy_to() {
  (cd "$here" && tar cf - --exclude=target --exclude=node_modules velt.workspace.velt velt.lock.json scripts apps/web packages/{platform,text,golden,a11y,app,core,gpu,native,layout,reactive,router,scene,threads,files,media,sound,wasm,native-router,"$package"}) | tar xf - -C "$1"
}
one() {
  local row=$1 copy test
  test=${row##*| }
  copy=$(mktemp -d "$work/XXXXXX")
  copy_to "$copy"
  ROW=$row perl -e '
    my ($file, $old, $new, $test) = map { s/^\s+|\s+$//gr } split / \|(?= |$)/, $ENV{ROW};
    open(my $in, "<", "$ARGV[0]/$file") or die "STALE no $file\n"; local $/; my $text = <$in>; close $in;
    my $n = () = $text =~ /\Q$old\E/g; die "STALE ($n times) $file: $old\n" if $n != 1;
    $text =~ s/\Q$old\E/$new/; open(my $out, ">", "$ARGV[0]/$file"); print $out $text;' "$copy" || return 1
  local said failed
  if said=$(WEB_BROWSER_TEST=1 WEB_TEST_FILES="${test##*/}" "$copy/scripts/web-package-test.sh" "$package" 2>&1); then
    echo "MISSED $row"; return 1
  fi
  # (What doesn't build proves nothing.)
  if ! grep -qE '^(ok|FAILED) ' <<<"$said" && grep -E '\.velt:[0-9]+:[0-9]+: error:' <<<"$said" | head -1 | cut -c1-250 | sed "s#^#UNBUILT ${row%% |*}: #" | grep .; then return 1; fi
  failed=$(grep -E '^FAILED|deadline|left the page|error:' <<<"$said" | head -1 | cut -c1-150)
  echo "noticed ${row:0:110} -> ${failed:-$(tail -1 <<<"$said")}"
  rm -rf "$copy"
}
export -f one copy_to
rows=$(grep -v '^#' "$here/scripts/web/$package-mutations.txt" | grep -F -- "${2:-}") || { echo "mutate: no such break" >&2; exit 2; }
bad=0
unbroken=$work/unbroken; mkdir "$unbroken"; copy_to "$unbroken"
for test in $(sed 's/.*| //' <<<"$rows" | sort -u); do
  said=$(WEB_BROWSER_TEST=1 WEB_TEST_FILES="${test##*/}" "$unbroken/scripts/web-package-test.sh" "$package" 2>&1) && continue
  bad=1
  echo "KNOWN $test fails unbroken, with a limit of $LIMIT s: $(grep -E '^FAILED|deadline|error:|cannot ' <<<"$said" | head -1 | cut -c1-150)"
  grep -F -- "| $test" <<<"$rows" | sed 's/^/UNTRIED /'
  rows=$(grep -vF -- "| $test" <<<"$rows")
done
[ -n "$rows" ] || exit 1
tr '\n' '\0' <<<"$rows" | xargs -0 -P "${JOBS:-2}" -n 1 bash -c 'one "$1"' _ || bad=1
exit $bad
