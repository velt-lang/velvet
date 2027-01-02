#!/usr/bin/env bash
# packages/platform/tests/android/host.sh [adb]: what the host tells the picture when the system does this or that, on an EMULATOR that has the app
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
# How many sizes were told since the last step: one. (Looked at after the next 300 pictures, when all that a turn brings has come.)
once() {
  local until=$((SECONDS + ${DEADLINE:-40})) n
  while ! say | sed -n '/^size/,$p' | grep -q pictures && [ $SECONDS -lt $until ]; do sleep 0.3; done
  n=$(say | grep -c '^size')
  if [ "$n" = 1 ]; then echo "ok   $1: told once"; else echo "FAIL $1: told $n times"; say | sed 's/^/     /'; failed=1; fi
}
# No picture after the pause, in 8 seconds (a time to look, not a wait for something: 300 pictures take 5).
quiet() {
  sleep 8
  if say | sed '1,/^paused 1/d' | grep -q pictures; then echo "FAIL $1"; failed=1; else echo "ok   $1"; fi
}
# A tap, Back at once, and a tap again after a rest: the keyboard is there then. On a slow machine Back can come before the keyboard was asked
# for: then it is the app's ("back 3" in the log), nothing was sent away, and it is tried once more, five times at most.
sent_away() {
  local n until now
  for n in 1 2 3 4 5; do
    "$adb" logcat -c; "$adb" shell "input tap 300 600; input keyevent BACK; sleep 3; input tap 300 600" > /dev/null 2>&1
    until=$((SECONDS + ${DEADLINE:-40})) now=
    while [ $SECONDS -lt $until ]; do
      now=$(say | tr '\n' '|')
      if echo "$now" | grep -qE '(^|\|)back 3.*finger 0: 3'; then break; fi
      if echo "$now" | grep -qE 'finger 0: 3.*finger 0: 3.*keyboard [1-9]'; then echo "ok   $1"; return; fi
      sleep 0.3
    done
    echo "$now" | grep -qE '(^|\|)back 3' || break
    echo "     (Back came before the keyboard was asked for: once more)"
    step "the keyboard that came after all goes" 'keyboard 0' 'back' -- input keyevent BACK
  done
  echo "FAIL $1: no second keyboard"; say | sed 's/^/     /' | tail -12; failed=1
}
# A camera in the glass is played where the system can, so that there is an edge. (Turned, it lies at the left; at the top the system
# may keep a bar of its own, or none.)
# (It is played so, each time by the same one, alone: the system puts one that was used at the end of its list, and some have an edge at both ends.)
# (It looks again when the display changes: hence the pixels a point.)
cameras=$("$adb" shell cmd overlay list | tr -d '\r' | sed -n 's/^\[.\] \(.*cutout\.emulation.*\)/\1/p' | sort)
camera=$(echo "$cameras" | grep '\.hole$' || echo "$cameras" | head -1)
[ -z "$camera" ] || "$adb" shell "cmd overlay enable-exclusive --user 0 --category $camera; wm density 320; wm density reset"
"$adb" shell "am force-stop $app; settings put system accelerometer_rotation 0; settings put system user_rotation 0" >/dev/null
step "begins once, with what was packed and its size" 'packed as 007, yes to camera photos.*begin.*focus 1.*size 3[0-9.]* x [78]|packed as 007, yes to camera photos.*begin.*size 3[0-9.]* x [78].*focus 1' -- am start -n $main
step "a finger, where it goes down and where it is lifted" 'finger 0: 1 at 1.*finger 0: 3 at 2' -- input swipe 300 600 600 1200 300
step "turned: another size, the same app" 'size [78][0-9.]* x 3' 'begin|paused|no surface' -- settings put system user_rotation 1
once "turned"
# (On a fresh device the played camera comes some seconds after the word, and the app is told of it then.)
edge() { say | grep -Eq 'covered [0-9.]+ 0.0 0.0 [1-9]'; }
if [ -n "$camera" ]; then
  until=$((SECONDS + ${DEADLINE:-40}))
  until edge || [ $SECONDS -ge $until ]; do sleep 0.3; done
  if edge; then echo "ok   the camera's edge turns along"; else echo "FAIL the camera's edge"; failed=1; fi
fi
step "turned back" 'size 3[0-9.]* x [78]' 'begin|paused' -- settings put system user_rotation 0
once "turned back"
step "behind: it pauses" 'focus 0.*paused 1' 'begin' -- input keyevent HOME
quiet "behind nothing is drawn"
step "in front again, and it draws" 'paused 0.*focus 1.*pictures' 'begin|size' -- am start -n $main
step "an address while it runs" 'a link of 19 bytes' 'begin' -- am start -a android.intent.action.VIEW -d velvetpicture://abc
step "short of memory" 'short of memory' -- am send-trim-memory $app RUNNING_CRITICAL
step "dark colours: no new activity" 'dark 1' 'begin|paused' -- cmd uimode night yes
step "and light ones" 'dark 0' 'begin|paused' -- cmd uimode night no
step "larger text: no new activity" 'text 1.30 times' 'begin|paused' -- settings put system font_scale 1.3
step "and the usual" 'text 1.00 times' 'begin|paused' -- settings put system font_scale 1.0
step "another number of pixels a point" 'size .* at 2.000' 'begin|paused' -- wm density 320
step "as before" 'size .* at 2.750' 'begin|paused' -- wm density reset
step "the activity made anew: the same app goes on" 'paused 1.*paused 0.*focus 1' 'begin' -- \
  "settings put global always_finish_activities 1; input keyevent HOME; sleep 3; am start -n $main; settings put global always_finish_activities 0"
step "keys, without what they type" 'a key: 1, mods 0.*a key: 0' -- input keyevent KEYCODE_A
step "back, when the app doesn't want it: the system's own" 'paused 1' 'back' -- input keyevent BACK
step "and in front again" 'focus 1' 'begin' -- am start -n $main
# With the keyboard wanted the triangle stays where it was let go, and "back" is the app's.
if "$adb" shell ime list -s | grep -q velvet.keyboard; then
  keys() { echo "am broadcast -a velvet.keyboard.DO --es what $*"; }
  step "the keyboard comes, with its height" 'keyboard [1-9]' -- "input keyevent KEYCODE_K; input tap 300 600"
  step "a word is typed" 'typed 3 bytes .*: 3 in all.*before the caret 3' -- "$(keys commit --es text abc)"
  step "one letter back" 'typed 0 bytes in place of 2 to 3: 2 in all.*before the caret 2' -- "$(keys delete --ei a 1)"
  step "composed, which can change yet" 'composed 2 bytes, 2 to 2.*before the caret 4' -- "$(keys compose --es text xy)"
  step "and then it stands" 'typed 2 bytes.*: 4 in all.*before the caret 4' -- "$(keys finish)"
  step "the delete key takes one letter" 'in place of 3 to 4: 3 in all' -- "$(keys key --ei a 67)"
  step "Return" 'edit 80' -- "$(keys key --ei a 66)"
  step "composed once more" 'composed 2 bytes' -- "$(keys compose --es text zz)"
  step "a tap there leaves what is composed, and the keyboard" 'finger 0: 3' 'keyboard: a field|keyboard 0|typed|composed' -- input tap 300 600
  step "and then that stands" 'typed 2 bytes' -- "$(keys finish)"
  # A password: the keyboard is told so and reads nothing; what it says late to the field before reaches nobody. (What the keyboard
  # gets for an answer is the system's own matter, which wraps the connection: that nothing is typed is what counts.)
  step "a word before the password" 'typed 2 bytes' -- "$(keys commit --es text no); $(keys hold)"
  step "a password is told to the keyboard" 'keyboard: a field, password true, learns false' -- input keyevent KEYCODE_P
  step "what was meant for the field before goes nowhere" 'keyboard: commit ' 'typed [0-9]' -- "$(keys commit --es text late --ez late true)"
  step "nor what it composed for it" 'keyboard: compose ' 'composed [0-9]' -- "$(keys compose --es text late --ez late true)"
  step "typed into the password: the keyboard reads nothing of it" 'typed 3 bytes .*: 3 in all.*before the caret 0' -- "$(keys commit --es text abc)"
  step "two of its letters back" 'typed 0 bytes in place of 1 to 3: 1 in all' -- "$(keys delete --ei a 2)"
  step "a face of two units goes whole, counted in units" 'typed 0 bytes in place of 1 to 3: 1 in all' -- "$(keys commit --es text 😀); $(keys delete --ei a 1)"
  step "and counted in code points" 'typed 0 bytes in place of 0 to 3: 0 in all' -- "$(keys commit --es text 😀); $(keys points --ei a 2)"
  step "no password any more" 'keyboard: a field, password false, learns true' -- input keyevent KEYCODE_P
  step "back takes the keyboard first" 'keyboard 0' 'back' -- input keyevent BACK
  step "a tap on what is typed into brings it again" 'keyboard [1-9]' -- input tap 300 600
  step "and back takes it once more" 'keyboard 0' 'back' -- input keyevent BACK
  # Back as the keyboard begins to come, when the host may have told no height of it yet.
  sent_away "sent away as it begins to come, a tap still brings it"
  step "and it goes" 'keyboard 0' 'back' -- input keyevent BACK
else
  echo "     (without keyboard/: typing and the keyboard's height are not tried)"
  step "a finger away from the middle" 'finger 0: 3' -- "input keyevent KEYCODE_K; input tap 300 600"
fi
# A screen reader: asking for the screen's tree makes the system listen, and the app's own nodes are in it, by Android's names for them.
dump() { "$adb" shell "uiautomator dump /sdcard/velvet-dump.xml >/dev/null 2>&1; cat /sdcard/velvet-dump.xml; rm -f /sdcard/velvet-dump.xml" | tr -d '\r'; }
step "somebody listens: the app is asked for what is heard" 'heard 1' -- "uiautomator dump /sdcard/velvet-dump.xml; rm -f /sdcard/velvet-dump.xml"
heard=$(dump)
for wanted in 'text="A triangle"[^>]*class="android.widget.TextView"' 'class="android.widget.Button"[^>]*content-desc="Centre"[^>]*clickable="true"'; do
  if echo "$heard" | grep -Eq "$wanted"; then echo "ok   a reader finds: $wanted"; else echo "FAIL a reader finds no $wanted"; failed=1; fi
done
step "back, when the app wants it" 'back 3, 1.00' 'paused' -- input keyevent BACK
step "the app ends itself" 'a key: 1.*end' -- input keyevent KEYCODE_Q
until=$((SECONDS + 20)); while "$adb" shell pidof $app >/dev/null && [ $SECONDS -lt $until ]; do sleep 0.3; done
if "$adb" shell pidof $app >/dev/null; then echo "FAIL the process is still there"; failed=1; else echo "ok   the process is gone"; fi
step "a fresh start after that" 'begin.*size' -- am start -n $main
[ -z "$camera" ] || "$adb" shell cmd overlay disable --user 0 "$camera"
exit $failed
