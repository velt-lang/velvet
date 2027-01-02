# E30: characters

## The shape

The character pipeline must be deterministic and split in two: `advance(dt)`
changes a pose at the game's fixed step, and `show(t)` interpolates it for a
picture. A character is a stack of pose layers. Feet and hands may correct a
clip, but velvet/3d does not ask the physics engine where the ground is. A game
gives that answer.

Keep the dependency direction simple: `velvet/3d` owns pose layers, clips and
the `Humanoid` plan (which node is the left shin, its length and rest turn);
`ragdoll` and `figure` take that plan, while `figure` owns movement and physics.

The existing `Animator`, `PoseLayer`, `Clip`, `ModelInstance` and two-bone
solver are the right foundations. The new velvet/3d layer is `Feet`; ragdoll's
existing `Footing` stays its separate physics work and is not renamed. The
examples below are the proposed public shape, not code to add here.

## 1. Feet on the ground

The game writes a ground query and adds a layer once:

```velt
feet.begin((at) => heightOf(at))
animator.add(feet)
```

`Ground` may instead ray-test and return a height and surface turn. On every
fixed step the layer finds the ground beneath each ankle, turns the foot with
the surface, lowers the hips for the lower foot, and solves the thigh and shin
with the pole direction. It does not search. A planted foot keeps its world
place; a foot with no ground in reach releases over a short, fixed time. By
default it stands when the clip pose is within a few centimetres of its clip
ground and slower than a few centimetres per second, with a gap between the
on and off thresholds. It stands when
`abs(clipGroundSpeed * playing.speed) < standSpeed`, and releases only after
the larger `releaseSpeed` threshold; a speed blend therefore uses the clip's
own playing speed, not picture time. On a stair the airborne foot
lerps from its last footprint to the next valid one and clears an 18 cm edge;
if the ground guess is wrong, the next query corrects it with the same soft
release rather than stabbing through the step.

The test uses slopes, stairs, stones and a missing ground answer. It asserts
that feet do not slide while planted, knees do not bend backwards, hips stay
high enough, and the same fixed steps replay to the same poses at 30, 60 and
144 pictures per second. A golden compares the interpolated picture too.

Cost is two-bone arithmetic and one ground query per foot per step, with no
allocation after settling. It cannot invent ground: a game that returns no
height gets the soft release, and a query that changes between steps is the
game's responsibility. The layer remains a `PoseLayer`, so it runs after the
clip and before display interpolation.

The whole game-facing shape is: `const feet = Feet.make(plan)`;
`feet.begin(ground)`; `figure.feet = feet` (on by default for ordinary
figures); `feet.enabled = false` when physics owns the body; then
`figure.before(dt)` advances it and `figure.draw(t)` shows it. The benchmark
goal is under 3 microseconds per person per fixed step beside the ground
answer, and under 0.5 ms for 100 people, with no allocation after the first
step.

## 2. Borrowed movements

The game builds two plans when loading the models. Give each a label so that
a missing joint can be traced to its file.

```velt
const source = findBones(dancer, "dancer.glb");
const target = findBones(hero, "hero.glb");
const walk = retarget(clip, source, target);
animator.play(walk, { loop: true });
```

The models stand upright and face the same way. For each tracked turn, take
the key into model space through its parent's rest turn and undo the joint's
rest turn. Put that change into the target's axes through its own rest pose.
This also carries cubic slopes, whose lengths matter.

An arm needs its direction too. In the test, the shoulder is at (−0.20, 1.50, 0)
metres and the straight arm is 0.70 m long. The A pose drops 30 degrees, so the
hand rests at (−0.806, 1.15, 0). Aligning shoulder to elbow puts the hand at
(−0.90, 1.50, 0) for the T key and (−0.20, 2.20, 0) when raised. The elbow
inherits the alignment once. Other proportions give other end positions.
The target's `Feet` layer can put the soles on the ground. Hand placement is
separate work in step 7.

For four spine joints going to two, multiply the first two turns in parent
order and put the result on the first target joint. Do the same for the last
two. Going from two to four, use the second and fourth and leave the others
at rest. A single track keeps its keys and interpolation. A product of cubic
rotations generally has no cubic representation. Keep the union of key times,
sample between them at 60 Hz and interpolate the result. A stepped track mixed
with a smooth one also contributes the last representable time before a jump.

The hips take the change from rest in model space, scaled by the ratio of
leg lengths. With a missing ankle use thigh lengths on both models. A separate
root translation adds to the hips. Use uniform scale above the hips. The
default removes the straight horizontal path between the first and last
positions, leaving sway and height. Pass `{ rootMotion: true }` to keep that
travel in the clip. The game still moves the instance root itself.

The test uses different proportions, missing optional fingers, rotated rest
poses and a clip with named hips, feet and hands. It asserts the promised
turns, scaled hips, feet correction, rest pose for an untracked joint and
repeatable local transforms.

The result is a normal `Clip` shared by all instances of the target. An
untracked joint stays at rest. A missing finger can therefore be left out
without shortening the clip. To see the same walk on two bodies, run
`tools/borrow.velt` in `apps/dolls` with an output PNG path and a time in seconds.
The second walker has legs a quarter longer and covers a quarter more ground.

## 3. Layers by body part

A walk or run stays in the ordinary clip player. Add a wave on one arm,
or aim over the run and take a hit on top of the aim.

```velt
const body = findBones(hero);
const arm = BoneMask.below(hero, [body.arms[1].upper]);
const upper = BoneMask.below(hero, [body.spine[0]], { over: 3 });
animator.play(walk);
animator.add(clipLayer(wave, { bones: arm, mode: "replace", loop: false }));
// When the run begins:
animator.play(run, { fade: 0.2 });
const aim = animator.add(clipLayer(aiming, { bones: upper, mode: "replace", fade: 0.1 }));
// On a hit during the run:
animator.add(clipLayer(hit, { bones: upper, mode: "add", loop: false }));
// When the player stops aiming:
animator.remove(aim, { fade: 0.2 });
```

A mask belongs to the target model and can be shared by all its instances.
`only` takes the named joints alone. `below` includes their descendants.
With `over: 3`, weight grows from one third at the root of each branch to
two thirds and then full weight. Without it, every selected joint takes
full weight. Moving a parent still carries its children in space.

Layers act in insertion order. Each replaces only the keyed local parts
of the pose it receives, or adds the change since the clip's first pose.
For a flinch that starts crouching, this keeps the crouch out of the run.
For motion authored against the model's rest pose, use
`clipLayer(hit, { bones: upper, mode: "add", from: "rest", loop: false })`.
Addition applies the displacement and postmultiplies the local turn by
the change in rotation. It leaves scale alone.

A layer has its own `playing` clock. A one-shot fades out over its last
0.1 seconds of playback unless given another `fadeOut`. Removing a loop
with a fade uncovers the pose underneath over that many seconds. After
the final window the next full step drops it. Pictures within the window
can still interpolate all the way to zero, also with `animator.every > 1`.

Test a walk with a wave, an aim with a hit, both orders on a shared joint,
and a fade shown at several fractions of a step. Count allocations after
warm-up and compare 200 walkers with the player before this change.
For local layers only masked tracks are sampled, once per full step.

Run `tools/borrow.velt` in `apps/dolls` with an output PNG and `layers` to see
one stride side by side with the aim and then with recoil over the aim.

### Aim through a walk

Use `space: "model"` to hold a keyed turn level as the hips rock. With
the default `"local"` the aim follows the hips. Positions and sizes stay
local either way.

```velt
const hold = animator.add(clipLayer(aiming, { bones: upper, mode: "replace", space: "model" }));
const gaze = animator.add(new LookAt([neck, head], { front, up: UP, limit: 1.1 }));
const arm = animator.add(new LookAt([shoulder, elbow], { axis: alongForearm }));
// Before advance, in each step. Set at to null to let go.
gaze.at = point;
arm.at = point;
```

In model space, sample the clip's turns through its own parents, even
outside the mask. Fill missing turns from rest. Keep the incoming turns
before changing any. For addition, apply the change from the first pose
or rest once to each incoming turn. Work back into local turns through
the actual parent, from the body outwards. A joint without a key follows
its parent. Only a layer that asks for this needs the extra tables.

For a point, turn a chain first. One pose works at any distance without
authoring four directions. `front` is the direction in the model's rest
pose, `axis` the local direction on the last joint. Give one or the other.
Either takes the shortest turn unless given `up` in model space. With
`up: UP` even a head tilted by the clip straightens towards model up.
Near vertical the correction fades. Directly behind, the first turn
goes towards up crossed with front. Keep that side until the target is
clearly across the back. The next chain sees the result of the first.

The line starts at the last joint. Next, allow an offset for an eye or
tool so that a very close target is hit too. A library of directional
poses could then supply the rest of the body's movement.

Test a rocking parent, both chain orders, the poles, the seam behind,
turn speed, letting go and fractions of a four-step window. Count blocks
while setting the point and drawing between steps. Run the same picture
tool with `aim` to see model and local turns, then a high target first
without and then with roll correction.

#### How others do it

[Unity Aim Constraint](https://docs.unity3d.com/6000.0/Documentation/Manual/class-AimConstraint.html)
uses an up direction to control roll.
[Animation Rigging Multi-Aim](https://docs.unity3d.com/Packages/com.unity.animation.rigging@1.2/manual/constraints/MultiAimConstraint.html)
lets the rig choose its local aim axis.
[Godot LookAtModifier3D](https://docs.godotengine.org/en/stable/classes/class_lookatmodifier3d.html)
limits turns and interpolates transitions. Here one point in the world
drives the existing chain, timed and shown by the animator.

## 4. Moments

A clip carries named moments, separate from transform tracks. Since glTF has
none, a small E26-format file beside the model supplies them; a tool can find
foot-down moments from the standing rule in step 1 and write the result.

```velt
clip.moments = [{ id: "left-foot-down", at: 0.31 },
                { id: "blade-hit", at: 0.74 }]
animator.events // the list produced by advance(), read once by the game
```

`advance(dt)` reports every moment whose time boundary was crossed, including
several crossings in one long step. Looping wraps the interval; reverse playback
reports the same ids in reverse order. A moment is reported once per crossing,
not once per rendered picture. Events are a list read after the step, not
callbacks, keeping the E19 update order deterministic.

The test uses small and large `dt`, loop boundaries, reverse playback and a
clip with two moments at one boundary. It asserts the same crossing sequence,
with no duplicate from interpolation or display rate.

Cost is a cursor and a short event list per playing clip. It cannot promise a
physical hit: it tells the game what the authored clip crossed.

## 5. Walking to running

A `Stride` is a pose layer. The base is whatever `Animator.play` is playing,
or the rest pose. Add the stride first, then feet, arms and aim. One game
can let the body set the distance and play a jump underneath the stride.

```velt
const body = findBones(hero);
const walking = { clip: walk, left: 0.08, right: 0.61, metres: 0.65 };
const running = findStride(body, run);
const gait = animator.add(new Stride(body, [walking, running], { stand }));
// On take-off, play the jump under the fading stride.
if (takeOff) { animator.play(jump, { loop: false }); gait.fadeTo(0.0, 0.1); }
if (landed) { gait.fadeTo(1.0, 0.12); }
gait.walked(distanceAlongHeading, dt);
animator.moveTo(position, turn);
animator.advance(dt);
```

The game gives signed travel along the ground in the direction the body
faces, in model units. A push back rewinds the same movement. Without a
body, move the root by the distance returned by `gait.step(speed, dt)`
instead of calling `walked`. Use one call per fixed step. A blocked walker
holds phase and settles to stand over 0.2 seconds. On starting again the
foot that was behind swings first. When returning from a jump the lower
ankle in the base pose takes the first contact. The left wins a tie.
During a fade out, travel keeps advancing the step until the weight is zero.

Give one or more in-place clips. For each, mark one left and one right
contact in seconds from the beginning of the file. The file may start
mid-step. `metres` is the distance of **one** step, half the distance from
left to left. At load time `findStride` can sample a cycle on level ground.
It looks for one low, steady backward sweep per foot. Follow the ball
of the foot, estimated from the leg length, because the ankle can turn
around a planted shoe. Mark uncertain
contacts by hand. Trim several cycles to one and remove forward root
travel first. For a borrowed clip, retarget first and measure on the
wearer.

The natural speed is twice the step length divided by the duration.
Blend only the neighbours of the current speed. Ease the choice of
movement while using the full distance travelled. Divide distance by
the blended step length to advance phase. Phase 0 to 1 goes from left
to right contact in each clip and 1 to 2 returns to the left, wrapping
through the file end when needed. A 1.1 second walk and a 0.7 second run
therefore agree at both contacts even with unequal halves.

An ankle moves in an arc when the thigh turns. At load time measure both
ankles from contact to mid-stance for each neighbouring pair at a quarter,
half and three quarters of the blend. Keep the difference from a straight
blend of the two sweeps. Interpolate this correction between weights,
leaving each supplied length unchanged at its own speed. This adjusts the
forward pace. It cannot remove a sideways twist or a slide in the source.

Below walking speed, the walking weight is the square root of the speed
ratio. Below a quarter of walking speed, use twice the ratio to keep half
the walking cadence. The remaining weight is standing, by default at rest.
Above running speed, keep the last stride and take steps more often.
In a crowd, use `Stride` and linked `Feet` up close and save work by playing a plain walk clip farther away.
A mask in `bones` works like a clip layer. The optional `weight` and
`fade` set its initial influence and fade-in time. `fadeTo` keeps the
layer available. `animator.remove(gait, { fade: 0.2 })` retires it.

The phase changes in fixed steps even when `animator.every` skips pose
samples. `show(t)` interpolates two saved poses. After warm-up the
tables stay in place. The tests compare the steps at 30, 60 and 144
pictures per second and count allocations. Existing games opt in by
adding a layer. Figure states keep their own walk.

Run `tools/stride.velt` in `apps/dolls` with a PNG path for five speeds and
the last contacts, blue for left and red for right. Pass `measure` and
the folder of fetched people for the ankle and ball of the foot on a
plane, first without `Feet` and then with it after `Stride`. The held count
shows how many samples had a planted ankle. Compare the walk at its supplied
pace with twelve speeds through the blend. Measure horizontal displacement
from landing to 64% of the step, when the runner takes off. For the ball
start at 18% to leave out the heel strike. It is a point 13 cm forward and
7 cm below the ankle on the reference body, scaled with the model.
There is no toe joint requirement.

Next, the moments of part 4 can report the crossings of 0 and 1 once
per contact. Turning and sideways steps need directions as well as speed.

### How others do it

[Unity blend trees](https://docs.unity3d.com/6000.0/Documentation/Manual/class-BlendTree.html)
expect contacts to line up in normalised time.
[Godot BlendSpace1D](https://docs.godotengine.org/en/stable/classes/class_animationnodeblendspace1d.html)
blends two neighbouring points and offers synchronised cycles. Here one
phase driven by distance maps to the two contact intervals separately.

### Holding the ball of the foot

The ankle can roll over a planted shoe. In the twelve-speed trial above,
ordinary Feet held the imported ankle for none of 308 samples at the
ball at 1.9 m/s. At 1.1 m/s it held the ankle in all 457 samples but
the ball still moved 10.90 mm.

```velt
const feet = animator.add(new Feet(body)); // after adding gait
feet.begin(ground);
feet.follow(gait);
```

Call `follow` once with the stride earlier on this animator. It measures
how long each shoe stays low and sweeps back from its contact mark.
For a clip with known timing give the `StrideClip` a field such as
`support: { left: 0.62, right: 0.67 }`. Each length is in steps from that
foot's mark to lift-off, greater than zero and less than two. One step
ends at the next foot's mark. Under one allows flight, over one lets
both feet stand. Blend the lengths with the same weights as the pose.
Read the current phase even in reverse.

On contact keep the ball's world point on the moving support. Each step
and picture, subtract the ankle-to-ball vector turned with the foot and
the ground. That gives the ankle goal for the leg solve, so the heel
can roll. By default the point is 13 cm forward and 7 cm below the
ankle at rest, scaled by the model's units per metre. To use the rest
position of a joint on each shoe, pass the names under the ankles in
`feet.follow(gait, { left: "LeftToeBase", right: "RightToeBase" })`.

The knee turn and reach limits still apply. Lift-off, losing the ground
and fading the stride release the print. When the walker has settled,
the ordinary ankle test takes over. It also takes over for the base
clip once the stride reaches zero weight or leaves the animator.
Without `follow` it decides throughout.
In `dolls`, `measure` shows the same intervals with the link as a third
case, including how many samples held the foot.

### Keeping the whole shoe above ground

Measure once for each model and share the pair among walkers.

```velt
const soles = new Soles(body);
// For each nearby walker, after adding Feet:
feet.fit(soles);
```

Each shoe has a heel, ball and toe measured from the mesh at rest.
For each part keep only corners that can be lowest within 80 degrees
of upright. Only corners with the same joints and weights compete.
Each step asks for ground at those three places, so one end can stand
on a higher tread while the middle is over a gap. On a continuous plane
use `feet.fit(soles, { plane: true })` to share one answer per foot.
The usual look ahead on a swing can still ask once more. Pictures use
the corrections from the steps. At `animator.every` above one the
correction fades and the questions stop.

The footprint still follows the same mark. Limit the turn around it
when one end would cross the ground. Lift by any remaining overlap
before solving the legs. Let the knee finish bending if the shin would
otherwise force the shoe through the floor. Ease the correction away
as the foot lifts. Where the toe and ankle share a corner, use both
weights. A ridge between ground samples can still cross the surface.

The `measure` run compares the lowest corners of both shoes throughout
each step, including the picture halfway through. The strongest joint
identifies each shoe and all the skin weights determine the height.
The ball still has the same contact interval as before.
Run the walkers bench with `shoes` for the extra cost on 25 nearby walkers.
Give it a walker's `.glb` as the next argument to include that model.

The hull is a load-time cost. Exact doubles are removed first, but the
work can still grow with the square of the number of different corners
in a group. A stress case with 5,000 distinct points on a convex bowl,
all in one group and all kept, took about 2.54 seconds for that hull.
Measure once before play and share the pair. The two shoes of the
imported walker together took about 0.56 ms at the median.

## 6. A state machine in a file

The game decides whether a jump succeeded and moves the body. The machine
chooses a pose for what happened. It can show a fall after walking off
a ledge even if nobody pressed jump. A game using Figure's states today
keeps them. The first machine controls the whole pose. A masked machine
for the arms, such as a reload while running, comes later.

### One definition for many people

Use E26's JSON envelope, one thing per line, links by stable id. For example,
the first piece can read this complete `walker.states.json`.

```json
{"format":"velvet-level 1","things":[
{"id":"walker","kind":"machine","version":1,"start":"rest"},
{"id":"speed","kind":"input","type":"number","default":0},
{"id":"rest","kind":"state","clip":"stand","loop":true},
{"id":"moving","kind":"state","clip":"walk","loop":true},
{"id":"go","kind":"rule","from":"rest","to":"moving","when":[["speed",">",0.1]],"fade":0.2},
{"id":"stop","kind":"rule","from":"any","to":"rest","when":[["speed","<",0.05]],"fade":0.2}
]}
```

The game supplies a `Map<string, Clip>` called `moves`. The two entries
here are `stand` and `walk`. To play the file in `apps/dolls/tools` use

```velt
const definition = readStates(name, text, moves);
const machine = definition.bind(animator);
const speed = machine.number("speed");
// After moving the body, once per fixed step
speed.set(metresPerSecond);
machine.step(distanceAlongHeading, dt);
animator.advance(dt);
// For each picture
animator.show(t);
```

In code, `StateMachine.make(rows, moves)` takes `StateRows` with the
machine's `id`, `start`, `inputs`, `states` and `rules`. An input has an
`id` and an `initial` number or boolean. A state has an `id` and a `clip`.
Rules have the same fields as in the file, without `kind`. Bind once
per actor. Resolve `number` and `flag` once and keep their handles.

The player owns the base clips for the life of the animator. A second
binding, `play` or `stop` throws. Pose layers still run on top. Inspect
`state`, `rule` (the last rule taken), `elapsed`, `weight` and `outgoing`
after a step. An empty outgoing id means the current loop has full weight.
The first version uses seconds and ignores the distance reserved for
Stride. It accepts looping clips and uninterrupted fades only.

### Later movements

In the later `runner.states.json` the ground state covers standing, walking and
running. The game has already bound the movements called `travel`, `leap`
and `drop` to this model.

```json
{"format":"velvet-level 1","things":[
{"id":"runner","kind":"machine","version":1,"start":"ground"},
{"id":"down","kind":"input","type":"bool","default":true},
{"id":"rise","kind":"input","type":"number","default":0},
{"id":"ground","kind":"state","stride":"travel"},
{"id":"jump","kind":"state","clip":"leap","loop":false},
{"id":"fall","kind":"state","clip":"drop","loop":true},
{"id":"takeoff","kind":"rule","from":"ground","to":"jump","when":[["down","==",false],["rise",">",0]],"fade":0.1},
{"id":"ledge","kind":"rule","from":"ground","to":"fall","when":[["down","==",false],["rise","<=",0]],"fade":0.1},
{"id":"apex","kind":"rule","from":"jump","to":"fall","when":[["rise","<=",0]],"fade":0.08},
{"id":"land","kind":"rule","from":["jump","fall"],"to":"ground","when":[["down","==",true]],"rank":1,"interrupt":true,"fade":0.12}
]}
```

### Checking the definition

The optional `packages/characters` in row 3 needs `velvet/3d` and `levels`.
Neither needs it. The reader uses `LevelFile.parse` and feeds the same
checker as code in `src/rows.velt`. The players share the checked table.
Each actor has its own clocks and weights.

Require one machine, a known version and start, unique ids, one movement
per state, finite numbers, non-negative fades in seconds, integer ranks
and links of the right kind. Reject unknown fields and empty tests.
A rule's `from` takes one state id, a non-empty list of distinct ids or
`"any"` for every state except its destination. Reserve `any` as a state id.
Reject an explicit self-link. All three forms use the same ordering.
Every comparison must pass. Booleans take `==` and `!=`. Numbers also take
`<`, `<=`, `>` and `>=`. Reserve `elapsed` for seconds in the state and
`ended` for the end of a non-looping clip. No expressions or calls.
Report errors together, for example
`walker.states.json:6: go: "when[0]" unknown input "pace"`.
A bad first load gives no player. Code gets the same errors by row id.

### One decision per fixed step

For the later runner the same game loop sets two inputs.

```velt
const machine = definition.bind(animator);
const down = machine.flag("down");
const rise = machine.number("rise");
// After moving the body, once per fixed step
down.set(onFloor);
rise.set(verticalSpeed);
animator.moveTo(position, turn);
machine.step(distanceAlongHeading, dt);
animator.advance(dt);
animator.show(t); // only when drawing
```

Inputs last until set again. Nothing is queued. For a jump press during
a fade that cannot be interrupted, the game keeps `wantJump` true until
the machine enters `jump`, then clears it. The game still decides whether
a take-off is possible.

1. In `src/player.velt` latch inputs and read the logical clocks left by
   the previous step. Inputs keep their last values. Of the current state's
   true rules take the lowest rank (default 10), then the first rule id
   in byte order. No second hop even with zero fade. Reordering lines is safe.
2. On entry the destination becomes current at time zero. Finish a fade
   before testing any more rules. Later, during a fade, consider only
   outgoing rules marked `interrupt` with a strictly
   lower rank number than the rule being faded. Thus landing can cut a
   short jump, and wins over the apex. A blocked rule is tested afresh
   next step. There is no queue of old requests.
3. Fade linearly from the weights actually reached. Keep outgoing clips
   running as their shares fall to zero. Later, on interruption take those shares
   as the new start, with no reset to a full source pose. Zero seconds cuts
   at once. A one-shot holds its last pose until a rule wins. Use bounded
   storage allocated at bind time. Keep one slot per state and continue
   its clock if re-entered while still contributing to the pose.
4. When stride states arrive, advance the base clips, then the stride over them, then `Feet`, masked
   arms and aim. Give `Stride.walked` the signed distance actually covered
   even while fading. Its weight is the ground share. Blend the base clips
   in proportion to their remaining shares. Return on the lower foot.
   Ground queries, targets, travel and physics stay in code. Release feet
   in the air. Let physics take the body on a fall into ragdoll.
5. The game steps its machines and calls `animator.advance(dt)` once.
   No machine calls it. The logical clock runs every
   fixed step even when `every > 1`. Never read the animator's predicted
   clip time to choose a rule. `show(t)` only interpolates. No text parsing,
   name lookup or allocation in a steady step or picture.

### Restart at a step boundary

After `animator.advance(dt)` call `const saved = machine.save()`. Reuse
its storage with `machine.save(saved)`. A player of the same definition,
revision and model can call `machine.restore(saved)` before the next
picture or step. Both clocks, fade, inputs, root and sampled poses travel
together, including the schedule for `every > 1`. A save lives only in
the running program. Restore compares the table and model by identity,
so a save cannot yet be sent to another player over the network.
Saving or restoring a player with pose layers throws.

For a future file or network checkpoint, check the format, machine revision, rig, clips and
layer order before changing anything. Use stable ids and exact number bits.
A mismatch needs the original assets or a fresh agreed state. Restore after
the body, before N+1, without entering a state again or firing a moment.

- Keep inputs, current id and elapsed time, the rule in flight, its rank,
  time, duration and starting weights, and all live clip times, speeds,
  loop flags, weights and rates. Save moment cursors when part 4 lands.
- A setter for `Stride.phase` alone would lose the next step. Add paired
  save and restore for phase, idle clock, speed used for blending, pair and
  mix, settling time, rear foot, return and removal flags, fade and both
  poses. Include the sampled endpoints used to decide the rear foot.
- Give Animator and each stateful layer the same contract. Keep root and
  pose endpoints, window position and look-ahead, layer order, foot holds,
  releases and knee corrections, aim target, side, turns and spin. Refuse
  a snapshot if a live layer cannot save. Never copy a callback or GPU id.

For E32 the game records inputs, travel, ground answers and targets by
step, or restores the world that supplies them. A peer can replay from
a shared checkpoint and numbered inputs. Request a new checkpoint on a
gap. The first guarantee is identical poses on the same build with the
same assets, steps, sampling schedule and answers. Compare other systems
before promising the same bits there.

### A save while playing

Pass the saved text to `definition.change(name, text)` between steps.
It returns true on installation. False with empty `definition.trouble`
means the text was unchanged. Otherwise the error explains what to mend.
Rules can change while playing. Changing a state id, its clip, or the
names or types of inputs needs a new binding. A new start or default
applies to new players. Existing players keep their clocks and inputs.

Later expose the file watcher behind E26 through a small
public adapter. `followStates` reads each saved revision off the drawing
thread. Validate and bind the whole replacement before the next fixed
step takes it. A bad save leaves the last good machine running. Report its
location and try the next save. Install a revision once for all its users.
Keep compatible input slots, current state, clocks and weights by id.
Let a fade already begun finish with its old duration. If a live movement
is removed or changes kind, fade from the last pose to the new start in
0.1 s and explain why. A changed threshold applies on the first new step.
No build or restart. Close the watch with the machine.

Ship the same checked table with a version, no watcher. In a recorded
session pin the revision or record the replacement and its exact step
for all players. Never take a local edit during replay.

### First pull request

Start with two looping clips, typed inputs, ties and a non-interruptible
fade. Use `stand` to `walk` above 0.1 m/s and back below 0.05 m/s.
Read the file or build the same rows in code. Include a live text
replacement and a save halfway through a fade. Refuse unsupported rows
until their part lands. Show the state, winning rule and both weights
beside one walker in `dolls`. Then add interruptions, one-shots, the stride
and layer snapshots, disk following and the shipped form. The state
editor can use the same ids later.

| Test | Break that must fail it |
| --- | --- |
| File and code give the same steps. A missing target names file, line, rule and field. | Skip link validation. |
| Two true rules still choose the same id with lines reversed. A zero fade takes one hop. | Choose by file order, then allow a second hop, separately. |
| At 60 steps/s a 0.2 s fade has equal shares after six steps. | Use the destination at full weight on entry. |
| Replace one threshold, repeat the save, then break a link. The last good revision keeps playing. | Reset clocks on every save, then install a bad revision. |
| Restore mid-fade into another machine. Compare every joint at every step and between steps at 30, 60 and 144 pictures/s, with `every` 1 and 4. | Omit the source clock, then omit the sampling window. |
| Count the heap after warm-up through repeated changes of state. | Allocate one playing slot per crossing. |

With the next parts, force a landing mid-fade, replay a stop during an
uneven stride and compare a planted foot and aim across a restart. Break
each saved field in turn. Compare shipped and text traces. For disk saves
wait for a revision with a deadline.

### How others do it

- [Unity transitions](https://docs.unity3d.com/6000.0/Documentation/Manual/class-Transition.html)
  pair conditions with a blend duration and allow interruption. We take
  both, with one explicit rank rule so a landing is easy to trace.
- [Godot state transitions](https://docs.godotengine.org/en/stable/classes/class_animationnodestatemachinetransition.html)
  allow named conditions, priorities and expressions. We take named values
  and priority. A short list of comparisons can be checked at load time.
- [XState guards](https://stately.ai/docs/guards) choose the first passing
  alternative. We make the order independent of file layout so two edits
  can be joined safely. Its [persistence](https://stately.ai/docs/persistence)
  includes child state. We plan to extend checkpoints to every live layer.

## 7. Hands and faces

Hands use the same named chains, masks and two-bone correction as feet. A
future `Reach` layer should take a target and a pole, preserve the hand when it
is holding, and release softly when the target disappears. Scene3d needs the
joint pose and target transform, not an inventory or interaction rule.

Faces use glTF morph-target names and weights as another layer. Scene3d needs
the model's morph buffers and interpolation; the game decides expressions and
phonemes. Tests should verify that a facial layer does not alter body joints
and that missing optional morphs are reported without breaking body animation.

`figure`'s existing walk, slope bends, stumble, fall and rise remain the game
movement. `Feet` is on by default while the figure is ordinary; it is off
while ragdoll physics owns the body, and is re-enabled on recovery. A layer
must not fight a physics-owned pose.

## How others do it

- [Unity Avatar Masks](https://docs.unity.com/en-us/engine/6000.0/manual/animation-section/animation-mecanim/avatar-creationand-setup/class-avatar-mask)
  select body regions or transforms. [Animation Layers](https://docs.unity3d.com/6000.0/Documentation/Manual/AnimationLayers.html)
  can override or add to earlier layers. We use both modes and build the
  masks from the model's own joint numbers so they work on any skeleton.
- [Godot AnimationTree](https://docs.godotengine.org/en/stable/tutorials/animation/animation_tree.html)
  filters tracks for Blend2 and OneShot. [OneShot](https://docs.godotengine.org/en/stable/classes/class_animationnodeoneshot.html)
  can fade before the end of the clip. We use that timing and let the
  existing pose stack decide which layer sees which earlier changes.
- [Unity Animator](https://docs.unity.com/en-us/engine/6000.7/manual/animation-section/animation-mecanim/class-animator)
  separates controller playback, update mode and culling. We take the explicit
  update/display boundary, but keep the game API smaller than a controller
  asset.
- [Unity humanoid retargeting](https://docs.unity.com/en-us/engine/6000.7/manual/animation-section/animation-mecanim/avatar-creationand-setup/retargeting)
  reuses clips through configured Avatars and a standard hierarchy. We take
  named plans and rest-pose mapping, without requiring a separate editor asset.
- [Unity Animation Rigging](https://docs.unity3d.com/Packages/com.unity.animation.rigging@1.2/manual/index.html)
  uses ordered constraint rigs for procedural and world interaction. We take
  ordered pose layers and use the app's ground function instead of a rig graph.
- [Godot AnimationTree](https://docs.godotengine.org/en/stable/tutorials/animation/animation_tree.html)
  provides blend trees, state machines and filtered tracks. We take masks and
  data-driven transitions, but keep the state machine in the E26 line format.
- [Godot skeleton retargeting](https://docs.godotengine.org/en/stable/tutorials/assets_pipeline/retargeting_3d_skeletons.html)
  uses bone names, rest poses and profiles, including scale normalisation. We
  take those validation rules and the named humanoid plan.
- [ozz-animation runtime](https://guillaumeblanc.github.io/ozz-animation/documentation/animation_runtime/)
  samples, blends and converts local poses with data-oriented jobs; its
  [blend example](https://github.com/guillaumeblanc/ozz-animation/tree/master/samples/blend)
  keeps walk and run in sync and supports partial blending. We take local pose
  sampling, phase synchronisation and joint weights, while retaining Velt's
  fixed-step `advance`/`show` contract.

## Order and decisions

1. Feet: medium; one pose layer, ground contract and golden tests.
2. Retargeting: medium; named plans, rest poses and validation.
3. Body-part layers: medium; masks, additive blending and ordering.
4. Moments: small; authored crossings and event-list tests.
5. Walk/run: medium; phase data and speed blend.
6. State machine: medium; two clips first, then layers, replay and live files.
7. Hands/faces: small contracts first; implementation follows the earlier layers.

After each step one can look at: (1) a person walking up the valley path and
the stairs in `dolls`; (2) two differently shaped bodies side by side with one
borrowed walk; (3) a walking lower body with aiming and recoil; (4) a footstep
and blade-hit event log; (5) a continuous walk-to-run pass; (6) a walker
with its state and weights; (7) a reaching hand and a changing face.
Everything follows the existing E19 and E26 contracts.
