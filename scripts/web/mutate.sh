#!/usr/bin/env bash
# scripts/web/mutate.sh <package> [text]: makes each break of scripts/web/<package>-mutations.txt (those with `text` in it) by itself, in a
# copy, and runs the browser test it names: that must fail. $JOBS (2) at once, each for $LIMIT (15) seconds. Each of these tests runs unbroken
# first, in a copy and with the same limit: a program that doesn't end in time counts as "noticed", and where it is only slow that says nothing. The breaks
# of a test that doesn't come through are left out, and named.
# A run that fails without a failed test, a program that fell or a deadline proves nothing either (no page was opened): UNRUN, and it is red.
# $WEB_ROWS: another list of breaks (mutate-test.sh).
# (A row may name its test by its path from the root, which says where it lies, or by its name alone.)
set -uo pipefail
[ "$#" -ge 1 ] || { echo "usage: scripts/web/mutate.sh <package> [text]" >&2; exit 2; }
here=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d) || exit 1
trap 'rm -rf "$work"' EXIT
export here work package=$1
export LIMIT=${LIMIT:-15}
# What a test needs of the repository, in a folder of its own.
copied() {
  (cd "$here" && tar cf - --exclude=target --exclude=node_modules velt.workspace.velt velt.lock.json scripts apps/web packages/{platform,text,golden,a11y,app,core,gpu,native,native-router,layout,reactive,router,scene,threads,files,media,sound,wasm,"$package"}) | tar xf - -C "$1"
}
# <copy> <test>: what it says, and whether it passes. A script is run as it is: it asks for no browser. (gpu's compares a header with the page's half.)
tested() {
  case $2 in
    *.sh) "$1/$2" 2>&1 ;;
    *) WEB_BROWSER_TEST=1 WEB_TEST_FILES="${2##*/}" "$1/scripts/web-package-test.sh" "$package" 2>&1 ;;
  esac
}
one() {
  local row=$1 copy test
  test=${row##*| }
  copy=$(mktemp -d "$work/XXXXXX") || exit 1
  copied "$copy"
  ROW=$row perl -e '
    my ($file, $old, $new, $test) = map { s/^\s+|\s+$//gr } split / \|(?= |$)/, $ENV{ROW};
    open(my $in, "<", "$ARGV[0]/$file") or die "STALE no $file\n"; local $/; my $text = <$in>; close $in;
    my $n = () = $text =~ /\Q$old\E/g; die "STALE ($n times) $file: $old\n" if $n != 1;
    $text =~ s/\Q$old\E/$new/; open(my $out, ">", "$ARGV[0]/$file"); print $out $text;' "$copy" || return 1
  local said failed
  if said=$(tested "$copy" "$test"); then
    echo "MISSED $row"; return 1
  fi
  # (What doesn't build proves nothing.)
  if ! grep -qE '^(ok|FAILED) ' <<<"$said" && grep -E '\.velt:[0-9]+:[0-9]+: error:' <<<"$said" | head -1 | cut -c1-250 | sed "s#^#UNBUILT ${row%% |*}: #" | grep .; then return 1; fi
  failed=$(grep -E '^FAILED|deadline|left the page|web-test: no test result|error:' <<<"$said" | head -1 | cut -c1-150)
  # (A script says in its own words what is wrong, and nothing of a browser can have gone wrong in it.)
  case $test in *.sh) failed=$(head -1 <<<"$said" | cut -c1-150) ;; esac
  if [ -z "$failed" ]; then echo "UNRUN $row: $(tail -5 <<<"$said" | tr '\n' ' ' | cut -c1-300)"; return 1; fi
  echo "noticed ${row:0:110} -> $failed"
  rm -rf "$copy"
}
export -f one copied tested
rows=$(grep -v '^#' "${WEB_ROWS:-$here/scripts/web/$package-mutations.txt}" | grep -F -- "${2:-}") || { echo "mutate: no such break" >&2; exit 2; }
bad=0
# (Unbroken in a copy too, which may lack what the repository has.)
mkdir "$work/whole" && copied "$work/whole"
for test in $(sed 's/.*| //' <<<"$rows" | sort -u); do
  said=$(tested "$work/whole" "$test") && continue
  bad=1
  echo "KNOWN $test fails unbroken, with a limit of $LIMIT s: $(grep -E '^FAILED|deadline|error:' <<<"$said" | head -1 | cut -c1-150)"
  grep -F -- "| $test" <<<"$rows" | sed 's/^/UNTRIED /'
  rows=$(grep -vF -- "| $test" <<<"$rows")
done
[ -n "$rows" ] || exit 1
tr '\n' '\0' <<<"$rows" | xargs -0 -P "${JOBS:-2}" -n 1 bash -c 'one "$1"' _ || bad=1
exit $bad
