#!/usr/bin/env bash
# packages/platform/tests/android/reader/reader.sh <SDK> [adb]: a screen reader's own actions on apps/hello, on an EMULATOR that has the app
# (made with NO_CARD=1 it does): a press and the reader's focus go to the node itself (java/velvet/reader/Reader.java), with no
# finger, and the count must follow. Where the picture of host.sh is installed too, the reader goes to a text far below what is seen: the app
# must be asked to show it (whether it then scrolls is the app's affair, and isn't looked at), and its state be said in the app's words.
# The app is the one of hello's app.config.velt, as app.sh packs it; ID=<another> where it was packed by that. It takes a JDK (17 or later) and <SDK>'s platforms/android-36 and build-tools.
# Seen failing with Heard.java's performAction deaf to ACTION_CLICK: the count stays, and each press says so.
set -uo pipefail
[ $# -ge 1 ] && [ -d "$1/platforms/android-36" ] || { echo "usage: reader.sh <SDK> [adb]" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd); sdk=$1 adb=${2:-adb}; failed=0
case $("$adb" shell getprop ro.kernel.qemu | tr -d '\r') in 1) ;; *) echo "reader.sh: only for an emulator" >&2; exit 2 ;; esac
platform=$sdk/platforms/android-36 tools=$(ls -d "$sdk"/build-tools/* | sort -V | tail -1)
work=$(mktemp -d) || exit 1; at=/data/local/tmp/velvet-reader.jar
trap 'rm -rf "$work"; "$adb" shell rm -f $at' EXIT
mkdir "$work/classes"
with=$platform/uiautomator.jar:$platform/optional/android.test.base.jar
javac -nowarn --release 17 -cp "$platform/android.jar:$with" -d "$work/classes" "$here"/java/velvet/reader/*.java 2> "$work/javac" || { cat "$work/javac"; exit 1; }
"$tools/d8" --release --min-api 29 --lib "$platform/android.jar" --classpath "$platform/uiautomator.jar" \
  --classpath "$platform/optional/android.test.base.jar" --output "$work/reader.jar" $(find "$work/classes" -name '*.class') || exit 1
"$adb" push "$work/reader.jar" $at > /dev/null 2>&1 || exit 1

# acts <click|focus> <name, _ for a space>: the reader's lines. (Not by `uiautomator runtest` itself: on Android 17 that forgets the test
# library it needs, and it takes quoted words apart.)
frameworks=/system/framework/uiautomator.jar:/system/framework/android.test.base.jar:/system/framework/android.test.runner.jar
acts() {
  "$adb" shell "CLASSPATH=$frameworks:$at app_process /system/bin com.android.commands.uiautomator.Launcher runtest -c velvet.reader.Reader \
    -e jars $at -e act $1 -e name $2" 2>&1 | tr -d '\r' > "$work/said"
}
said() { sed -n "s/^READER $1: //p" "$work/said"; }
# The count is the second thing hello's screen says, after its title.
count() { said "$1" | cut -d'|' -f2; }
fingers() { "$adb" logcat -d -T "$since" -s velvet | grep -c 'trace: '; }
# presses <name> <by how much the count goes>
presses() {
  acts click "$1"
  local before after; before=$(count before) after=$(count after)
  if [ "$(said click)" = true ] && [ -n "$before" ] && [ "$after" = $((before + $2)) ] && [ "$(fingers)" = 0 ]; then
    echo "ok   the reader presses '${1//_/ }': the count goes from $before to $after, and no finger came"
  else
    echo "FAIL the reader presses '${1//_/ }': the count went from '$before' to '$after', $(fingers) fingers"; grep -E '^READER|Error|Exception' "$work/said" | sed 's/^/     /'; failed=1
  fi
}
# focuses <name>
focuses() {
  acts focus "$1"
  if [ "$(said focus)" = true ] && [ "$(said 'focus is on')" = "${1//_/ }" ]; then echo "ok   the reader's focus goes to '${1//_/ }'"
  else echo "FAIL the reader's focus on '${1//_/ }': it is on '$(said 'focus is on')'"; grep -E '^READER|Error|Exception' "$work/said" | sed 's/^/     /'; failed=1; fi
}

# starts <id>: from nothing, and it is that app which is in front then, and no other that looks the same.
starts() {
  local until=$((SECONDS + ${DEADLINE:-40})) front=
  [ -n "$("$adb" shell pm path "$1")" ] || { echo "FAIL $1 isn't installed"; exit 1; }
  "$adb" shell "am force-stop $1; am start -W -n $1/velvet.host.VelvetActivity" > "$work/start" 2>&1
  while :; do
    front=$("$adb" shell dumpsys activity activities | tr -d '\r' | grep -E 'ResumedActivity' | head -1)
    case $front in *" $1/"*) echo "ok   $1 is in front"; return ;; esac
    [ $SECONDS -lt $until ] || break; sleep 0.3
  done
  echo "FAIL $1 isn't in front, but:$front"; sed 's/^/     /' "$work/start"; exit 1
}

hello=${ID:-$(sed -n 's/^ *id: "\([^"]*\)",\{0,1\}$/\1/p' "$here/../../../../../apps/hello/app.config.velt")}
[ -n "$hello" ] || { echo "reader.sh: apps/hello/app.config.velt says no id" >&2; exit 2; }
"$adb" shell setprop debug.velvet.trace 1
starts "$hello"
since=$("$adb" shell "date '+%m-%d %H:%M:%S.000'" | tr -d '\r')
presses Add_one 1
presses Add_one 1
presses Take_one -1
focuses Add_one
focuses Hello_from_TSX
presses Take_one -1

if [ -n "$("$adb" shell pm path velvet.picture)" ]; then
  starts velvet.picture
  "$adb" logcat -c
  # (Android 10 has no place for a state: there it is said after the name, and the node is found by both.)
  level=$("$adb" shell getprop ro.build.version.sdk | tr -d '\r') far=Far_below
  [ "$level" -ge 30 ] || far=Far_below,_out_of_sight
  focuses $far
  until=$((SECONDS + ${DEADLINE:-40}))
  # (256 is VUI_ASK_SHOW, 4 the text's number in picture.c.)
  until "$adb" logcat -d -v raw -s velvet | grep -q 'a reader asks 256 of 4'; do [ $SECONDS -lt $until ] || break; sleep 0.3; done
  if "$adb" logcat -d -v raw -s velvet | grep -q 'a reader asks 256 of 4'; then echo "ok   the app is asked to bring into sight what the reader goes to"
  else echo "FAIL the app isn't asked to show what the reader goes to"; failed=1; fi
  if [ "$level" -lt 30 ]; then [ "$(said 'focus is on')" = "Far below, out of sight" ] && echo "ok   its state is said after its name" || { echo "FAIL its state isn't said after its name: '$(said 'focus is on')'"; failed=1; }
  elif [ "$(said state)" = "out of sight" ]; then echo "ok   its state is said in the app's words"
  else echo "FAIL its state: '$(said state)'"; failed=1; fi
fi
exit $failed
