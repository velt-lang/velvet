# E22: finding ways

**Goal:** people and enemies walk around things to where they want to be, many at once, without shaking and without walking
through each other. The six rules of `E19-engine.md` hold.

**Status:** a plan, nothing is built. Names and figures are proposals; each is settled by the piece that builds it.

```ts
const ground = new Ground({ radius: 0.3, height: 1.8, maxSlope: degrees(45.0), stepHeight: 0.35 });
ground.read(bodies);                                   // all that is fixed in a physics world
ground.add(Shape.box(4.0, 1.0, 2.0), vec3(3.0, 0.5, 0.0)); // or a shape, for a game without one
const road = ground.zone(roadBox, { cost: 4.0 });      // allowed, but a detour of up to 4 times is liked better
const door = ground.zone(doorBox, { open: false });
ground.link(ledge, below, { kind: "jump", cost: 3.0, back: false });
ground.build();

const crowd = game.use(new Crowd(ground, { most: 2000 })); // places looked at in a step, by all together
const guard = crowd.add({ character, speed: 1.6 });    // drives a `Character`
const clerk = crowd.add({ at: vec3(2.0, 0.0, 1.0) });  // moves by itself: draw it at `clerk.between(t)`
const hero = crowd.add({ at: figure.position, moved: true }); // the game moves it: `figure.walk(hero.wish)`

guard.goTo(player.position);
// After a step:
if (guard.state === "arrived" && !guard.reached) { … }  // it stands at the nearest place there is: `guard.end`
door.open = true;                                       // at once, nothing is made anew
ground.changed(box);                                    // a wall fell: this part is made anew
```

## Decisions

**1. What ways are found on: flat rectangles, made from the solid shapes.** The shapes are cut into columns of 0.1 m (a third
of the body's radius). Whatever is flat enough, has room above it, and is as far from walls and drops as the body is wide, is
ground. Neighbours no more than a step apart belong together. They are then joined into the largest rectangles that lie within 5 cm of a
plane, and each knows its neighbours and the stretch through which one gets there.
- *Against a grid:* the search looks at a few rectangles and not at thousands of cells, and the cells needn't be kept.
- *Against polygons with free edges:* these fit slanting walls better, but simplifying outlines can cut into walls or cross
  itself. Rectangles come from whole numbers: exact, the same everywhere, and a part can be made anew without a seam.
  Along a slanting wall a way is up to one cell off, which walking smooths.
- A column holds many floors, so a bridge and the ground under it are two rectangles that don't touch.
- The distance is counted from the far side of the cells, so a way is never nearer to a wall than the radius. The price: an
  opening is surely found only when it is two cells wider than the body, 0.8 m for a radius of 0.3.
- One `Ground` is for one size of body, and smaller ones may use it. A giant gets a second one.

**2. When: at the start of the program, in tiles of 8 m.** So it always fits the scene, and there is no file that can be out of
date. `build()` makes all; `work(tiles)` makes some, for a loading picture. If a real scene takes longer than 0.5 s, a
later piece keeps the ground as bytes. After `changed(box)` the tiles it touches, with the body's width around them, are made
anew, one a step, the oldest call first. Until then the old one counts; afterwards only ways that lead through it are asked for
again. A **door** is a zone, whose edges are rectangles' edges from the beginning: opening it changes one flag. What forces
move is no ground and no wall: walkers go round it as round each other.

**3. The way: A\* from rectangle to rectangle, then pulled straight** through the stretches between them (the funnel).
A search counts from the place in each stretch that is nearest to the straight line. That can miss the very shortest way
where zones or many small rectangles meet, so the test says by how much. A goal off the ground means the nearest ground to it.
If nothing leads there the walker goes to the nearest place that can be reached, and `reached` is false. Which parts hang
together is known beforehand, so an unreachable goal doesn't cost a search through everything, unless links lead one way only.

**4. Walking.** Three layers, each usable alone: `Ground` finds, `Walkers` steers, `Crowd` is the `Part`.
- `Walkers` gives everybody a `wish`, a speed over the ground: towards the next corner, slower before the end. Those near
  each other each take half of what is needed not to meet within 2 s (avoidance by velocities, ORCA), looking at the 8
  nearest, and a little more to the right when it is even. All read where the others were before the step, so their order
  doesn't matter. Then whoever still overlaps is moved apart, and never off the ground.
- **Who moves the body:** a `Character` is driven by the `Crowd` in `before` (`character.move(wish, dt)`), and where the physics
  really let it go is read in the next step. A plain one is moved by `Walkers`. A `Figure` (`packages/figure`) or people who
  go step by step, as the city's, take `wish` and say where they went. While a figure falls or rises it is only something
  to go round; when it stands again the way is asked for anew.
- A goal that others stand on counts as reached when one stands by them, or a crowd would push for ever. Who gets no nearer for
  2 s asks again; the third time it stops with the state `"stuck"`.
- `crowd.round(at, radius, velocity)` is what all go round and what goes round nobody: the player, a car.

**5. Links** join two places that no ground joins: `"jump"`, `"ladder"` or a name of the game's own. At its beginning the walker gets the state
`"link"` and stands in `crowd.events`; the game plays the jump and calls `walker.over()`. Unless it is told otherwise, a plain
walker crosses in a straight line at its own speed.

**6. Many askers:** one queue, in the order of asking. A step looks at `most` rectangles all in all, a search goes on in the next step
where it stopped, and until its answer comes a walker keeps its old way or stands. The budget is a count and never a time, or
a slower computer would play another game.

**7. Seeing it (key T in Lamplight):** `Crowd.inspect` gives lines and numbers through `Inspector`, so the tools need nothing new:
rectangles within reach of the walkers, closed zones red, links as arcs, each walker's way and wish; walkers, those waiting, rectangles
looked at, tiles left. A `Ground` without a crowd has `lines(into)`.

**8. Packages:** `packages/ways` (`Ground`, `Walkers`) over `velvet-physics` and `velvet-math`, without a window or a graphics card. `Part`
is in `velvet-game`, which brings the platform's native code, so `Crowd` is a small package of its own, `packages/crowd`. The
physics only has to stay as it is: shapes already show their corners and triangles.

## What it may cost

Release build, a quiet machine, best and median. None of it is measured yet: these are limits to hold, not results.

| What | At most |
|---|---|
| A step with 100 walkers, searches included | 0.2 ms |
| A step with 1,000 walkers | 2.0 ms |
| The ground of `apps/neon` (about 2,000 m²), kept | 1 MB |
| The same, made at the start | 250 ms |
| One tile made anew | 2 ms |
| Allocations in a step once settled | 0, counted in `packages/heapcount` |

A `Character`'s own `move` comes on top and is measured beside it: far away, people can be plain ones.

## Pieces, each a commit with its breaks in `mutations.txt`

| Piece | Test |
|---|---|
| 1 Ground | Random scenes with a printed seed: every place on it is held against the shapes themselves (room, slope, distance); bridge, stairs, ramp, door; a part made anew equals the whole made anew |
| 2 Way | Never off the ground, never nearer to a corner than the radius; the same goals reached as by a slow, simple search over the cells, and no more than 10 % longer (the worst is printed) |
| 3 Walking | Arrives, goes round, link, stuck, unreachable; the same input twice gives the same steps, bit for bit |
| 4 Crowd | Two streams through each other, a circle that changes sides, a door for one: overlap under 5 % of a radius, no walker turns to and fro at rest |
| 5 `Part` | With `Character` and plain ones, order in the step, nothing allocated |
| 6 Lines | Pictures on Linux, looked at |
| 7 Use | Recommended: the people of `apps/neon`. Its table of ways, its list of things to go round and its own pushing apart go out; crossings become zones. |

**Learned from** (descriptions only, no code): Mikko Mononen's on Recast and Detour (columns, tiles, the funnel);
Hart, Nilsson and Raphael (A\*); van den Berg, Guy, Lin and Manocha, "Reciprocal n-body collision avoidance" (ORCA).
