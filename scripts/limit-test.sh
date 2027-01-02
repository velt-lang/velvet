#!/usr/bin/env bash
# scripts/limit-test.sh [file]: what limit.pl promises, on every system: its limits of time and memory end all that a
# command started, nothing it started is there when it ended, and an ordinary command is left alone. `file`: another
# limit.pl to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; limit=${1:-scripts/limit.pl}
work=$(mktemp -d) || exit 1; trap 'rm -rf "$work"' EXIT
bad=0
# <name> <exit code wanted> <what it says, a pattern> <command …>, with 200 MB for each program.
is() {
  local name=$1 code=$2 says=$3; shift 3
  VELVET_MEMORY=0.2 "$@" > "$work/out" 2>&1; local got=$?
  if [ $got = "$code" ] && { [ -z "$says" ] || grep -qE "$says" "$work/out"; }; then echo "ok   $name"; else echo "FAIL $name: exit $got, not $code"; cat "$work/out"; bad=1; fi
}
# Takes so many MB, a child of a child, and keeps them for some seconds. (It writes to all of it again and again: what lies still a
# Mac that is short of memory presses together, and `ps` counts it no more.)
takes='sh -c "perl -e '\''\$x = q(x) x (shift() * 1048576); print qq(has them\n); \$n = length(\$x) / 4096; for (\$e = time + shift; time < \$e; select(undef, undef, undef, 0.1)) { substr(\$x, \$_ * 4096, 1) = q(y) for 0 .. \$n - 1 }'\'' $0 $1; exit \$?"'
is "a program that takes too much is ended" 125 'too large: [23][0-9]+ MB \(.*perl' perl "$limit" 40 sh -c "$takes" 300 30
is "one below the limit isn't" 0 'has them' perl "$limit" 40 sh -c "$takes" 50 4
# The Mac's tests of velvet/files need more for a moment, and nobody else's.
if [ "$(uname -s)" = Darwin ]; then
  uses='perl -e '\''$x = q(x) x (2000 * 1048576); $n = length($x) / 4096; for ($e = time + shift; time < $e;) { substr($x, $_ * 4096, 8) = pack(q(d), rand) for 0 .. $n - 1 } print qq(has them\n)'\'' $0; exit $?'
  is "velvet/files' tests may take 2 GB" 0 'has them' env -u VELVET_MEMORY perl "$limit" 60 sh -c "$uses" 6 test -p velvet/files
  mkdir -p "$work/packages/files" "$work/packages/file"; own=$(cd "$(dirname "$limit")" && pwd)/${limit##*/}
  is "also when they are started in its folder" 0 'has them' env -u VELVET_MEMORY sh -c 'cd "$0" && exec perl "$@"' "$work/packages/files" "$own" 60 sh -c "$uses" 6 test
  is "in another package's folder they may not" 125 'too large' env -u VELVET_MEMORY sh -c 'cd "$0" && exec perl "$@"' "$work/packages/file" "$own" 60 sh -c "$uses" 20 test
  is "another package's may not" 125 'too large' env -u VELVET_MEMORY perl "$limit" 60 sh -c "$uses" 20 test -p velvet-file
fi
is "a command's exit code comes through" 7 '' perl "$limit" 40 sh -c 'exit 7'
is "also to a caller that ignores its children's ends" 7 '' perl -e '$SIG{CHLD} = "IGNORE"; exec @ARGV' perl "$limit" 5 sh -c 'exit 7'
is "a command hears that nobody reads it" 0 '^pipe: (DEFAULT)?$' perl "$limit" 9 perl -e 'print "pipe: ", $SIG{PIPE} // "", "\n"'
# On Windows a child of a program that isn't Git Bash's own is the one that would stay.
case "$(uname -s)" in
  MINGW*|MSYS*)
    # What Windows keeps for the program itself: 1 and 0 is full speed, asked for; 0 and 0 is as Windows likes. (It asks until it is so.)
    cat > "$work/speed.ps1" << 'END'
param([string]$wanted, [double]$seconds)
Add-Type -TypeDefinition 'using System; using System.Runtime.InteropServices; public static class Speed {
  [StructLayout(LayoutKind.Sequential)] public struct State { public uint Version, Control, Of; }
  [DllImport("kernel32")] public static extern IntPtr GetCurrentProcess();
  [DllImport("kernel32")] public static extern bool GetProcessInformation(IntPtr p, int what, ref State s, int size); }'
$s = New-Object Speed+State; $s.Version = 1
$end = (Get-Date).AddSeconds($seconds)
do {
  $known = [Speed]::GetProcessInformation([Speed]::GetCurrentProcess(), 4, [ref]$s, 12)
  $is = "$known $($s.Control) $($s.Of)"
} while ($is -ne $wanted -and (Get-Date) -lt $end -and $(Start-Sleep -Milliseconds 50; $true))
"speed: $is"
END
    speed() { powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$work/speed.ps1")" "$@"; }
    export -f speed; export work
    is "what it starts runs at full speed" 0 '^speed: True 1 0' env VELVET_MEMORY=1 perl "$limit" 40 bash -c 'speed "True 1 0" 20'
    is "but not with VELVET_FULL_SPEED=0" 0 '^speed: True 0 0' env VELVET_MEMORY=1 VELVET_FULL_SPEED=0 perl "$limit" 40 bash -c 'speed "True 1 0" 3'
    name=velvet-limit-$$.exe; cp /c/Windows/System32/PING.EXE "$work/$name"
    printf '"%s" -n 40 127.0.0.1\r\n' "$(cygpath -w "$work/$name")" > "$work/run.cmd"
    is "the time's end ends all" 124 'killed after 3s' perl "$limit" 3 cmd.exe /d /c "$(cygpath -w "$work/run.cmd")"
    left() { MSYS_NO_PATHCONV=1 tasklist /FI "IMAGENAME eq $name" | grep -q "$name"; }
    grep -q 127.0.0.1 "$work/out" || { echo "FAIL the child never ran"; cat "$work/out"; bad=1; }
    end() { MSYS_NO_PATHCONV=1 taskkill /F /IM "$name" > /dev/null 2>&1; } ;;
  *)
    # ps puts brackets round the name of a program that is ending; a compiler's may be large then too.
    # (Copies: what is in the brackets is the file's own name, and a link to perl would end as a large perl.)
    cp "$(command -v perl)" "$work/veltc"; cp "$work/veltc" "$work/velt-compile"
    ln -s "$work/veltc" "$work/(veltc)"
    is "a compiler that is ending is known as one" 0 'has them' perl "$limit" 40 "$work/(veltc)" -e '$x = q(x) x (300 * 1048576); print qq(has them\n); sleep 4'
    is "so is a program that a compiler is just starting" 0 'has them' perl "$limit" 40 "$work/velt-compile" -e '$x = q(x) x (300 * 1048576); print qq(has them\n); sleep 4'
    cp "$work/veltc" "$work/opt"
    is "so is LLVM's own" 0 'has them' perl "$limit" 40 "$work/opt" -e '$x = q(x) x (300 * 1048576); print qq(has them\n); sleep 4'
    is "but one that takes more than a compiler may is ended" 125 'too large: [0-9]+ MB \(.*veltc' env VELVET_COMPILER_MEMORY=0.25 perl "$limit" 40 "$work/(veltc)" -e '$x = q(x) x (300 * 1048576); sleep 30'
    is "the time's end ends all" 124 'killed after 3s' perl "$limit" 3 sh -c 'sleep 40 & echo $! > "$0"; wait' "$work/pid"
    left() { kill -0 "$(cat "$work/pid")" 2> /dev/null; }
    end() { kill "$(cat "$work/pid")"; } ;;
esac
gone() {
  for _ in 1 2 3 4 5 6 7 8 9 10; do left || break; sleep 0.2; done
  if left; then echo "FAIL $1"; bad=1; end; else echo "ok   none outlived it"; fi
}
gone "a child outlived it"
# Windows' own part of it (limit-windows.cs) doesn't look at that yet.
case "$(uname -s)" in MINGW*|MSYS*) exit $bad ;; esac
is "what a command leaves behind is named and ended" 126 'left running: [0-9]+, for [0-9:]+, sleep 60$' perl "$limit" 40 sh -c 'sleep 60 & echo $! > "$0"' "$work/pid"
gone "a program that a command left outlived it"
is "also when the command failed" 126 'left running' perl "$limit" 40 sh -c 'sleep 60 & echo $! > "$0"; exit 7' "$work/pid"
gone "a program that a failed command left outlived it"
is "one that ends within the second is well" 0 '' perl "$limit" 40 sh -c 'sleep 0.5 &'
exit $bad
