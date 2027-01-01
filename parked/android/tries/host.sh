#!/usr/bin/env bash
# parked/android/tries/host.sh [adb]: what the host tells the picture when the system does this or that, on an EMULATOR that has the app
# (it changes settings there, and puts them back). Each step waits for its line in the log, DEADLINE (40) seconds at most.
set -uo pipefail
adb=${1:-adb}; app=velvet.picture; main=$app/velvet.host.VelvetActivity; failed=0
case $("$adb" shell getprop ro.kernel.qemu | tr -d '\r') in 1) ;; *) echo "host.sh: only for an emulator" >&2; exit 2 ;; esac
say() { "$adb" logcat -d -v raw -s velvet | tr -d '\r' | grep -v '^-----'; }
# step <name> <what must be in the log> [<what must not>] -- <command in the device's shell>
step() {
  local name=$1 want=$2 never=; shift 2
  [ "$1" = -- ] || { never=$1; shift; }
  shift
  "$adb" logcat -c; "$adb" shell "$@" >/dev/null 2>&1
  local until=$((SECONDS + ${DEADLINE:-40}))
  while ! say | tr '\n' '|' | grep -qE "$want"; do
    if [ $SECONDS -ge $until ]; then echo "FAIL $name: no $want"; say | sed 's/^/     /' | tail -8; failed=1; return; fi
    sleep 0.3
  done
  if [ -n "$never" ] && say | grep -qE "$never"; then echo "FAIL $name: $never"; failed=1; return; fi
  echo "ok   $name"; [ -z "${SHOW:-}" ] || say | sed 's/^/     /'
}
# How many surfaces were told since the last step: one. (Looked at after the next 300 pictures, when all that a turn brings has come.)
once() {
  local until=$((SECONDS + ${DEADLINE:-40})) n
  while ! say | sed -n '/surface/,$p' | grep -q pictures && [ $SECONDS -lt $until ]; do sleep 0.3; done
  n=$(say | grep -c '^surface')
  if [ "$n" = 1 ]; then echo "ok   $1: told once"; else echo "FAIL $1: told $n times"; say | sed 's/^/     /'; failed=1; fi
}
"$adb" shell "am force-stop $app; settings put system accelerometer_rotation 0; settings put system user_rotation 0" >/dev/null
step "begins once, then the surface with its size" 'begin\|front 1\|.*surface 1: there,.*front 2' -- am start -n $main
step "a finger, where it goes down and where it is lifted" 'finger 0: 1 at 1.*finger 0: 3 at 2' -- input swipe 300 600 600 1200 300
# Bars to have edges: this system may have none, so a camera in the glass is played where it can be.
camera=$("$adb" shell cmd overlay list | tr -d '\r' | sed -n 's/^\[.\] \(.*cutout\.emulation.*\)/\1/p' | head -1)
[ -z "$camera" ] || step "a camera in the glass covers an edge" 'covered [1-9]' 'begin' -- cmd overlay enable --user 0 "$camera"
step "turned: one surface of another size, the same app" 'surface 1: there, [78][0-9.]* x 3' 'begin|gone|surface 2' -- settings put system user_rotation 1
once "turned"
step "turned back" 'surface 1: there, 3[0-9.]* x [78]' 'begin|gone|surface 2' -- settings put system user_rotation 0
once "turned back"
step "behind: the surface goes and nothing is drawn" 'front 0.*gone|gone.*front 0' 'begin' -- input keyevent HOME
step "in front again: another surface, the same app" 'surface 3: there.*front 2' 'begin' -- am start -n $main
step "an address while it runs" 'a link of 19 bytes' 'begin' -- am start -a android.intent.action.VIEW -d velvetpicture://abc
step "short of memory" 'short of memory' -- am send-trim-memory $app RUNNING_CRITICAL
step "larger letters: no new activity" 'wishes' 'begin|gone' -- settings put system font_scale 1.3
step "letters as before" 'wishes' 'begin|gone' -- settings put system font_scale 1.0
step "another number of pixels a point" 'there, .* at 2.000' 'begin' -- wm density 320
step "as before" 'there, .* at 2.750' 'begin' -- wm density reset
step "the activity made anew: the same app goes on" 'surface [0-9]+: there.*front 2' 'begin' -- \
  "settings put global always_finish_activities 1; input keyevent HOME; sleep 3; am start -n $main; settings put global always_finish_activities 0"
step "keys: letters by their number, nothing of what they type" 'a key: 1, mods 0, types 1 bytes' -- input keyevent KEYCODE_A
step "back, when the app doesn't want it: the system's own" 'front 0' 'back' -- input keyevent BACK
step "and in front again" 'front 2' 'begin' -- am start -n $main
# With the keyboard wanted the triangle stays where it was let go, and "back" is the app's.
if [ -n "$("$adb" shell ime list -s | tr -d '\r')" ]; then
  step "the keyboard comes, with its height" 'keyboard [1-9]' -- "input keyevent KEYCODE_K; input tap 300 600"
  keys() { echo "am broadcast -a velvet.keyboard.DO --es what $*"; }
  if "$adb" shell ime list -s | grep -q velvet.keyboard; then
    step "a word is typed" 'text 1: 3 bytes.*; 3 in all.*before the caret 3' -- "$(keys commit --es text abc)"
    step "one letter back" 'text 1: 0 bytes, .* in place of 2 to 3; 2 in all.*before the caret 2' -- "$(keys delete --ei a 1)"
    step "composed, which can change yet" 'text 0: 2 bytes, selected 2 to 2.*before the caret 4' -- "$(keys compose --es text xy)"
    step "and then it stands" 'text 2: 0 bytes.*before the caret 4' -- "$(keys finish)"
    step "the caret is moved" 'text 3: 0 bytes, selected 1 to 1.*before the caret 1' -- "$(keys select --ei a 1 --ei b 1)"
    step "the delete key takes one letter" 'in place of 0 to 1' -- "$(keys key --ei a 67)"
    step "Return" 'edit 80' -- "$(keys key --ei a 66)"
  fi
  step "back takes the keyboard first" 'keyboard 0' 'back' -- input keyevent BACK
else
  echo "     (this system has no keyboard for the screen: its height is not tried)"
  step "a finger away from the middle" 'finger 0: 3' -- "input keyevent KEYCODE_K; input tap 300 600"
fi
step "back, when the app wants it" 'back 3, 1.00' 'front' -- input keyevent BACK
step "the app ends itself, and its process" 'a key: 1' -- input keyevent KEYCODE_Q
until=$((SECONDS + 20)); while "$adb" shell pidof $app >/dev/null && [ $SECONDS -lt $until ]; do sleep 0.3; done
if "$adb" shell pidof $app >/dev/null; then echo "FAIL the process is still there"; failed=1; else echo "ok   the process is gone"; fi
step "a fresh start after that" 'begin\|front 1\|.*surface 1: there' -- am start -n $main
[ -z "$camera" ] || "$adb" shell cmd overlay disable --user 0 "$camera"
exit $failed
