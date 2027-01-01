# E18, last part: fluids

**Goal:** smoke and fire that swirl, water that moves when something falls into it and carries what floats, and at the end
a liquid that pours. Each in a package of its own, so that only who uses one pays for it.

**Status:** of water the long waves and what floats are built (`packages/water`, task 4). All else is a plan. Names and figures there are
proposals and aims; each is settled by its first task.

## What is there, and what is missing

| There | Missing |
|---|---|
| Own shaders (E8, task 8): a sea whose waves are a `vertex` function | Nothing touches that sea, and nothing floats in it |
| Particles: born, fly, bounce, die, let others be born where they hit | They know nothing of each other: no puddle, no stream |
| `velvet/scene3d/physics`: bodies, shapes, `Part.before` to push them; `velvet/scene3d/water`: they float, and water slows them | A current that carries them |
| Functions in Velt that run on the graphics card and on the processor alike (`@gpu`) | Nothing here is built with them yet. The trial with the particles' step gave the same as the processor. |

## Three kinds, not one

No single way of working it out is good for smoke, for a lake and for a glass that is filled. So there are three, from the
cheapest to the dearest, and none waits for another.

| | What it is | Good for | Can't |
|---|---|---|---|
| **1 Smoke** | A flat grid of speeds, on the graphics card | Fire, smoke, ink, fog over a floor; behind and on top of user interfaces | Go around things in depth |
| **2 Water** | A surface: one height for each place | Lakes, sea, pools, puddles; ripples, wakes, things that float | Break, pour, or lie over itself |
| **3 Liquid** | Particles that push each other | Pouring, splashing, filling | Be large: a bath, not a lake |

## Rules for all three

1. **What the physics feels is worked out on the processor, in steps.** The graphics card's results come back late and may
   differ a little from card to card, and the same input has to give the same game (E19, rule 5). So a body floats on what
   the processor knows, and the ripples that only the eye sees are the card's.
2. **One text for both.** The step of each is a function in Velt with `@gpu`: small tests run it on the processor, without a
   card, and compare it with the card's.
3. **Steps of a fixed length,** drawn between two of them, as particles do it: the same picture at 30 and at 120 a second.
4. **Nothing is read back, nothing is allocated** once a scene has settled. Out of the picture or paused: no step at all.
5. **It stays calm.** A source that is too strong, or a pause of a minute, gives a dull picture and never one that blows up:
   each has a test that tries.

## 1. Smoke (`packages/smoke`)

```ts
const smoke = new Smoke({ width: 256, height: 256, swirl: 0.4, fade: 0.6 });   // cells
smoke.source({ x: 0.5, y: 0.0, width: 0.6, heat: 1.0, density: 0.8, color: FLAME });
smoke.push(x, y, vx, vy);          // a pointer that goes through it, or something that moves
smoke.wall({ x, y, width, height });
smoke.step(seconds);
```

- Each step: move everything along the speeds, let heat rise, put back the small whirls that this wears away, then take out
  what flows together (the pressure). The last costs most, and is what the first task measures.
- It is drawn as an element of a user interface with a shader, as something in a 3D world (`Drawn`), or read as a texture by
  an app's own shader.
- **First use:** the fire of the player, whose flames lean when its window is dragged, and a background one can stir.
- **Aim:** 256 × 256 cells under 0.5 ms on a small laptop's graphics card.

## 2. Water (`packages/water`)

```ts
const lake = game.use(new Water({ at: vec3(0.0, 1.2, 0.0), size: [60.0, 60.0], waves: { height: 0.2, length: 6.0, wind } }));
const ripples = game.use(new Ripples(world, lake, camera));  // rings and wakes, for who wants them
game.use(new Floats(bodies, lake, { ripples }));             // whatever body comes into it floats, or sinks, and stirs them
const sheet = game.use(new Sheet(world, lake, camera, { material, ripples }));  // its picture, for who draws one
lake.height(x, z);                                           // where the surface is, for the game
```

- **Two layers.** Long waves are a sum of three: the processor and the card work out the same height at any place and time, without a
  grid, and bodies float on these. Their sine is a polynomial of our own, as each system rounds `sin` in its own way; the time stays
  on the processor, and the card counts places from one near the camera, so 10 km away nothing is lost. Ripples and wakes are a grid
  on the card that travels with the camera, and only for the eye: bodies draw into it, but don't feel it. How large its cells are is
  said in metres and hangs not on the lake's size.
- **Ripples:** `press` for a stone, `stir` for a foot or an oar, and what floats by itself. A thing pushes the water away where it is and
  gives it back where it was: so what moves makes a wake, and what stands makes nothing. They come back from the shore, also of a pool
  that isn't round, and not from the grid's edge. No step while all is still, paused or out of sight; after a pause no more than four; a
  height has a limit, so no source blows them up; and all goes back to its level in some seconds, also in a closed pool that it rains into.
  Of what is in the water only that near the camera counts, 64 things at most. Without a graphics card the water is just without them.
- **Streams:** `Stream` draws water that runs, from rules of the land: how high it stands, how far a place is from its middle, how high the ground is.
  It carries its ripples down, has foam where it falls and where stones break it, and is lost in a lake: it spreads out, slows down, and only
  its waves are seen there, less and less. The game doesn't feel it: no current yet. Its patterns are noise on a plane (`flat` of `velvet/scene3d/materials`), which takes half the work of noise in space.
- **Floating:** each body's shapes are cut at the surface, which is a plane under one shape. What is under water lifts, at the middle of
  what is under, and water slows it: by its speed, the square of that, and by the waves that it makes when it bobs. A box rights
  itself, a heavy one sinks, a loose raft carries somebody. On still water all of it falls asleep. (For that the physics has
  `applySteadyForce`: `applyForce` keeps a body awake.) The lift is that of the end of the step, so foam lies as still as an oak.
- **Drawn** as an ordinary object with a material whose shader is the water's: so it has shadows, fog and lamps as all else has, and may
  wear a flat mirror. Foam where the ripples are steep. Where it is shallow one sees the ground, if `Sheet` is told how high that is
  (`bottom`). To come: foam at the shore.
- **Aim:** 256 × 256 cells of ripples under 0.3 ms on a small laptop's card (`bench/ripples.velt`; not measured on one yet); 100 floating
  boxes under 0.5 ms a step: 0.08 on a shared Linux server (Cranelift), 100 capsules 0.25; asleep 7 millionths of a ms for each.

## 3. Liquid (`packages/liquid`)

- Particles with a density that is to stay the same, neighbours found by a grid that is sorted on the card in each step. The
  particles of E8 have the sorting and the drawing to begin with.
- Drawn as one surface: the depth and thickness of the drops go into two pictures, are smoothed, and a shader makes water of
  them. Without that it looks like a heap of balls.
- It meets the physics' shapes in one direction at first: a cup holds it, but it doesn't push the cup. The other direction
  would need results from the card in time for the step (rule 1), and is decided when the first direction works.
- **Aim:** 50,000 particles in 4 ms on a middle graphics card. If the first task finds that this can't be reached, the epic
  ends with water.

## Tasks

| Task | What | Test |
|---|---|---|
| 1 Trial of smoke | One step as `@gpu` functions, no API: which way of finding the pressure, how many cells for how many ms | Processor and card alike; what flows in stays; figures on three cards |
| 2 `Smoke` (needs 1) | The class above, sources, walls, pushes; as an element and as `Drawn` | Rises and never blows up; same picture at 30 and 120 a second; nothing allocated |
| 3 Fire on the player | The player's fire uses it | The owner looks at it |
| 4 `Water`, long waves, `Floats` | The surface, the same on both sides, and bodies on it | A box of half water's weight floats half under; it rights itself and rests; same steps, same result; `height` is what is drawn |
| 5 Ripples | The grid on the card, wakes, the shore | A ring spreads evenly and dies; pictures |
| 6 A lake in Lamplight | A raft one can ride | The level is finished with it |
| 7 Trial of liquid | As task 1; then it is decided whether the rest is built | Keeps its volume within 2 %; rests in a box; the figures |
| 8 `Liquid` (needs 7) | The class, the surface, cups and floors | A cup is filled and holds it; pictures |

1 to 3 and 4 to 6 touch different packages and can go side by side. All of it needs own shaders and particles (E8, task 8).

## Left out, and why

- **Smoke with depth,** a grid in three directions: 128 cells each way are two million, dearer than the rest of the picture. Sheets
  of particles that drift with the flat grid's speeds come close.
- **Rivers that find their way over land:** a water that knows its depth over ground. Worth it once there are landscapes.
- **Seen from below,** and swimming: after task 6, if a game wants it.
