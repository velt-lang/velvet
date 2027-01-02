#!/usr/bin/env bash
# scripts/memory.sh [runs]: what an empty window and hello take when they have drawn and nothing moves any more, in turns, each
# $runs (3) times: the median, and the least and the most, in MB. For comparing a round with the last one. One thing fails: an
# empty window that holds more than $BLOCKS (40) MB of the card's memory. wgpu then took its large blocks, 64 MB and more at once,
# though Velvet asks for small ones: the library doesn't heed it (docs/wgpu-native.md), and nothing but the memory shows that.
#   PSS       its memory, what it shares with others counted in parts
#   private   of that what only it has; written: what of it can't be read from a file again
#   blocks    the card's memory it holds, as far as the driver tells: on Intel and AMD by the kernel, on NVIDIA by nvidia-smi;
#             of a software Vulkan the pieces it has mapped, which are in PSS as far as they were written
# "first start" is one with an empty cache of shaders, once: the driver compiles them all then.
# It opens windows for some seconds each, on Linux in a server that nobody sees when no display is there. Other systems
# need a way of their own to ask: `look` for one process, and it is to be added there. $LIMIT (60) s for a run to come to rest.
set -uo pipefail
cd "$(dirname "$0")/.."; source scripts/env.sh
runs=${1:-3}
unset VELVET_GPU VELVET_DISPLAY
# look <pid>: "PSS private written blocks" in KB, blocks -1 when nobody tells.
case "$(uname -s)" in
  Linux)
    look() {
      perl -e '
        my $p = shift; my %k;
        open my $f, "<", "/proc/$p/smaps_rollup" or exit 1;
        /^(Pss|Private_Clean|Private_Dirty):\s+(\d+)/ and $k{$1} = $2 while <$f>;
        exit 1 if !defined $k{Pss};
        my ($blocks, %seen) = (-1);
        for (glob "/proc/$p/fdinfo/*") {
          open my $i, "<", $_ or next; my $t = join "", <$i>;
          next if $t !~ /drm-client-id:\s*(\d+)/ || $seen{$1}++;
          $blocks = 0 if $blocks < 0; $blocks += $1 * ($2 eq "MiB" ? 1024 : 1) while $t =~ /^drm-resident-\S+:\s*(\d+) (KiB|MiB)/mg;
        }
        if ($blocks <= 0 && open my $n, "-|", "nvidia-smi --query-compute-apps=pid,used_memory --format=csv,noheader,nounits 2>/dev/null; nvidia-smi 2>/dev/null") {
          while (<$n>) { $blocks = $1 * 1024 if /^\s*$p,\s*(\d+)/ || /\s$p\s.*\s(\d+)MiB/ }
        }
        if ($blocks <= 0 && open my $m, "<", "/proc/$p/maps") {
          while (<$m>) { $blocks = ($blocks < 0 ? 0 : $blocks) + (hex($2) - hex($1)) / 1024 if /^(\w+)-(\w+) .*memfd:allocation/ }
        }
        print join(" ", $k{Pss}, $k{Private_Clean} + $k{Private_Dirty}, $k{Private_Dirty}, int $blocks), "\n"' "$1"
    }
    if [ -z "${WAYLAND_DISPLAY:-}${DISPLAY:-}" ]; then
      command -v xvfb-run > /dev/null || { echo "memory: no display, and no xvfb-run to make one" >&2; exit 2; }
      exec xvfb-run -a -s "-screen 0 1280x800x24 -noreset" "$PWD/scripts/memory.sh" "$@"
    fi ;;
  *) echo "memory: nobody has written yet how to ask $(uname -s) (look, in this file)" >&2; exit 2 ;;
esac
out=$(mktemp -d) || exit 1; app=
trap '[ -n "$app" ] && kill "$app" 2> /dev/null; rm -rf "$out"' EXIT
# (A release opens its own graphics library alone. With another one named the program is built without.)
how=(--release); if [ -n "${VELVET_WGPU_LIB:-}" ]; then how=(); echo "with the graphics library $VELVET_WGPU_LIB, and so not a release"; fi
scripts/limit.pl "${LIMIT_BUILD:-900}" velt build ${how[@]+"${how[@]}"} apps/hello/tools/memory.velt -o "$out/app" > "$out/build" 2>&1 || { tail -30 "$out/build"; exit 1; }
# one <what> <name>: starts it, waits until it has drawn and its memory stayed within 0.3 MB for 3 s, keeps a line.
one() {
  "$out/app" "$1" > "$out/says" 2> "$out/errors" & app=$!
  local end=$((SECONDS + ${LIMIT:-60})) least=0 most=0 calm=0 now pss
  while [ $calm -lt 12 ]; do
    if ! kill -0 "$app" 2> /dev/null || [ $SECONDS -ge $end ]; then
      echo "memory: $2 $(kill -0 "$app" 2> /dev/null && echo "didn't come to rest in ${LIMIT:-60} s" || echo "ended by itself")" >&2
      cat "$out/says" "$out/errors" >&2; exit 1
    fi
    sleep 0.25
    grep -q '^drawn' "$out/says" || continue
    now=$(look "$app") || continue
    pss=${now%% *}
    [ "$pss" -lt "$least" ] && least=$pss
    [ "$pss" -gt "$most" ] && most=$pss
    if [ $calm = 0 ] || [ $((most - least)) -gt 300 ]; then least=$pss most=$pss calm=0; fi
    calm=$((calm + 1))
  done
  echo "$2 $now" >> "$out/all"
  kill "$app"; wait "$app" 2> /dev/null; app=
}
for what in empty hello; do
  mkdir "$out/cache-$what"
  MESA_SHADER_CACHE_DIR=$out/cache-$what __GL_SHADER_DISK_CACHE_PATH=$out/cache-$what one "$what" "$what,first"
done
# (The caches are filled now, and used by the others.)
for ((i = 1; i <= runs; i++)); do
  for what in empty hello; do
    MESA_SHADER_CACHE_DIR=$out/cache-$what __GL_SHADER_DISK_CACHE_PATH=$out/cache-$what one "$what" "$what,later"
  done
done
echo "$(git log -1 --format='%h' 2> /dev/null), $(uname -sm), $([ -n "${WAYLAND_DISPLAY:-}" ] && echo Wayland || echo X11), $(sed 's/^drawn on //' "$out/says")"
perl -e '
  my (%v, @n, $empty); # (the blocks come last of the four)
  my $most = shift;
  while (<>) { my ($n, @k) = split; push @n, $n if !$v{$n}; push @{$v{$n}[$_]}, $k[$_] / 1024 for 0 .. 3 }
  printf "%-20s %22s %22s %22s %22s\n", "MB", "PSS", "private", "written", "blocks";
  for my $n (sort { ($a =~ /first/) <=> ($b =~ /first/) || $a cmp $b } @n) {
    my ($what, $when) = split /,/, $n;
    printf "%-20s", $what . ($when eq "first" ? ", first start" : "");
    for (@{$v{$n}}) {
      my @s = sort { $a <=> $b } @$_;
      $empty = $s[$#s / 2] if $n eq "empty,later";
      printf " %22s", $s[0] < 0 ? "not told" : @s == 1 ? sprintf("%.1f", $s[0]) : sprintf("%.1f (%.1f-%.1f)", $s[$#s / 2], $s[0], $s[-1]);
    }
    print "\n";
  }
  if ($empty < 0) { print "whether wgpu took small blocks: not told here\n" }
  elsif ($empty > $most) { printf "memory: an empty window holds %.1f MB of blocks, more than %s: wgpu did not take small ones\n", $empty, $most; exit 1 }
  ' "${BLOCKS:-40}" "$out/all"
