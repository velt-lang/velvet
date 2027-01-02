#!/usr/bin/env bash
# scripts/web/page-mutate.sh <a folder that scripts/web-app.sh made> [steps.mjs] [rows.txt]: makes each break of page-mutations.txt in a copy of that
# folder, and opens it with loading-steps.mjs, which must fail then; unchanged it must pass. ("\n" in a row is a new line, "\|" a "|".) With other
# steps and rows for another page: scripts/web/router-page.sh's, say, with router-steps.mjs and router-page-mutations.txt.
set -uo pipefail
[ $# -ge 1 ] && [ $# -le 3 ] && [ -f "$1/program.wasm" ] || { echo "usage: scripts/web/page-mutate.sh <a page's folder> [steps.mjs] [rows.txt]" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd); from=$(cd "$1" && pwd)
steps=${2:-$here/loading-steps.mjs}; rows=${3:-$here/page-mutations.txt}
[ -f "$steps" ] && [ -f "$rows" ] || { echo "page-mutate: no $steps or no $rows" >&2; exit 2; }
steps=$(cd "$(dirname "$steps")" && pwd)/$(basename "$steps")
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
opens() { LIMIT=${LIMIT:-20} node "$here/app-test.mjs" "$1" "$steps" > "$work/said" 2>&1; }
opens "$from" || { cat "$work/said"; echo "page-mutate: it fails unchanged"; exit 1; }
bad=0
while IFS= read -r row; do
  [ -n "$row" ] && [ "${row:0:1}" != "#" ] || continue
  copy=$(mktemp -d "$work/XXXXXX") || exit 1; cp -R "$from/." "$copy/"
  ROW=$row perl -e '
    my ($file, $old, $new) = map { s/^\s+|\s+$//gr } split / \|(?= |$)/, $ENV{ROW}, -1;
    for ($old, $new) { s/\\n/\n/g; s/\\\|/|/g }
    open(my $in, "<", "$ARGV[0]/$file") or die "STALE no $file\n"; local $/; my $text = <$in>; close $in;
    my $n = () = $text =~ /\Q$old\E/g; die "STALE ($n times) $file: $old\n" if $n != 1;
    $text =~ s/\Q$old\E/$new/; open(my $out, ">", "$ARGV[0]/$file"); print $out $text;' "$copy" || { bad=1; continue; }
  if opens "$copy"; then echo "MISSED $row"; bad=1
  else echo "noticed ${row:0:90} -> $(grep -m1 -E '^FAIL|deadline' "$work/said" | cut -c1-120)"; fi
done < "$rows"
exit $bad
