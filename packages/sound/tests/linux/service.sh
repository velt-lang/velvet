#!/bin/bash
# tests/linux/service.sh pipewire|unlinked|pulse <program…>: runs the program beside a sound service of its own, in a folder
# of its own, with two devices that make no sound ("one", chosen, and "two"). Nothing of it reaches the machine's own
# sound. "unlinked" is PipeWire whose session manager links nothing to the default device, only what names its own: one that
# is started on a busy machine comes to that by itself at times. The program gets the functions below as commands:
# `bash -c "choose two"`. Code 77: this machine hasn't got what it needs, which it names.
kind=$1; shift
case $kind in
  pipewire|unlinked) needs="pipewire wireplumber dbus-run-session pw-cli pw-metadata pw-link pw-record pw-cat" ;;
  *) needs="pulseaudio pactl parec" ;;
esac
for n in $needs; do command -v "$n" > /dev/null || { echo "no $n"; exit 77; }; done
D=$(mktemp -d) || exit 1; export D KIND=$kind XDG_RUNTIME_DIR=$D XDG_CONFIG_HOME=$D/config XDG_STATE_HOME=$D/state
trap 'rm -rf "$D"' EXIT
wait_for() { local n; for n in $(seq 100); do "$@" > /dev/null 2>&1 && return; sleep 0.05; done; echo "no answer: $*"; return 1; }
down() { kill $(cat "$D/pids") 2> /dev/null; wait_for eval '! kill -0 $(cat "$D/pids")'; }
if [ "$kind" = unlinked ]; then
  # Its own rules, but that it never learns which device is the default.
  rules=$(ls /usr{/local,}/share/wireplumber/scripts/policy-node.lua 2> /dev/null | head -1)
  mkdir -p "$D/config/wireplumber/scripts"
  [ -n "$rules" ] && sed 's/^function getDefaultNode *(.*)$/&\n  if properties then return nil end/' "$rules" \
    > "$D/config/wireplumber/scripts/policy-node.lua"
  grep -q 'if properties then return nil end' "$D/config/wireplumber/scripts/policy-node.lua" 2> /dev/null ||
    { echo "no wireplumber 0.4"; exit 77; }
fi
if [ "$kind" != pulse ]; then
  # Two seconds of silence, as a file: 44 bytes that say what it is, and 4 for each frame.
  { printf 'RIFF\x24\xdc\x05\x00WAVEfmt \x10\x00\x00\x00\x01\x00\x02\x00\x80\xbb\x00\x00\x00\xee\x02\x00\x04\x00\x10\x00data\x00\xdc\x05\x00'
    head -c 384000 /dev/zero; } > "$D/silence.wav"
  has() { pw-link -i | grep -q "^$1:"; }
  chosen() { pw-metadata | grep "'default.audio.sink'" | grep -q "\"$1\""; }
  # Whether the manager links a stream to the default device. At times it never does (above): then it is started anew.
  links() {
    pw-cat --playback "$D/silence.wav" > /dev/null 2>&1 & local p=$! r
    wait_for eval 'used | grep -q .' > /dev/null; r=$?
    kill "$p" 2> /dev/null; wait "$p" 2> /dev/null; return "$r"
  }
  up() {
    local n
    for n in 1 2 3 4 5; do
      begin; [ "$KIND" = unlinked ] && return
      links && return; down
    done
    echo "its session manager links nothing"; return 1
  }
  # The session manager in two parts: the third, for Bluetooth, wants a login of systemd's.
  begin() {
    pipewire > "$D/log" 2>&1 & echo $! > "$D/pids"
    wait_for test -S "$D/pipewire-0"
    wireplumber -c main.conf >> "$D/log" 2>&1 & echo $! >> "$D/pids"
    wait_for eval 'pw-metadata | grep -q default'
    wireplumber -c policy.conf >> "$D/log" 2>&1 & echo $! >> "$D/pids"
    plug one; plug two; choose one
  }
  plug() {
    pw-cli create-node adapter "{ factory.name=support.null-audio-sink node.name=$1 media.class=Audio/Sink
      object.linger=true audio.position=[FL FR] monitor.channel-volumes=false }" > /dev/null
    wait_for has "$1"
  }
  pull() { pw-cli destroy "$1" > /dev/null; }
  choose() {
    pw-metadata 0 default.configured.audio.sink "{ \"name\": \"$1\" }" Spa:String:JSON > /dev/null
    wait_for chosen "$1"
  }
  # The names of the devices that something plays on.
  used() { pw-link -l | awk '/^[^ ]/ { at = $1 } /<-/ && at ~ /:playback_FL$/ { sub(/:.*/, "", at); print at }'; }
  record() { exec pw-record --target one -P '{ stream.capture.sink=true }' --rate 48000 --channels 2 --format f32 "$1"; }
  export -f has chosen
else
  export PULSE_COOKIE=$D/cookie PULSE_SERVER=unix:$D/pulse PULSE_STATE_PATH=$D/state PULSE_RUNTIME_PATH=$D/run
  printf '</usr/share/alsa/alsa.conf>\npcm.!default { type pulse }\n' > "$D/asound.conf"
  export ALSA_CONFIG_PATH=$D/asound.conf
  up() {
    pulseaudio -n --daemonize=no --exit-idle-time=-1 --use-pid-file=no \
      -L "module-native-protocol-unix socket=$D/pulse auth-anonymous=1" \
      -L "module-null-sink sink_name=one rate=48000 format=float32le" \
      -L "module-null-sink sink_name=two rate=48000 format=float32le" > "$D/log" 2>&1 & echo $! > "$D/pids"
    wait_for pactl info
  }
  record() { exec parec -d one.monitor --rate=48000 --channels=2 --format=float32le "$1"; }
fi
export -f $(declare -F | awk '{ print $3 }')
if [ "$kind" != pulse ]; then dbus-run-session -- bash -c 'up && "$@"; r=$?; down; exit $r' _ "$@"
else bash -c 'up && "$@"; r=$?; down; exit $r' _ "$@"; fi
