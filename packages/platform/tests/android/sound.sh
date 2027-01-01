#!/usr/bin/env bash
# packages/platform/tests/android/sound.sh [adb]: when the sound of an app rests, on an EMULATOR that has apps/player (scripts/android/app.sh) and the
# keyboard for tries, chosen (keyboard/pack.sh), which plays the other app. The player has its output open from its start, and nothing to play.
# At rest our device is closed: so the system's list of who plays has the app or hasn't. Each step waits for that, DEADLINE (20) seconds at most.
# Not tried by it: headphones pulled out, which only the system may say (the broadcast is a protected one).
# APP: the player's id, where it was packed with another (app.sh's ID).
set -uo pipefail
adb=${1:-adb}; app=${APP:-velvet.player}; failed=0
case $("$adb" shell getprop ro.kernel.qemu | tr -d '\r') in 1) ;; *) echo "sound.sh: only for an emulator" >&2; exit 2 ;; esac
"$adb" shell ime list -s | grep -q velvet.keyboard || { echo "sound.sh: the keyboard for tries isn't chosen" >&2; exit 2; }
pid() { "$adb" shell pidof "$app" | tr -d '\r'; }
listed() { "$adb" shell dumpsys audio | tr -d '\r' | grep 'AudioPlaybackConfiguration' | grep "/$first " | grep -c 'state:started'; }
# step <name> <plays|rests> -- <command in the device's shell>
step() {
  local name=$1 want=$2 until n; shift 3
  "$adb" shell "$@" > /dev/null 2>&1
  until=$((SECONDS + ${DEADLINE:-20}))
  while n=$(listed); [ "$want" = plays ] && [ "$n" = 0 ] || { [ "$want" = rests ] && [ "$n" != 0 ]; }; do
    if [ $SECONDS -ge $until ]; then echo "FAIL $name: $n of ours play"; failed=1; return; fi
    sleep 0.3
  done
  if [ "$(pid)" = "$first" ]; then echo "ok   $name"; else echo "FAIL $name: another process, or none"; failed=1; fi
}
other() { echo "am broadcast -a velvet.keyboard.DO --es what $*"; }
"$adb" shell "am force-stop $app; am start -W -n $app/velvet.host.VelvetActivity" > /dev/null
first=$(pid); [ -n "$first" ] || { echo "FAIL $app doesn't run"; exit 1; }
step "it plays from its start" plays -- true
step "another app takes the sound for a while, as a call does: it rests" rests -- "$(other take --ei a 2)"
step "and gives it back: it goes on by itself" plays -- "$(other give)"
step "another app takes it for good: it rests" rests -- "$(other take --ei a 1)"
step "a finger on the app: it has the sound again" plays -- input tap 300 600
step "behind another app it rests" rests -- input keyevent HOME
step "in front again it plays" plays -- am start -n "$app/velvet.host.VelvetActivity"
"$adb" shell "$(other give)" > /dev/null 2>&1
exit $failed
