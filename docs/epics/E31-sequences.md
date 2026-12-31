# E31: cinematic scenes

## The important shape

A cinematic is a data file, not a program. It is E26 text while someone is
making it: one JSON thing per line, stable ids and links by id, followed by the
running game when the file changes. Before a shipped scene starts, the same
table is read from E26's compact binary form. No JSON parsing, allocation or
file watching happens in a picture.

The sequence clock is the game's clock. At time `t` every track has one answer,
so the same steps produce the same picture at 30 or 144 pictures per second.
`packages/sequences` owns this coordinator and stands on `packages/levels`,
`packages/scene3d` and `packages/sound`. `packages/game` stays independent: it
only plays an object with `step` and `draw`. An app that never opens a
sequence pays no reader, timeline or per-picture work.

## Playing the first flight

The [first flight](../../packages/sequences/examples/dawn.sequence.json)
uses the level envelope with one line per track and key. It plays for
twelve seconds. The camera follows a moving raft and ends looking at a
point supplied by the game. [The player](../../packages/sequences/README.md)
returns the places, turns and lens. A game can also give the player a live
camera and thing poses. The light, sound, words and moments below come later.

Use `Sequence.read` for the text. Ship `plan.ship()` and load with
`Sequence.open`. The two readers share the checks and the evaluator.
Run `packages/heapcount/bench/sequences.velt` for the fifty-track trial.

## The full file planned for dawn

These are the rows to put in the level's `things` array, with its commas
left out here. The additional kinds are sketches for the later tracks.

```json
{"id":"intro","kind":"sequence","duration":12.0,"tracks":["flight","raft","dawn","music","words","finish"],"around":[[70,0,112],[52,0,95],[69,0,93]]}
{"id":"flight","kind":"camera-track"}
{"id":"flight-0","kind":"camera-key","in":"flight","at":0,"place":[70,18,112],"look":[68,0,82],"lens":0.72}
{"id":"flight-6","kind":"camera-key","in":"flight","at":6,"place":[52,12,95],"look":"raft","lens":0.84}
{"id":"flight-10","kind":"camera-key","in":"flight","at":10,"place":[69,1.7,93],"look":"player","lens":0.95}
{"id":"raft","kind":"thing-track","thing":"raft"}
{"id":"raft-0","kind":"thing-key","in":"raft","at":0,"place":[0,0,0],"turn":[0,0,0],"clip":"rocking","visible":true}
{"id":"dawn","kind":"light-track","light":"sun","fog":[20,180]}
{"id":"dawn-0","kind":"light-key","in":"dawn","at":0,"turn":[-8,20,0],"colour":[1.0,0.55,0.35]}
{"id":"dawn-12","kind":"light-key","in":"dawn","at":12,"turn":[28,80,0],"colour":[1.0,0.95,0.8]}
{"id":"music","kind":"sound-track","file":"music/dawn.ogg","at":0,"fadeIn":1.0,"fadeOut":1.0}
{"id":"words","kind":"subtitle-track","language":"en"}
{"id":"words-1","kind":"subtitle-key","in":"words","at":1.2,"text":"The valley wakes."}
{"id":"words-7","kind":"subtitle-key","in":"words","at":7.0,"text":"This is home."}
{"id":"finish","kind":"moment-track"}
{"id":"finish-12","kind":"moment-key","in":"finish","at":12.0,"idOfMoment":"intro-finished","call":"return-to-player"}
```

The sequence and track lines may stand in any order because links resolve by
id; for people, tracks precede their keys and keys are sorted by `at`. A
track is one line and every key is one line, so moving one key changes one
line. The `thing` and `look` values are links to level ids, not object paths. A
missing id names its file, line and id and leaves the sequence stopped at its
last valid state.

Times, places, turns, lens, fog and colours are numbers or numeric arrays, as
in levels. Names such as `raft`, `player` and `music/dawn.ogg` are ids or file
names, not colour or time constants.

## Tracks and time

The first version has these tracks:

- camera keys for place, turn, cuts, look-at target, lens and exposure;
- a level thing by id for place, turn, a character clip or a named value;
- light and fog values, including fades;
- sound and music files, volume, pan, loop and fades;
- subtitles in the requested language, falling back to the system's language
  and then to the first language in the file;
- black bars, fades and other screen values;
- named moments that append an event for the game to read after the step.

Track keys use seconds in the sequence clock and have explicit interpolation:
straight, smooth or step. A cut is step interpolation with a camera ownership
change. A value not mentioned at `t` holds its last key. The evaluator advances
once in `game.step(dt)` and is sampled by `draw(t)`; it never advances from the
number of display pictures.

Camera places use a cubic curve through the keyed places. On smooth spans
distance is a monotone cubic of time. A shared speed at each key, limited
by the Fritsch–Carlson rule, keeps the flight moving forward without a
sudden change of speed. An ease changes speed only near its key and
brings it to rest there. Lens, exposure and turns follow the same fraction.
At each smooth camera turn the player works out one angular velocity in
world space for both sides. Each side converts it to the pace of its
own span. A held turn stays held. A straight turn takes the short arc.
A fixed `look` stays fixed. A linked `look` samples
the linked thing at the same sequence time, then the camera aims at that
moving point. The test compares a flight with and without easing and a moving
raft target, so a cheap straight path cannot pass as a cinematic curve.

Pausing freezes sequence time and leaves the last state visible. Starting in
the middle evaluates every active track at that time, without replaying old
moments. Skipping seeks the clock, applies every track's state at the target,
seeks sound and subtitle state, and reaches the target end state before the
next picture. Ordinary moments crossed while skipping are not fired; dragging
the editor playhead backwards fires none either. A loaded game never starts in
the middle of a sequence unless it was saved there. A forward skip reports
each crossed moment marked `onSkip` once. A skip never leaves an old
place, light, bar or camera behind.

The test drives one file with fixed steps and display rates of 30, 60 and 144.
It compares the state at each chosen second, pauses, starts at 6 seconds,
skips forwards and backwards, and checks that a long step crosses each key
once. It must fail if a track reads wall-clock time or allocates during draw.

## Handing control over

The game gives each track a controller pose and a separate pose to show.

```velt
const intro = plan.take({ camera: { game, shown }, things, enter: 0.4, leave: 0.6 }, { targets });
intro.step(dt);
intro.draw(t);
```

First the game [loads the route](../../packages/sequences/README.md#loading-the-route)
with a deadline. One E26 `level.around` circle covers the places in
`plan.around` and the player. A later request elsewhere could evict a hill
the camera will see. If loading fails the game keeps control.

Open for long flights in large worlds, where one circle holds too much at
once, is support for several eyes that the level releases as the camera passes.

`take` captures the game poses then blends into the moving flight. The game
may keep stepping its controllers or hold them. On the last key the flight
blends back to where they are now. A skip starts that same return from the
last picture shown. Zero seconds cuts. When `intro.ended` is true the shown
poses match the game exactly. Input and velocity stay with the game.

`scene3d.Camera`, `Animator`, `Clip`, `LookAt` and `Effect` provide the values;
`levels` supplies id lookup and live following; `sound` supplies `Track` and
the mixer. None needs to know that a value came from a cinematic. A test enters
from an arbitrary player turn, cuts twice, returns control and compares the
first player-controlled picture with a direct game run.

## Film looks

Scene3d already has `Camera.after: Effect[]`, so these are separate rendering
steps rather than timeline special cases.

1. **Depth of field:** a full-screen effect reads colour and depth, makes a
   near and far blur, then combines them by the lens distance. It costs extra
   full-screen samples, temporary textures and bandwidth; it belongs after the
   scene has written depth and before the final presentation effects. The test
   checks focus distance, near/far blur and no effect when disabled.
2. **Motion blur:** a full-screen effect needs the current and previous camera
   transforms plus motion vectors for moving objects. It costs a velocity pass,
   another texture and several taps per pixel; it belongs after opaque objects
   and before bars and subtitles. The test checks a moving camera, a moving
   character and a cut, where history must be cleared.

The official Unity and Godot pages describe these effects and their
inputs but publish no comparable milliseconds per picture. There is therefore
no honest number from “other engines” to copy. Each step gets a benchmark line
at the target resolution: median and best picture, full-screen pixel count,
temporary memory and pass count, against the same scene without the effect.
No effect is enabled by the sequence until that measurement exists.

## Video files, later

Video is deliberately not part of the first trial. It needs a small native
adapter per system and a texture hand-off, not a Velt codec.

- On Apple systems, AVFoundation's `AVAsset`/`AVPlayer` and sample-buffer
  output decode a time-stamped frame to a `CVPixelBuffer`/`CMSampleBuffer`.
  The adapter copies or imports that pixel buffer into a scene3d texture.
- On Windows, Media Foundation's Source Reader can decode to `IMFSample`; a
  Direct3D-aware transform may give a D3D surface, which the adapter copies or
  imports into a texture. Source Reader does not provide the presentation clock,
  so the sequence remains the clock owner.
- On Linux, GStreamer supplies a clocked pipeline and buffers through an
  application sink; VA-API can provide hardware decode surfaces. The adapter
  copies or imports a compatible surface, otherwise it reports unsupported.

These are platform facilities, not format licences. AVFoundation and Media
Foundation are proprietary OS APIs; GStreamer is LGPL and libva is an
open-source, permissively licensed API, while plugins and drivers have their
own terms. MP4 is a container standard, not permission to ship H.264/AAC;
those codecs can carry patent fees. WebM/VP8/VP9 and AV1 are intended to be
royalty-free but their exact patent grants and distribution terms still need
checking. ProRes, Dolby and similar formats have separate owners. The later
step will document the chosen formats and ship no codec whose terms we cannot
meet.

The sequence header's `duration` is authoritative. The final moment at 12.0
is an event at the end, not a second duration declaration; keys after the
header duration are invalid. This prevents a last key from silently extending
the scene.

## The editor

E23 needs a timeline below the picture: track names on the left, a time ruler,
keys and clip spans, a playhead, and play/pause/step/skip controls. Dragging a
key changes the next picture while the source text remains the truth; letting
go writes only that key's JSON line. The viewport calls the same `draw(t)` as
the game, and a selected key shows its id, line and values.

E25 must expose the running sequence's followed file, the active state and a
safe `level.put`-style value edit. It must preserve stable ids when the file is
rewritten, report a bad line without throwing away the last good sequence, and
let the editor show the game event list without calling game code. The shipped
binary has the same ids and keys, so editor and game share one reader table.

## How others do it

- [glTF cubic animation](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#interpolation-cubic)
  supplies tangents at each key and normalises the interpolated rotation.
- [Godot animation tracks](https://docs.godotengine.org/en/stable/classes/class_animation.html#enum-animation-interpolationtype)
  offer linear and cubic interpolation. We keep that choice and compute
  the two tangents from the keys at load, so a file needs only the turns.

- [Unity Timeline](https://docs.unity.com/en-us/engine/6000.6/manual/packages-list/packages-all/pack-core/com-unity-timeline)
  arranges tracks and clips for cinematics, gameplay and audio. We take the
  multi-track timeline and clips, but store the source as E26 lines rather than
  an editor-only asset.
- [Unity Cinemachine blends](https://docs.unity3d.com/Packages/com.unity.cinemachine@3.1/manual/CinemachineBlending.html)
  let each camera pair choose a curve and a duration. We keep the duration
  and one smooth curve for cameras and things alike. Zero seconds gives a
  direct switch like [Godot's current camera](https://docs.godotengine.org/en/stable/classes/class_camera3d.html#class-camera3d-method-make-current).
  Holding the outgoing pose on a skip avoids a jump to an unseen final key.
- [Godot AnimationPlayer](https://docs.godotengine.org/en/stable/tutorials/animation/introduction.html)
  stores animations that can change node transforms, materials, visibility and
  calls. We take property tracks and an editor playhead, but moments are data
  events read after a deterministic game step rather than arbitrary calls.

## Steps, things to see and size

1. Reader, binary form and immutable evaluator: a 12-second valley flight,
   pause/skip/start-middle tests; medium.
2. Camera and thing tracks with hand-over: the flight enters from a moving
   player and ends in the player's eyes; medium.
3. Light, fog, sound, subtitles, bars and moments: the complete dawn trial;
   medium, with missing assets and language tests.
4. Editor timeline and live E23/E25 edits: dragged camera keys seen at once;
   large, no graphics change outside the editor.
5. Depth of field and motion blur: measured shots and cut-history tests;
   medium each, only after the renderer inputs are ready.
6. Video texture adapter: one short file on each system, seeking and loss;
   large and later, after licences and native interfaces are approved.

The performance bench has 1,000 keys on 50 tracks. It reports evaluator cost
per picture and allocations, with a goal below 0.05 ms per picture and no
allocation there. JSON is for authoring and following; the shipped binary is
read before the scene starts, so JSON's parse speed is not paid in play.

The first trial is the valley flight above.
