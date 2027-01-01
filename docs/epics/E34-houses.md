# Houses for the valley, made from parts (a part of E34)

This is a part of [E34, looks](E34-looks.md), not an epic of its own.

**Goal:** buildings that look as if somebody built them: a clubhouse with a terrace and lit windows, two or three cabins, a bridge, benches, a sign and a mat at each tee. In the
evening their windows are what one comes back to.

**Status:** cabin, clubhouse, bridge, mat, bench and sign are built as parts; none stands in the valley yet. **Folder:** `apps/valley/src/houses/`. It becomes a package when a second game wants it (E28, rule 2). The game that is played among them is E35.

## How others do it

- **Kits on a grid.** Bethesda's [talk and article](https://gamedeveloper.com/design/skyrim-s-modular-approach-to-level-design) on *Skyrim*: a few pieces that snap together make far more places than were drawn, but the same farmhouse seen again and again tires ("art fatigue"). The smaller the pieces, the less one sees it.
- **Parts by rules.** The makers of *The Finals* [describe theirs](https://www.sidefx.com/community/making-the-procedural-buildings-of-the-finals-using-houdini/): one object holds what all parts share (thickness of walls, height of a floor), and a part of its own makes each of walls, floors, roof and windows. Colliders and closed shapes are made with them, not after.
- **Far away.** [Unity](https://docs.unity3d.com/6000.0/Documentation/Manual/class-LODGroup.html) changes to simpler meshes by how large a thing is on the screen; [Godot](https://docs.godotengine.org/en/stable/tutorials/3d/visibility_ranges.html) by distance, and lets one simple mesh stand for many parts.
- **Colliders.** Godot [advises](https://docs.godotengine.org/en/stable/tutorials/physics/troubleshooting_physics_issues.html) simplified shapes for what stands still.
- **How it is really built:** [*Building with Logs*](https://www.gutenberg.org/ebooks/59380) of the US Forest Service, free to read: how logs cross at corners, what carries the eaves, how shakes overlap.

**Taken:** shared numbers in one place, a part for each kind of thing, small pieces. **Different:** no grid and no drawn pieces, as a house here is a few numbers and a seed; and one list of
parts is the source of the picture, of the simple form *and* of what stops a disc, so that they can't drift apart.

## The kit

```ts
const cabin = house({ kind: "cabin", wide: 5.2, deep: 4.2, high: 2.4, seed: 7 });
```

`house` returns **parts**, plain data: a log from here to there and so thick, a board, a pane, a stone. Four readers take them:

1. **Near:** logs with 12 sides that are cut at their ends, each a little crooked, thicker at one end and turned its own way; boards with a bevelled edge; shingles in rows, each a little askew. All that has one material becomes one geometry, so that a cabin is some 5 draws.
2. **Some steps away,** from 15 m on: the same parts with fewer corners.
3. **Far,** from 40 m on: walls as one face a side, with the logs in the normal and the colour; the roof as two slabs with an edge. Same outline: eaves, chimney and corner ends stay, and so do bars, railings and the rooms behind the panes, as one sees those change first.
   One form goes over into the next within 0.3 seconds, as the trees' do.
4. **Body:** one fixed body: a box for each log, board and post, two slabs for the roof. A disc that hits the end of a log glances off that end, as one sees it.

| Part | Numbers (first guess, to be judged beside a person of 1.75 m) |
|---|---|
| Foundation | field stones 0.3 to 0.6 m, down into the slope: the lowest log is level, and the stones reach the ground from `heightOf` at each corner |
| Walls | logs 0.20 to 0.26 m thick, crossing at the corners, 0.25 m beyond them; moss or oakum in the gaps |
| Door, windows | openings in the logs with a frame of boards, 0.12 m deep; door 0.9 by 1.95 m, windows 0.7 by 0.7 m in four panes |
| Roof | 30 to 40 degrees, rafters seen under the eaves, 0.5 m beyond the walls and 0.7 m at the gables; shingles 0.12 m wide, 0.2 m of each seen |
| Chimney | field stones, 0.6 m above the ridge |
| Steps, terrace, railing | boards 0.14 m wide with a gap of 6 mm, on posts; a railing 0.95 m high |

With the parts comes what the game (E35) must know to put a house somewhere: the ground it takes with its steps, from corner to corner, and the places where somebody can stand on it. The way onto the clubhouse's terrace is level, without a step, from one side.

The bridge, the bench, the sign and the tee's mat are lists of the same parts. The clubhouse is the cabin's kit with a longer body, a terrace along one side and a porch roof.

**From a level file** (E26): `{ "kind": "house", "at": [...], "turn": 30, "style": "cabin", "size": [5.2, 4.2], "seed": 7 }`. Nothing else, so that the kit may get better without a change in files. Each has a test that it stands: no log hangs in the air, no stone floats, the door can be reached.

## Light

- **Out of the windows:** the pane glows warm (bloom does the rest), and one lamp for each lit side throws light on the ground before it. A lamp to all sides has no shadows yet (E28, "What is missing"), so it is a spot that points outwards from inside the pane: it can't light the back of the house.
- **Into the house:** walls are as thick as a log and closed behind (a dark inner box), so that no line of sun comes through between logs or under the eaves. A test asks the shadow at places inside.
- What is seen through a pane is a picture of a room, not a room. Going inside is a second step, for the clubhouse only.

## What it costs, and where it belongs

Aims, not measurements: a cabin near by 30,000 triangles at most, half of it shingles; far under 300. A clubhouse four times that. All houses together under 0.4 ms of the card at 2560 by 1440, and nothing of the processor while they stand.
`detail` (E29) says at which distance the simple form comes, from 25 m at `low` to 80 m at `highest`; the change waits for what the trees' flicker teaches (E34, step 2). At `low` only one lamp a house is lit.

Shingles are the dear part. If they are too many, the near form becomes a fine model (E27), as the rocks are: made at the first start, then read.

## Materials

Wood is made by code first (`velvet/scene3d/materials`: `woodAt`, `boardAt`), as images made once and not in each pixel: that is 1,500 instructions there. Old wood in rain and sun is grey on the weather side and brown under the eaves; the part says how much weather it gets.
Stones have the ground's scanned rock (`apps/valley/assets/materials`). Scanned planks and shingles only if the wood by code doesn't hold beside the ground: that is judged at the first cabin.

## Order

| # | Step | Done when |
|---|---|---|
| 1 | One cabin, near and far, with its body | four pictures are looked at: near, far, evening, day. A disc of 0.175 kg at 30 m/s goes through no wall, roof or post; feet stand on the step; no sun inside |
| 2 | Its light in the evening | the same view with and without: one would walk towards it |
| 3 | The bridge, a bench, the sign, the mat | one walks over the bridge, and the stream runs under it; the mat is level on a slope |
| 4 | The clubhouse with its terrace | it is the place that one sees first from the last hole |
| 5 | Three cabins from three seeds, set by a level file | nobody says that they are the same house |

Judged by one picture: **the clubhouse in the last light from 60 m, with water before it.**

## Open

- A `House` can't leave the world again (its objects, lamps and shapes). That is enough for a fixed course; a large world that loads and lets go needs it.

- Where they stand: E35 says where holes and paths are.
- Whether a disc on a roof slides down: friction of the shingles, tried in step 1.
- Snow, rain and smoke from the chimney: not now.
