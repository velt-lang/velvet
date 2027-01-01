# E19: the engine, and what plugs into it

**Goal:** Velvet is a full game engine whose features are parts: a game adds the ones it wants, pays for no other, and
anybody can write one outside this repository with the same means as we do. Ragdolls are the first part built this
way, because they need everything at once: skeleton, animation, physics and the change between them.

**Status:** a proposal. Names may change until task 1 is merged; then they go into `docs/contracts/README.md`.

## What is there, and what is missing

| There | Missing |
|---|---|
| `velvet/scene3d`: objects, skins, clips, an `Animator` that fades between clips | The `Animator` writes straight into the world. Nothing can come between the clip and the picture. |
| `velvet/scene3d/physics`: bodies, `ball` joints with a cone, `hinge` joints with limits and a motor, a `Character` that walks | No limit on twist around a `ball` joint's own axis, and no motor that turns one towards a pose |
| `velvet/scene3d/game`: `Loop`, `Input`, cameras | Each game calls its systems by hand and in an order of its own |

## Rules for the API

1. **Simple things take one line, and every step below that is public.** Who wants a person that falls writes
   `figure.fall()`. Who wants other bones, limits or muscles uses the same classes that `Figure` uses.
2. **A part gets what it needs in its constructor.** No names in strings, no global registry, no looking up at run time:
   a missing part is an error of the compiler.
3. **Parts don't know the game.** It holds them; a way back would be a circle, and circles leak in Velt.
4. **What happened is a list that is read after the step,** as `World.events` in the physics. No callbacks that keep
   objects alive or change the world in the middle of a step.
5. **The same input gives the same game.** Whatever the physics feels moves in steps, never in pictures.
   For what each new package must keep to repeat a step, see [A rule for packages starting now](E32-online.md#a-rule-for-packages-starting-now).
6. **Nothing is allocated in a step or a picture** once a scene has settled. Each part has a test that counts.

## 1. `Game` and `Part` (`velvet/scene3d/game`)

```ts
/** Does nothing: a part overrides the stages it needs. */
export class Part {
  /** Before the physics: decide, push, set motors. */
  before(dt: f64): void {}
  /** After it: read where things are now, and what touched. */
  after(dt: f64): void {}
  /** For a picture, `t` of the way from the last step but one to the last. */
  draw(t: f64, seconds: f64): void {}
  /** Taken out, or the game ends: give back its bodies, its objects and what it has on the graphics card. */
  dispose(): void {}
}

class Wind extends Part {
  override title(): string { return "Wind"; } // its name in an error and in the tools
  override before(dt: f64): void { … }
}

const game = new Game({
  input,
  physics: (dt) => bodies.step(dt),          // between `before` and `after`
  picture: (t, seconds) => show(t, seconds), // after the parts' `draw`
});
const wind = game.use(new Wind(bodies, { speed: 6.0 }));
const crowd = game.use(new Figures(scene, bodies));
await game.run(win);
```

`Part` is a class and no interface because Velt's interfaces have no methods that may be left out (tried, 2026-12-23).
`use` gives the part back with its own type, so `crowd.add(…)` is checked. Inside a stage parts run in the order in which
they were added. `Loop` stays as it is, for who wants to do all of it alone.

- **No engine behind it:** the physics and the picture are functions, so a game in 2D, or with another physics, pays for
  neither, and `velvet/scene3d/game` depends on nothing new.
- **End:** `remove` takes a part out and disposes it, once the stage that runs is through. When the game ends it disposes all of
  them, the last one first, as later ones may stand on earlier ones. A test counts bodies, objects and GPU memory before
  and after.
- **Events:** `event(e)` gets every event of the window before the input does, the last part first, also while the game is
  paused; true: it was for this part. For menus, consoles and tools. What the physics feels goes through the `Input`, in
  steps (rule 5).
- **By itself:** a part that is through, such as an explosion, sets `done` and is taken out after the stage. `game.dispose()`
  ends `run` too, and the window stays open: a menu may follow.
- **Later, in a package that knows `velvet/scene3d`:** a ready-made `picture` for a window, a camera and a renderer, which also
  gets over a lost graphics card.
- **Pause and slow motion:** both are the `Loop`'s, `paused` and `speed`. No steps while it is paused, but `draw` goes on
  when a picture is asked for, so that a camera and a menu still move. `seconds` in `draw` is real time, `dt` the game's.
- **Errors:** when a part throws, the game ends, disposes its parts and says which part and which stage it was. It never
  goes on after half a step.

## 2. Poses with layers (`velvet/scene3d`)

A `Pose` holds a place for each node of a model. The `Animator` fills it from the clips, then each layer may change it, and
only then it goes into the world:

```ts
/** Does nothing: a layer overrides what it needs. */
export class PoseLayer {
  /** In a step, before the physics: what the clips and the layers before this one want. */
  advance(pose: Pose, dt: f64): void {}
  /** For a picture, `t` of the way between the last two steps. */
  show(pose: Pose, t: f64): void {}
}

const looks = animator.add(new LookAt([neck, head]));
// In each step:
looks.at = player.position;
```

- The order of layers has a meaning: what comes before a ragdoll is what its muscles want, what comes after it changes the
  picture only.
- `Pose` gives and takes places both against the parent and in the model's space.
- Without layers an `Animator` costs what it does today. That is measured, not assumed.
- The `Animator` has the same two: `advance(dt)` in a step, `show(t)` in a picture. `update(seconds)` does both, as now.
  Without this split muscles would pull towards a pose that depends on the display's rate, against rule 5.

The same layers later carry feet that find the ground, hands that hold something, and looking at somebody.

## 3. Joints for bodies (`velvet/scene3d/physics`)

- **Rest:** `rest` in `JointOptions` is `b`'s turn seen from `a` that counts as 0; default: how they stand now. A doll begins
  in the middle of a run, and its bent knee must not become the straight one.
- **Twist:** `ball` gets `twistMin` and `twistMax`: how far it turns around its own axis.
- **Drive:** `ball` and `hinge` are pulled towards a turn like by a damped spring, with at most so much torque: a muscle.
  - `setDrive(joint, { frequency, damping, most })` says how strongly, and is called seldom. `frequency: 0` with a `most`
    above 0 is a brake: a limp doll has a weak one, or it dangles for long and never sleeps.
  - `setTarget(joint, turn, spin)` says where to, in each step: `b`'s turn seen from `a`, and how fast that turns itself, so
    that limbs don't lag behind the clip. `setTargetAngle(joint, angle)` for a hinge. Bodies wake only if it changed.
  - `frequency` counts for the joint's two bodies, not for what hangs on them: choose it for the weight of the whole limb.
  - A hinge has a drive or a motor, whichever was set last.
- **Group:** bodies with the same `group`, other than 0, never push each other: the two thighs of a doll, or a `Character`
  and its own doll.

All of it is useful without people: doors that close, cranes, suspension, robots.

## 4. Ragdolls (`packages/ragdoll`)

```ts
const plan = RagdollPlan.humanoid(model);           // once for each model, shared by all who wear it
const doll = animator.add(new Ragdoll(bodies, plan));

doll.limp();                                        // falls
doll.drive(1.0);                                    // muscles hold the animation's pose
doll.follow(plan.limb("hips"));                     // this part goes where the clip says, whatever pushes it
doll.free(plan.limb("left arm"));                   // and this one has its muscles only
doll.setStrength(plan.limb("left arm"), 0.2);       // weak ones: it hangs
doll.hit(doll.partOf(hit.body), hit.point, impulse); // pushes the part that was hit
doll.stop(0.4);                                     // back to the clips, from how it lies
```

- A **plan** says which bones get a body, its shape and weight, and how far each joint goes. `humanoid` finds the bones by
  their names (Mixamo's, a Biped's, and others that say what a bone is) and the shapes by the skin; each entry can be changed, and a plan
  can be written by hand for a dog or a crane. If it can't find a bone it says which, and which names it saw.
  Blender's Rigify calls the whole back `spine`, `spine.001` and so on: there the hips are where the legs hang on it, the chest where the
  arms do, and what goes on from there is neck and head. Its `DEF-` bones have to hang on each other as in its metarig.
  Limbs are handles of the plan: `plan.limb("left arm")`, which throws if there is none. Ask once and keep it.
- A `Ragdoll` is a pose layer: in a step it reads the pose that the clips want, for a picture it writes the one that the
  bodies have. Bones without a body (fingers, face) keep moving by the clip; those between two with one, as the upper ones
  of a back, stay as they were when it began.
- It writes turns only, and a place for the first part alone: joints give a little under load, and that would stretch the skin.
- Muscles work between parts, so nothing holds up the hips. A figure that stands or walks has parts that `follow` the clip,
  and a shot hits the arm and not a capsule around the whole person.
- It has bodies only while it is on. When it begins, they stand where the parts were seen last, with the speed that each
  bone had: nothing jumps, and somebody who runs falls forwards.
- **Limits:** all joints of the physics give way when a body lands on the end of a limb, by up to 9 degrees in 100 falls. So they
  begin to stop up to 11 before the plan's limits, and who began further round is brought there within a fifth of a second. The plan's
  number is where a part really ends.
- A hit gives a part no more than 9 m/s; what is left goes to the part it hangs on. A lorry against a hand throws the person.
- A plan is in the model's units; a doll makes its shapes for the scale of its instance, which must be the same in all
  directions. Its weight is an option.
- The parts of one doll don't push each other: an arm can lie in the chest. Dolls at rest sleep.
- `dummy()` is a person made by code to try things on, on 19 bones of ours.

## 5. People (`packages/figure`)

A `Figure` is a model with an `Animator`, a `Character` and a `Ragdoll`, and changes between them; `Figures` is the `Part` that
holds a game's, and `FigureKind` what all of one model share:

```ts
const kind = new FigureKind(model);                 // its plan and its movements
const crowd = game.use(new Figures(scene, bodies));
const anna = crowd.add(kind, { position });
anna.walk(vec3(1.2, 0.0, 0.0));                     // in a step; it holds
anna.hit(point, impulse);
anna.bump(way, 1.1);                                // somebody ran into them: metres a second
```

| State | Who moves the body | Goes on when |
|---|---|---|
| walking | `Character`, clips | a hit that would make all of it 0.35 m/s faster, one of 1.6 m/s, or a fall faster than 5 m/s |
| staggering | after a hit clips, legs and hips by them alone, the rest with weak muscles that come back; after a bump steps | the muscles are back (0.9 s) and the feet at rest, or the hits and bumps of one second were too strong |
| falling | physics alone | it has been still for 0.7 s on what it lies on, and there is room to stand up |
| rising | a clip for lying on the back or the front, faded in from how it lies | the clip ends |

`figure.walk(way)`, `figure.hit(point, impulse)`, `figure.fall()`, `figure.rise()`, `figure.moveTo(place)`, `figure.state`,
`position`, `facing`. The thresholds are options.

**Bumped into** (`bump`): all of them goes that way, and the feet follow. One stands where it is, the other goes to where the body
will be, on the ground that a ray finds there, until they are at rest. No clip and no doll: a layer before the doll's, for any way,
any slope and stairs. At `falls` they fall at once; slower, when there is no ground where a foot has to come down, when it goes down so
steeply that six steps weren't enough, or over something low in the way. A wall holds them up. Who is in the air falls over nothing.
Feet go along with a floor that moves or turns. Smaller people take shorter and quicker steps, and their usual `falls` is lower: it goes with
the root of their height, so all go equally far for their size. By the tests:

| Pushed that way | Stay up at | Fall at |
|---|---|---|
| level ground, a slope of 10 degrees | 1.5 m/s | 1.6 (`falls`) |
| 20 degrees down | 1.1 | 1.5 |
| 30 degrees down | 0.4 | 1.0 |
| down stairs | 0.4 | 0.9 |
| up stairs, up or across 20 degrees | 1.4 and more | 1.6 |

`packages/figure/bench/people.velt` on a shared Linux machine, cranelift, medians for one of 20:

| | A step | A picture |
|---|---|---|
| stands | 17 µs | 2 µs |
| walks | 20 | 2 |
| stumbles | 25 | 8 |
| staggers from a hit | 141 | 7 |
| falls | 220 | 7 |

**Room to stand up** is looked for beside the hips, where the movement would begin, then over them, then to eight sides: with
ground, nothing between that can't be pushed away, and nothing where the person would stand. Without any they stay down and look
again twice a second. `figure.waits` says why somebody still lies: `"moves"`, `"rests"` or `"room"`.

**Movements** (`moves(plan)`): standing, walking, getting up from the back and from the front. They are our own, a few poses in
numbers with hands and feet held to the ground by calculation, so there is no data of anybody else and no licence to keep. They
are worked out for the bones of any model that a plan knows: the city's people get up by them too. A model's own walk can take
the place of ours.

These clips are made for level ground. On a slope all of one is laid on that, turned around the feet, and stands straight at its
end; where a slope begins, in the middle of who lies there, it is raised by what the deepest limb lacks (`ragdoll`, `Tilt`).
On level ground nothing of that happens.

Not there yet: nobody is bumped into by itself, a game calls `bump`; and nobody crawls out from under a table.

An **active** ragdoll, which steps to keep its balance and puts its hands out, is a later layer on the same drive. It is the
hardest part, and nothing before it waits for it.

## Tasks

| Task | What | Test |
|---|---|---|
| 1 Contract | The interfaces above as code with fakes; a part written outside this repository against the public names only | It builds there |
| 2 (a) `Game`, `Part` | Stages, order, `use`, `remove`, end, pause, errors | Order, removal in the middle of a step, all given back, a part that throws is named, nothing allocated |
| 3 (b) `Pose` and layers | `Animator` through a `Pose`; `advance`, `show`; `LookAt` as the first layer | Same goldens as before; cost without layers within 2 % |
| 4 (c) Joints | Rest, twist limits, drives, groups | A joint stays in its limits under load; a drive reaches its target; same steps, same result |
| 5 Ragdoll (needs 3, 4), built | Plan, limp, drive, hit | Falls from 200 random poses: no joint more than 3 degrees past its limits (the worst is printed), no part through the floor, all asleep within 10 s |
| 5b Clips for getting up, built | From the back and from the front, on our skeleton, with a licence that lets them be given on | Feet and hands stay on the ground; looked at from two sides |
| 6 Figure (needs 2, 5, 5b), built | The states above | Pushed at every phase of a step: stands again, feet on the ground, no jump of a bone between two pictures |
| 7 City | People stumble when bumped into, fall when a car catches them, and get up | The owner plays it |
| 8 Active | Balance, steps, hands | Stays up under pushes that task 6 falls from |

Tasks 2, 3 and 4 touch different packages and can go side by side.

**Budget (release, quiet Mac):** 20 falling dolls in under 2 ms a step, a sleeping one free. Kept: falling
best 1.08, median 1.65 ms, held by muscles 1.06 and 1.49. On a shared Linux machine (Xeon, 2.1 GHz) `packages/ragdoll/bench/dolls.velt` gives for 20 dolls of 16 bodies, best and median:

| 20 dolls | Release (LLVM) | cranelift |
|---|---|---|
| falling | 2.84, 3.92 ms | 3.60, 5.05 ms |
| held by muscles | 2.82, 3.43 ms | 3.55, 4.50 ms |
| asleep | 0.11, 0.12 ms | 0.15, 0.15 ms |
| off, only their clips | 0.06, 0.07 ms | 0.08, 0.09 ms |

Of the falling ones the layer takes 0.14 ms, all else is the physics. A sleeping doll isn't quite free: its layer still writes its
pose, 3 microseconds more than one that is off.

Particles (E8, task 8), cloth and hair (E18) become parts as well: they use `Part`, and cloth and hair read the same `Pose`.

## What a full engine still lacks after this

Not planned in detail yet; the owner orders it. Each would be a part, or a package that parts use.

| What | Why a game needs it |
|---|---|
| Tools to look into a running scene | See bodies, joints and bones, stop, go on by one step, change a number while it runs. Makes all the others quicker to build. |
| Finding ways (navigation) | People and enemies that walk around things to where they want to be |
| Levels loaded and let go in the background | Worlds larger than the memory, no waiting at a door The plan: `E26-levels.md` |
| Levels of detail, and leaving out what is hidden | Large scenes at full rate |
| Saving and loading a game | Every part says what of it has to be kept A level's things: `E26-levels.md`, section 5 |
| Ground, water, plants | Landscapes |
| [Several players over the network](E32-online.md) | Stands on rule 5, the same input gives the same game |
