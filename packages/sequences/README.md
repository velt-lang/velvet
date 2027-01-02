# velvet/3d/sequences

Flights of a camera and moves of things along a timeline, read from a file and played on a game's own clock.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d/sequences
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { Sequence } from "velvet/3d/sequences";

const FLIGHT = `{ "format": "velvet-level 1", "things": [
  { "kind": "sequence", "id": "rise", "duration": 2, "tracks": ["view"] },
  { "kind": "camera-track", "id": "view" },
  { "kind": "camera-key", "id": "low", "in": "view", "at": 0, "place": [0, 1, 0], "between": "straight" },
  { "kind": "camera-key", "id": "high", "in": "view", "at": 2, "place": [0, 5, 0] }
] }`;

function main() {
  const flight = Sequence.read("rise.sequence.json", FLIGHT).play();
  flight.step(1.0);
  console.log(flight.draw(1.0)[0].place.y.toFixed(1));
}
```

```text
3.0
```

## A sequence on the game clock

[The dawn flight](https://github.com/velt-lang/velvet/blob/main/packages/sequences/examples/dawn.sequence.json) lasts twelve seconds. Its
camera looks at the raft as it moves and ends facing a point the game supplies.

```velt
const plan = Sequence.read("dawn.sequence.json", text);
const targets = new Map<string, Target>();
targets.set("player", { place: vec3(68.6, 1.6, 82.0) });
const flight = plan.play({ targets });

// In a fixed step
flight.step(dt);

// In a picture
const shot = flight.draw(t)[0];
camera.position = shot.place;
camera.rotation = shot.turn;
camera.fov = shot.lens;
```

A game can ship `plan.ship()` and load those bytes with `Sequence.open(name, bytes)`.
Each playing has its own clock and reuses the same samples. Read them before
the next draw. Use `play({ at: 6, targets })` to start halfway through,
`flight.paused = true` to freeze the picture and `flight.skip(12)` to
apply the last keys now. Skipping can also go backwards.

The file uses the level envelope with one row per key. A sequence lists its
tracks in the order of the returned samples. Rows may come in any order.
Each key gives its track in `in` and seconds in `at`. The duration in the
header is final. No key may come later, or share a time with another on its
track. Hold the first and last poses beyond their keys.

The first key gives a place. Later keys inherit omitted values. Turns are
XYZ angles in degrees. The lens is a vertical field of view in radians.
A camera can look at a point or an id. A thing track for that id supplies its
place at the same time. For other ids, update the target before drawing.
When the target coincides with the camera the look rotation is `Quat.none`.
Visibility and clip names change at the key.

`between` is the way out of a key. Choose `straight`, `smooth` or `step` for
a cut. Camera paths default to smooth and thing paths to straight.
On a smooth path the camera passes the keys without a jerk even when
successive spans cover very different distances in the same time.
The speed at a key belongs to both sides. A table of 64 distances per
span maps a monotone cubic of time back to the path. Lens, exposure
and turn use the same fraction. `ease` slows the motion to rest within
that fraction of either adjacent span, at most half.

Successive smooth camera turns share one angular velocity at a key.
The slower neighbour limits it. A held direction stays still and a
reversal comes to rest. A straight turn takes the short arc as before.
A `look` target is aimed at in each picture and breaks the run of
precomputed turns.

## Loading the route

Before calling `take`, load the images and sounds and keep the cells along
`plan.around` in reach. A game that holds the whole world, like the valley,
can check once that the route lies inside it and skip the circle below.
A level that streams cells follows one eye. A new call to `around` can
evict a previous place, so use one circle that covers the route and the
player. For a short flight take the player's starting place as its centre.
Find the largest horizontal distance to a route point once and add the
viewing radius and room for the player to move.

```velt
// Once on request
const deadline = performance.now() + 5000.0;
const centre = { x: game.position.x, z: game.position.z };
let far = radius;
for (const p of plan.around) {
  const x = p.x - centre.x;
  const z = p.z - centre.z;
  far = Math.max(far, Math.sqrt(x * x + z * z) + radius);
}
const budget = { make: 2.0, release: 0.5 };

// Once per loading picture, between physics steps
level.around(centre, far, budget);
if (level.missing(centre.x, centre.z, far) || performance.now() >= deadline) {
  cancelFlight();
} else if (assetsReady() && level.ready(centre.x, centre.z, far)) {
  startFlight();
}
```

Keep the game on screen while waiting. On failure report `level.wrong` or
the timeout and keep control. Keep requesting the same circle during the
flight and return to the usual eye after the last blend.

## Giving control back

Use two separate perspective cameras in world space. Keep the controller's
camera and thing poses as the game would have drawn them. Draw the other
camera and apply the shown thing poses to the models.

```velt
const things = new Map<string, ThingPair>();
things.set("raft", { game: raft, shown: shownRaft });
const take = plan.take({ camera: { game, shown }, things, enter: 0.4, leave: 0.6 }, { targets });

// In a step, keep driving the controller or leave it where it is
take.step(dt);

// In a picture, after the game has set its camera, things and targets
take.draw(t);
// Draw shown and shownRaft. Once take.ended is true, use game and raft again.
```

Each `ThingPose` has `position`, `rotation`, `visible` and `clip`. The two
poses must be distinct. A clip name and visibility switch halfway through
a blend. The game handles the named clip. No input or physics changes.

Entry captures the live poses once. The clock runs during entry, which can
last at most the remaining flight. Return takes extra seconds after the last
key and follows the game in each picture. Each duration defaults to zero,
a cut. Both blends use a smooth S curve and take the short turn. Lens and
exposure blend too. Set the other camera settings on `shown` before starting.

Call `take.skip()` to return from the picture on screen, even during entry.
Another skip during return has no effect. `take.ended` becomes true once
the shown poses match the game exactly. Use `plan.play()` for raw samples
and seeking in either direction.
