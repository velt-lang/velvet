# A sequence on the game clock

[The dawn flight](examples/dawn.sequence.json) lasts twelve seconds. Its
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

This first part returns camera and thing samples. The game still owns its
camera, loads the cells at `plan.around` and applies each sample itself.
The later tracks and handover are in [the plan](../../docs/epics/E31-sequences.md).
