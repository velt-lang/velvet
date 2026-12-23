#!/usr/bin/env bash
# scripts/limit-test.sh [file]: what limit.pl promises, on every system: its limits of time and memory end all that a
# command started, and an ordinary command is left alone. `file`: another limit.pl to look at.
set -uo pipefail
cd "$(dirname "$0")/.."; limit=${1:-scripts/limit.pl}
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
bad=0
# <name> <exit code wanted> <what it says, a pattern> <command …>, with 200 MB for each program.
is() {
  local name=$1 code=$2 says=$3; shift 3
  VELVET_MEMORY=0.2 "$@" > "$work/out" 2>&1; local got=$?
  if [ $got = "$code" ] && { [ -z "$says" ] || grep -qE "$says" "$work/out"; }; then echo "ok   $name"; else echo "FAIL $name: exit $got, not $code"; cat "$work/out"; bad=1; fi
}
# Takes so many MB, a child of a child, and keeps them for some seconds.
takes='sh -c "perl -e '\''\$x = q(x) x (shift() * 1048576); print qq(has them\n); sleep shift'\'' $0 $1; exit \$?"'
is "a program that takes too much is ended" 125 'too large: [23][0-9]+ MB \(.*perl' perl "$limit" 40 sh -c "$takes" 300 30
is "one below the limit isn't" 0 'has them' perl "$limit" 40 sh -c "$takes" 50 4
is "a command's exit code comes through" 7 '' perl "$limit" 40 sh -c 'exit 7'
is "also to a caller that ignores its children's ends" 7 '' perl -e '$SIG{CHLD} = "IGNORE"; exec @ARGV' perl "$limit" 5 sh -c 'exit 7'
is "a command hears that nobody reads it" 0 '^pipe: (DEFAULT)?$' perl "$limit" 9 perl -e 'print "pipe: ", $SIG{PIPE} // "", "\n"'
# On Windows a child of a program that isn't Git Bash's own is the one that would stay.
case "$(uname -s)" in
  MINGW*|MSYS*)
    name=velvet-limit-$$.exe; cp /c/Windows/System32/PING.EXE "$work/$name"
    printf '"%s" -n 40 127.0.0.1\r\n' "$(cygpath -w "$work/$name")" > "$work/run.cmd"
    is "the time's end ends all" 124 'killed after 3s' perl "$limit" 3 cmd.exe /d /c "$(cygpath -w "$work/run.cmd")"
    left() { MSYS_NO_PATHCONV=1 tasklist /FI "IMAGENAME eq $name" | grep -q "$name"; }
    grep -q 127.0.0.1 "$work/out" || { echo "FAIL the child never ran"; cat "$work/out"; bad=1; }
    end() { MSYS_NO_PATHCONV=1 taskkill /F /IM "$name" > /dev/null 2>&1; } ;;
  *)
    # ps puts brackets round the name of a program that is ending; a compiler's may be large then too.
    ln -s "$(command -v perl)" "$work/(veltc)"
    is "a compiler that is ending is known as one" 0 'has them' perl "$limit" 40 "$work/(veltc)" -e '$x = q(x) x (300 * 1048576); print qq(has them\n); sleep 4'
    is "the time's end ends all" 124 'killed after 3s' perl "$limit" 3 sh -c 'sleep 40 & echo $! > "$0"; wait' "$work/pid"
    left() { kill -0 "$(cat "$work/pid")" 2> /dev/null; }
    end() { kill "$(cat "$work/pid")"; } ;;
esac
for _ in 1 2 3 4 5 6 7 8 9 10; do left || break; sleep 0.2; done
if left; then echo "FAIL a child outlived it"; bad=1; end; else echo "ok   none outlived it"; fi
exit $bad
