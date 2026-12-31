#!/usr/bin/env bash
# scripts/web/mutate.sh <package> [text]: makes each break of scripts/web/<package>-mutations.txt (those with `text` in it) by itself, in a
# copy, and runs the browser test it names: that must fail. $JOBS (2) at once. `worker`: those that only a program in a worker notices
# (VELVET_WEB_MODE=worker), of all packages; each test's name begins with its package.
set -uo pipefail
[ "$#" -ge 1 ] || { echo "usage: scripts/web/mutate.sh <package> [text]" >&2; exit 2; }
here=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export here work package=$1
export VELT_WEB_GLUE=${VELT_WEB_GLUE:-$here/../toolchain/velt/crates/veltc/js/velt_web.mjs}
one() {
  local row=$1 copy test package=$package
  test=${row##*| }
  [ "$package" != worker ] || package=${test%%-*}
  [[ $test != *-leave.* ]] || export VELVET_WEB_LEAVE=1
  copy=$(mktemp -d "$work/XXXXXX")
  (cd "$here" && tar cf - --exclude=target --exclude=node_modules velt.workspace.velt velt.lock.json scripts apps/web packages/{platform,text,golden,a11y,gpu,core,layout,reactive,scene,threads,files,media,sound,"$package"}) | tar xf - -C "$copy"
  ROW=$row perl -e '
    my ($file, $old, $new, $test) = map { s/^\s+|\s+$//gr } split / \|(?= |$)/, $ENV{ROW};
    open(my $in, "<", "$ARGV[0]/$file") or die "STALE no $file\n"; local $/; my $text = <$in>; close $in;
    my $n = () = $text =~ /\Q$old\E/g; die "STALE ($n times) $file: $old\n" if $n != 1;
    $text =~ s/\Q$old\E/$new/; open(my $out, ">", "$ARGV[0]/$file"); print $out $text;' "$copy" || return 1
  local said failed
  if said=$(WEB_BROWSER_TEST=1 WEB_TEST_FILES="$test" LIMIT="${LIMIT:-15}" "$copy/scripts/web-package-test.sh" "$package" 2>&1); then
    echo "MISSED $row"; return 1
  fi
  failed=$(grep -E '^FAILED|deadline|error:' <<<"$said" | head -1 | cut -c1-150)
  echo "noticed ${row:0:110} -> ${failed:-$(tail -1 <<<"$said")}"
  rm -rf "$copy"
}
export -f one
grep -v '^#' "$here/scripts/web/$package-mutations.txt" | grep -F -- "${2:-}" | tr '\n' '\0' | xargs -0 -P "${JOBS:-2}" -n 1 bash -c 'one "$1"' _
