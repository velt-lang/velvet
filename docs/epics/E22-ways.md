# E22: finding ways

**Goal:** people and enemies walk around things to where they want to be, many at once, without shaking and without walking
through each other. The six rules of `E19-engine.md` hold.

**Status:** built are pieces 1 to 6: `packages/ways` and `packages/crowd`, tried on Linux only. Piece 7, the first real use, is still
to come.

```ts
const ground = new Ground({ radius: 0.3, height: 1.8, maxSlope: degrees(45.0), stepHeight: 0.35 });
ground.read(bodies);                                   // all that is fixed in a physics world
ground.add(Shape.box(4.0, 1.0, 2.0), vec3(3.0, 0.5, 0.0)); // or a shape, for a game without one
const road = ground.zone(roadBox, { cost: 4.0 });      // allowed, but a way up to 4 times as long is liked better
const door = ground.zone(doorBox, { open: false });
ground.link(ledge, below, { kind: "jump", cost: 3.0, back: false });
ground.build();

const crowd = game.use(new Crowd(ground, { most: 1000 })); // stretches looked at in a step, by all together
const guard = crowd.follow(character, { speed: 1.6 }); // moves a `Character`
const clerk = crowd.add({ at: vec3(2.0, 0.0, 1.0) });  // moves by itself: draw it at `clerk.between(t)`
const hero = crowd.add({ at: figure.position, moved: true }); // the game moves it: `figure.walk(hero.wish)`, and says its `at`

guard.goTo(player.position);
// After a step:
if (guard.state === "arrived" && !guard.reached) { … }  // it stands at the nearest place there is: `guard.end`
door.open = true;                                       // at once, nothing is made anew
ground.changed(box);                                    // a wall fell: this part is made anew
```

## Decisions

**1. What ways are found on: flat pieces without dents, made from the solid shapes.** The shapes are cut into columns of 0.1 m
(a third of the body's radius). Whatever is flat enough, has room above it, and is as far from walls as the body is wide, is
ground. Neighbours no more than a step apart belong together, and those within 5 cm of a plane are one region. The regions'
outlines are straightened and cut into pieces, and each piece knows its neighbours and the side through which one gets there.
- *Against a grid:* the search looks at a few pieces and not at thousands of cells, and the cells needn't be kept.
- *Against rectangles,* which were built first: along a slanting wall, and along each slanting kerb, they are a staircase. Measured
  with two streets as large as those of `apps/neon`, turned:

  | Turned by | Rectangles | Kept | Pieces now | Kept | All made, median | One tile, median |
  |---|---|---|---|---|---|---|
  | 0° | 131 | 47 KB | 156 | 65 KB | 136 ms | 2.5 ms |
  | 15° | 2,438 | 650 KB | 400 | 143 KB | 172 ms | 2.5 ms |
  | 30° | 4,217 | 1,139 KB | 537 | 169 KB | 178 ms | 3.0 ms |
  | 45° | 5,598 | 1,548 KB | 238 | 90 KB | 177 ms | 2.5 ms |

  (Without the pieces on roofs, but their memory is in it. Cranelift, a shared cloud machine with 4 cores,
  `packages/ways/bench/ground.velt`.)
- An outline at a wall only moves into the ground, by at most a cell and a half. Two regions share one line between them. A line
  that would cross another keeps its cells there. All corners are corners of cells, so all is asked in whole numbers.
- A column holds many floors, so a bridge and the ground under it are two pieces that don't touch.
- The distance to a wall is that to what is really in its cell and not to the cell, so a way is never nearer to a wall than the
  radius, and a door 0.9 m wide is open for a radius of 0.3 at any angle; along an axis 0.8 m are enough. Of a drop the middle
  may come one cell nearer.
- One `Ground` is for one size of body, and smaller ones may use it. A giant gets a second one.

**2. When: at the start of the program, in tiles of 8 m.** So it always fits the scene, and there is no file that can be out of
date. `build()` makes all, a tile in about 2.5 ms; more than 20,000 tiles are refused, `within` says which part of a large floor counts.
If a real scene takes longer than 0.5 s, a later piece keeps the ground as bytes. After `changed(box)` the tiles it touches, with the body's
width around them, are made anew, one a step, the oldest call first. Until then the old one counts; afterwards only ways that lead
through it are asked for again. A **door** is a zone, whose edges are pieces' edges from the beginning: opening it changes one flag. Where
zones lie over each other the place is shut when any of them is; else the last one says the cost. Who stands on ground that is
shut walks out over it by the shortest way that there is, so out of a room by its door, and nobody gets onto it. Who stands where
a wall is put walks out by the nearest side. What forces move is no ground and no wall: walkers go round it as round each other.

**3. The way: the shortest there is,** found by looking at stretches of the pieces' sides and the corner from which each is seen
(Polyanya). *Against A\* from piece to piece and a funnel,* which was built first: it goes by one place on each side, and of 144 ways in
random yards the worst was 20 % longer than the shortest. Now all 144 are the shortest, seen from above, compared with a slow
search from corner to corner. Where a zone costs more, its sides are crossed at one of three places, so a way through one is only
nearly the best; what was seen from a place that costs less isn't looked at again from others. A goal off the ground means the
nearest ground to it. If nothing leads there, or it is on ground that is shut, the walker goes to the nearest place that can be
reached, and `reached` is false. Which parts hang together is known beforehand, so an unreachable goal doesn't cost a search
through everything, unless links lead one way only.

A search that never ended would stop a whole game. So each has a bound, 400 stretches for each piece of ground and 10,000, and
ends there without a way and with an error that says from where to where. `packages/ways/bench/check.velt` compares thousands of
ways between corners and other places with the slow search: run it after each change of `finder.velt`.

Measured: ways of 40 m across the two streets take 3.8 µs by the median (7.1 when turned by 30°), 95 % of them at most 20 (121) µs,
the dearest 87 (253) µs; in a small yard full of things 10, 122 and 723 µs. (400 ways each, the best of five runs of each way; LLVM,
the same cloud machine, `packages/ways/bench/ways.velt`; by Cranelift about 1.6 times as long.) A zone that costs 1.5 to 10 times as much in the
middle of such a yard has a search look at 408 to 712 stretches by the average and 11,440 at most, against 96 and 1,261 without
one; the ways are as cheap as those of a search that leaves nothing out and looks at nine times as many (360 ways for each cost,
`packages/ways/bench/dear.velt`). So of the 1,000 stretches of a step such a way takes most, and the dearest takes twelve steps.

**4. Walking.** Three layers, each usable alone: `Ground` finds, `Walkers` steers, `Crowd` is the `Part`.
- `Walkers` gives everybody a `wish`, a speed over the ground: towards the next corner, slower before the end. Those near
  each other each take half of what is needed not to meet within 2 s (avoidance by velocities, ORCA), looking at the 8
  nearest, and a little more to the right when somebody is ahead. All read where the others were before the step, so their
  order doesn't matter. Then whoever still overlaps is moved apart, and never off the ground.
- **Who moves the body:** a `Character` is moved by the `Crowd` in `before` (`character.move(wish, dt)`), and where the physics
  really let it go is read in the next step. A plain one is moved by `Walkers`. A `Figure` (`packages/figure`) or people who
  go step by step, as the city's, take `wish` and say where they went (`moved: true`). After a fall such a one asks anew.
- **Who stands makes room** for those who want to come by, and goes back when nobody does any more. Without that the first who
  arrive shut in the last. One with `speed: 0` stays.
- A goal that others who want the same stand around counts as reached beside them, or a crowd would push for ever; but only as near
  as so many need on the ground that is there, or a line would grow back from it through the door they come by. 24 who go to one
  goal all stand after 13 s in the open, 22 s in a corner, 15 s at the end of a corridor and 20 s behind a door of 1.5 m
  (`packages/ways/bench/goal.velt`). With 100 of them a few end stuck behind the door (5) and at the corridor that is full (3).
- Who gets no nearer for 2 s asks again, and the third time stops: as `"arrived"` behind others who stand at the same goal, else with
  the state `"stuck"`; behind others who walk it has ten times the patience. Being told (nearly) the same goal in each step doesn't
  renew it. Where many want through one door from both sides a few may end stuck (4 of 96 at a door of 1.2 m, six against six): the
  game asks again, or lets them wait their turn.
- `crowd.round(at, radius, velocity)` is what all go round and what goes round nobody: the player, a car.

**5. Links** join two places that no ground joins: `"jump"`, `"ladder"` or a name of the game's own. At its beginning the walker
gets the state `"link"` and is in `crowd.events`; the game plays the jump and calls `walker.over()`. Unless it is told otherwise,
a plain walker crosses in a straight line at its own speed.

**6. Many askers:** one queue, in the order of asking. A step looks at `most` stretches all in all, a search goes on in the next step
where it stopped, and until its answer comes a walker keeps its old way or stands. Who asks again meanwhile, as one who chases the
player does in each step, gets the way that was begun, and the new goal waits behind the others. The budget is a count and never a
time, or a slower computer would play another game.

**7. Seeing it (key T in Lamplight):** `Crowd.inspect` gives lines and numbers through `Inspector`, so the tools need nothing new:
the pieces blue, dear ones yellow, shut ones red, links as violet arcs, what is left of each way white and each `wish` green;
walkers, those waiting, stretches looked at, pieces, tiles left. `drawGround` does it for a ground without a crowd.

**8. Packages:** `packages/ways` (`Ground`, `Walkers`) over `velvet/scene3d/physics` and `velvet/math`, without a window or a graphics card. `Part`
is in `velvet/scene3d/game`, which brings the platform's native code, so `Crowd` is a small package of its own, `packages/crowd`. The
physics only has to stay as it is: shapes already show their corners and triangles.

## What it may cost

Limits to hold, and what was measured on a shared cloud machine with 4 cores (Linux), best and median. A `Character`'s own `move`
is **not** in it and comes on top: far away, people can be plain ones.

| What | At most | Measured |
|---|---|---|
| A step with 100 walkers, searches included | 0.2 ms | 0.04 / 0.06 ms; streets turned by 30°: 0.05 / 0.08 |
| A step with 1,000 walkers | 2.0 ms | best 1.25 to 1.34, median 1.52 to 2.34 ms in 4 runs; turned: 1.50 to 1.64 and 1.79 to 2.66. That machine is shared and swings: to be measured on a quiet one |
| The ground of two streets as large as those of `apps/neon`, kept | 1 MB | 65 to 169 KB |
| The same, made at the start | 250 ms | 128 / 136 to 175 / 177 ms (Cranelift) |
| One tile made anew | 3 ms (aim: 2) | 2.2 / 2.5 to 2.8 / 3.0 ms (Cranelift) |
| Allocations in a step once settled | 0 | 0 in 1,000 steps of 60 walkers with new ways all the time |

The steps are built by LLVM, as what ships is, and the limits count for that; by Cranelift 1,000 walkers take about 2.2 to 2.5 ms
(`packages/ways/bench/walkers.velt`). All walkers go to and fro and ask for a new way as soon as they arrive.

## Pieces, each a commit with its breaks in `mutations.txt`

| Piece | Test |
|---|---|
| 1 Ground | Random scenes with a printed seed: every place on it is held against the shapes themselves (room, slope, distance); bridge, stairs, ramp, door; a part made anew equals the whole made anew |
| 2 Way | Never off the ground, never nearer to a corner than the radius; the same goals reached as by a slow, simple search, and as short (the worst is printed) |
| 3 Walking | Arrives, goes round, link, stuck, unreachable; the same input twice gives the same steps, bit for bit |
| 4 Crowd | Two streams through each other, a circle that changes sides, a door for one: overlap under 5 % of a radius, nobody moves any more once all stand |
| 5 `Part` | With `Character` and plain ones, order in the step, nothing allocated |
| 6 Lines | Pictures on Linux, looked at |
| 7 Use | The people of `apps/neon`: 44 with errands, on ground made from the triangles that are drawn. Its list of things to go round and its own pushing apart are out; its table of ways only says where they are found at first. Whose steps are recorded may come 0.16 m beside the ground, of the 0.28 that it keeps from walls. To try it by hand: `apps/ways` |

**Learned from** (descriptions only, no code): Mikko Mononen's on Recast and Detour (columns, tiles, outlines);
Cui, Harabor and Grastien, "Compromise-free Pathfinding on a Navigation Mesh" (Polyanya); van den Berg, Guy, Lin and Manocha,
"Reciprocal n-body collision avoidance" (ORCA).
