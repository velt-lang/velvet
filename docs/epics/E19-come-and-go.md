# E19: solid things that come and go in a large level

A plan, with the figures it rests on (`packages/physics/bench/come.velt`). It is decided, in the order below. Built: steps 1 to 3 and 5; 4 is left out.

Good enough is: at 10 m/s no picture is more than 1 ms dearer than the median because something came or went.

## The figures

Linux, a server's processor with 4 cores, release by Cranelift, best / median / worst in milliseconds.

**Still things that come and go, a hundred at once**, beside 200 boxes that are awake:

| Still ones there | a hundred added | a hundred removed | a step, nothing came | the step after they came |
|---|---|---|---|---|
| 0 | 0.16 / 0.17 / 0.36 | 0.03 / 0.04 / 0.06 | 0.46 / 0.52 / 0.68 | 0.46 / 0.52 / 0.63 |
| 10,000 | 0.19 / 0.21 / 0.43 | 0.04 / 0.05 / 0.11 | 0.47 / 0.51 / 0.73 | 0.48 / 0.51 / 0.75 |
| 50,000 | 0.19 / 0.23 / 0.29 | 0.04 / 0.05 / 0.07 | 0.49 / 0.57 / 0.83 | 0.50 / 0.57 / 0.68 |

So one costs 2 µs to add and half of one to remove, however many there are, and the step doesn't notice. What does show is a world that fills without
`World.reserve`: the hundred that makes the tables grow takes 9.7 ms on the way to 50,000.

**Making a shape:**

| Shape | on the calling thread | on another, until it is there | what the caller pays then | memory |
|---|---|---|---|---|
| mesh of 10,000 triangles | 9.1 / 9.5 / 15.7 | 8.7 / 8.8 / 19.2 and 0.1 | 0.02 | 2.2 MB |
| 100,000 | 112 / 115 / 136 | 110 / 115 / 118 and 0.1 | 0.02 | 21.5 MB |
| 1,000,000 | 1,519 / 1,537 / 1,664 | 1,501 / 1,507 / 1,636 and 0.1 | 0.04 | 209 MB |
| hull around 64 points | 1.3 / 1.5 / 1.6 | | | |
| around 10,000 | 11.4 / 11.6 / 11.7 | | | |
| heights, 65 by 65 | 0.77 / 0.80 / 0.81 | | | |
| 257 by 257 | 12.3 / 12.4 / 12.8 | | | |
| 1,025 by 1,025 | 198 / 202 / 206 | | | |

A shape can be made in a task and given to the world as it is today: it is handed over, not copied.

**Through a level** of 4 by 4 km in cells of 64 m, all within 300 m there: in each a tile of ground, 40 trees, 10 pieces of a wall, 10 crates that sleep, and 3 stones
that are meshes of their own (1,152, 1,152 and 9,800 triangles). Some 5,000 bodies are there. 3,880 pictures; what comes, goes and the step together, median / 99 % /
worst:

| | on foot, 2 m/s | 10 m/s | 40 m/s |
|---|---|---|---|
| a whole cell at once, all by the caller | 0.08 / 0.27 / 19.0 | 0.04 / 12.4 / 27.5 | 0.12 / 24.7 / 39.6 |
| one thing after the other until 1 ms is over, as levels do | 0.07 / 0.32 / 16.8 | 0.04 / 12.4 / 17.1 | 0.13 / 12.7 / 16.7 |
| the same, but a cell's shapes made on another thread first | 0.10 / 0.28 / 1.10 | 0.07 / 0.47 / 0.87 | 0.17 / 0.79 / 1.44 |

In the last row two cells at most are waited for, at the far end. So the shapes are what a picture waits for, and nothing else is.

**What lies on something that goes, today.** It wakes and falls: 17 m in two seconds, 76 m until the ground is back, below which it stays. What walks or rolls
into a cell that isn't there does the same. What was put in `asleep` stays where it is, with ground or without, and stays asleep when the ground comes. But only `add` can
put something to sleep.

**Tiles of ground side by side, before step 1: wrong.** The rim of a tile counts as an edge that things may be caught on, also where the next tile goes on. A ball at 12 m/s over three
seams is 0.70 m from where it gets to on one tile, a capsule that slides ends 7.8 m short of it. With the rim no edge: 0.0001 m and 0.004 m.

## The plan

1. **Tiles without seams** (built: `HeightFieldOptions.beyond`). A height field is told how the ground goes on beyond its rim: one row more on each side, from the level's ground or the neighbour's heights, which is not solid and only says which edges are real. So each
   tile is made by itself, the same whoever comes first, and a true cliff at a rim stays one. Without that row all is as it was. To make a tile takes no longer.
   Whoever lays ground in tiles has to give it, or it is caught as before: so far only the bench does. Meshes side by side have the same fault still; nobody lays ground with them.
2. **What waits** (built: `World.hold`, `release` and `heldBy`; `held.velt`). Two cases, kept apart:
   - What the *level* put there goes with its cell, and the level's book keeps where it was. It is gone, not held.
   - What the *game* put there, or somebody carried there, is held where it is, before its ground goes, and let go when the ground is back. `World.overlap` with a box as large as the cell says what is there,
     also what flies over it.

   | Asked | Settled |
   |---|---|
   | joints: a cart and its horse, a ragdoll | each is held for itself, but all that hangs together waits as long as somebody holds any of it. So with the ground of one still gone none goes on. What is moved by hand is a group of its own |
   | a joint is cut, a body removed or made another kind | the parts are looked at again: one that nobody holds goes on |
   | something touches or pushes it | it stands like a wall; nothing wakes it, and forces and `moveTo` pass it by. One who walks stays |
   | the game moves or removes it | it waits where it is put; what is removed is gone, and who has its row next is held by nobody |
   | two hold it | a bit for each who may, like layers. It goes on when the last has let go; to hold it twice is to hold it once, so no count can go wrong |
   | let go | it is always awake then, so nothing is left hanging in the air. 100 at once: 0.17 ms, and half a second of steps of 0.3 ms until they sleep again |
   | a save | position, speed, type and mass are said as if nobody held it; whoever loads holds it again if its ground isn't there |
   | the player | never by itself: the game asks `level.holds` before it goes on |

   For a step it is a fixed body: it costs nothing. In the air it goes on to the last bit as it would have.
3. **Shapes made aside** (built: `Shape.meshAside`, `hullAside` and `heightFieldAside`). A promise, on the thread that `velvet/threads` chooses, the same to the last bit, and it throws the same. The lists are copied as it
   begins, so nothing done to them meanwhile matters; that is all the caller pays: 0.02 ms for 10,000 triangles, 0.2 for 100,000, 4 for a million. A kind of the levels package waits for it in `goOn`.
4. **Many at once:** left out. The levels package knows no physics, so it gets no simpler by it, and by the figures a hundred single ones cost 0.2 ms. How many a picture takes is its budget already, so the physics gets
   no limit of its own.
5. **Smaller meshes** (built). A mesh kept 152 bytes a triangle (what the table above says holds what was left over from making it, too). Its corners are in f32 now, as they came, and its lists no
   longer than they need be: 110 bytes, and the same bits. (By the memory of the program, over 32 meshes of 100,352 triangles; the lists alone are 95.) Counted in instructions against before: 200 bodies on a mesh -0.5 %, 20 walkers +0.6 %, rays +1.1 %.

   | Tried | bytes a triangle | bodies | walkers | rays |
   |---|---|---|---|---|
   | corners in f32 (built) | 110 | -0.5 % | +0.6 % | +1.1 % |
   | the boxes in f32, too | 93 | -0.1 % | +1.5 % | +10 % |
   | each corner once with indices, normals worked out when asked for | some 50 | +2.6 % | +10 % | +16 % |

Not now:
- *Prepared meshes in a file.* Made on another thread 10,000 triangles take 9 ms, and nobody waits for that. A file would save work, not a hitch. The place for it stays open: a shape comes from a
  promise, whoever fulfils it.
- *A million triangles.* It takes 1.5 s and 209 MB, so a coarser one is right for collisions. The file that `velvet/scene3d/fine` prepares gives none by itself, but where it is prepared the whole model is there:
  `cutAt(model, metres)` and `trianglesOf` give one closed surface that is as good as so many metres everywhere. The error it says is never too small; as it counts light and images too, it is often too large.
