#!/usr/bin/env bash
# scripts/round-cost.sh <worktree A> <worktree B>: what 3D costs in B against A, on the card and on the processor. A is the
# last main, B the round to come. Both are built with this checkout's packages/3d/bench/round.velt and run in turns,
# A B, B A, …, $PAIRS (6) times each, so that a machine that gets warm counts for both alike. Nothing else should run
# beside it; with VELVET_FIRST=1 it goes before all who wait for a place.
# (A main from before the engine was called velvet/3d has it in packages/scene3d, by that name.)
#
# The table has the medians of the runs. "spread": how far apart the middle half of A's own runs lies; a difference below it says
# nothing. What is more than $MOST (3) % dearer is marked: the owner is asked before such a round is published. Exit 3 then.
set -uo pipefail
engine() { if [ -f "$1/packages/3d/package.velt" ]; then echo 3d; elif [ -f "$1/packages/scene3d/package.velt" ]; then echo scene3d; else return 1; fi; }
if [ $# != 2 ] || ! engine "$1" > /dev/null || ! engine "$2" > /dev/null; then
  echo "usage: scripts/round-cost.sh <worktree A, the last main> <worktree B, the round to come>" >&2; exit 2
fi
A=$(cd "$1" && pwd); B=$(cd "$2" && pwd)
cd "$(dirname "$0")/.."; source scripts/env.sh
root=$PWD; now=bench/round_cost_now.velt; benchA=packages/$(engine "$A")/$now; benchB=packages/$(engine "$B")/$now
out=$(mktemp -d) || exit 1
trap 'rm -f "$A/$benchA" "$B/$benchB"; rm -rf "$out"' EXIT
for s in A B; do
  bench=bench$s; bench=${!bench}
  sed "s#\"velvet/3d#\"velvet/$(engine "${!s}")#" packages/3d/bench/round.velt > "${!s}/$bench"
  echo "$s: $(git -C "${!s}" log -1 --format='%h %s' | cut -c1-100)"
  (cd "${!s}" && "$root/scripts/limit.pl" "${LIMIT:-400}" velt build --release --backend cranelift "$bench" -o "$out/$s") \
    > "$out/build" 2>&1 || { tail -30 "$out/build"; exit 1; }
done
export out PAIRS=${PAIRS:-6} MOST=${MOST:-3}
# All runs in one of the machine's places, or others would come in between.
scripts/limit.pl "${LIMIT:-900}" bash -c '
  for ((i = 1; i <= PAIRS; i++)); do
    order="A B"; [ $((i % 2)) = 0 ] && order="B A"
    for s in $order; do
      "$out/$s" > "$out/one" 2>&1 || { cat "$out/one"; exit 1; }
      sed "s/^/$s | /" "$out/one" >> "$out/runs"
    done
  done' || exit 1
echo "$(uname -sm), $(date -u '+%Y-%m-%d %H:%MZ'), load $(uptime | sed 's/.*averages*: //'), $PAIRS runs each"
perl -e '
  my (%t, @names);
  while (<>) {
    chomp; my ($s, $name, @ms) = split /\s*\|\s*/; next if @ms != 2;
    push @names, $name if !$t{$name};
    push @{$t{$name}{$_}{$s}}, $ms[$_] for grep { $ms[$_] ne "-" } 0, 1;
    $t{$name}{seen} = 1;
  }
  die "round-cost: the bench said nothing\n" if !@names;
  sub at {
    my ($q, @v) = @_; @v = sort { $a <=> $b } @v;
    my $k = $#v * $q; my $i = int $k; my $next = $v[$i + 1] // $v[$i];
    return $v[$i] + ($k - $i) * ($next - $v[$i]);
  }
  my $dear = 0;
  for my $k (1, 0) {
    printf "\n%-36s %9s %9s %8s %8s\n", ("processor, ms", "card, all passes, ms")[$k], "A", "B", "B to A", "spread";
    for my $name (@names) {
      my @a = @{$t{$name}{$k}{A} // []}; my @b = @{$t{$name}{$k}{B} // []};
      if (!@a || !@b) { printf "%-36s not measured\n", $name; next }
      my ($x, $y) = (at(0.5, @a), at(0.5, @b));
      my ($more, $spread) = (100 * ($y / $x - 1), 100 * (at(0.75, @a) - at(0.25, @a)) / $x);
      my $over = $more > $ENV{MOST}; $dear++ if $over;
      printf "%-36s %9.3f %9.3f %+7.1f%% %7.1f%%%s\n", $name, $x, $y, $more, $spread,
        !$over ? "" : $more > $spread ? "  <- dearer" : "  <- dearer, but within the spread: measure again";
    }
  }
  print "\n", $dear ? "$dear more than $ENV{MOST} % dearer: ask before publishing.\n" : "Nothing is more than $ENV{MOST} % dearer.\n";
  exit($dear ? 3 : 0);
' "$out/runs"
