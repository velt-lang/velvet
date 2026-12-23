# What only a person can test

Everything else runs in `scripts/check.sh`. These need hands, eyes, ears or a device. Write what you saw beside
the line; what fails becomes a test if there is any way to make one. `apps/hands` will have a page for each part
(it comes with the components); until then `apps/hello` does for the window.

## Window
- [ ] Drag a window's edge and corner, fast: what is inside follows without a gap, a stretch or a flicker.
- [ ] Full screen and back, by the green button and by the key; the same with the window on a second display.
- [ ] Drag it between displays of different scale: text is sharp at once on the new one.
- [ ] Sleep and wake the Mac; plug a display in and out: the window draws again by itself.
- [ ] Cover the window, or go to another space, for a minute: it uses no CPU (Activity Monitor), and is up to date
      when it is seen again.

## Typing
- [ ] Japanese input (Kotoeri or Google's): the marked text shows as it is typed, the candidate window stands at the
      caret, Return takes it, Escape drops it.
- [ ] Accents by a dead key (´ then e) and by holding a key; the emoji picker (ctrl-cmd-space); dictation.

## Pointer lock and keys
- [ ] Lock the pointer, then: cmd-Tab, a menu, full screen, Mission Control, Spotlight with a key held. Each time
      the pointer comes back, and no key stays held. macOS tells nobody of Mission Control, so that one is likely
      to need a fix.
- [ ] Lock it, then `kill -9` the program: the pointer comes back.

## Gamepads
- [ ] One that was connected before the start, one connected after, two at once; both kinds of positions (Xbox and
      Nintendo), triggers, sticks at rest, rumble, the Home button.
- [ ] Hold a button, go to another app, let go there, come back: it isn't held.

## Sound
- [ ] Listen for clicks at the start, the end and the loop of a sound, and when 100 play at once; a very loud mix.
- [ ] A sound to the left, to the right, behind, going round.
- [ ] Unplug headphones while it plays; wake Bluetooth ones; sleep and wake the Mac.

## Speed, on a quiet Mac
- [ ] No other work running: `apps/bench`, and the benchmarks in `packages/*/bench`. All figures so far were taken
      while the Mac had much else to do.
