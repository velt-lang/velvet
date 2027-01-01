# E28: the valley

**Goal:** one calm game that uses together what the packages can do, and shows what they can't yet. One walks out of a dark wood in
the last light, down to a stream, along it to a pool and round that to the far shore, where a lantern hangs. Five minutes on foot.
No enemy, no clock, nothing to lose.

**Status:** (the name is a working name) the walk is there from end to end, in a window and by itself (`apps/valley`): steps 1 to 3 and 5 to 7 below. All in it is made by
code: no model, image or sound from elsewhere.

## Rules

1. **Beautiful and quick at once.** A step is in when its picture is better and the walk's figures (`bench/walk.velt`) are still
   within what the step may cost. A picture is judged as it is seen while walking, every 60 m of the way, not from a chosen place.
2. **The game asks, the packages answer.** What a second game would need as well is a package's; what is only here stays here. The
   ground stays in the game until it has proved itself.
3. **One truth for each thing.** `heightOf(x, z)` says how high the land is: what is drawn, what carries feet, where a tree stands
   and where water runs all come from it. A test walks the way and the stream over it.
4. **Nothing waits without saying so.** What takes long is made once and kept in a file; the curtain shows how far the work is.

## What it is made of

| Part | How | From |
|---|---|---|
| The ground, 512 by 512 m | corners a metre apart in tiles of 64 m, and a third of that along the water; earth, needles, moss, grass, rock and the trodden way in one shader, uneven by one image of noise that the rocks read as well (`src/grain.velt`) | `velvet/scene3d`, `velvet/scene3d/materials` |
| The wood | 8,600 trees of 4 forms, sown by rules: none on the way, few at the water | `velvet/scene3d/levels` (`sow`), `velvet/scene3d/plants` |
| Ferns | 51,000 in patches, drawn as far as 35 to 60 m (`fine`: 75 to 110), with fewer triangles from 13 m on (`fine`: 25); farther off they are a colour of the ground | `velvet/scene3d/levels` (`sow`), `velvet/scene3d/plants` |
| Rocks | 6 forms of 145,000 triangles, shown 2,900 times and more; made at the first start, then read | `velvet/scene3d/fine` |
| Water | the stream is a sheet that falls with its banks and is lost in the pool, the pool a mirror with rings where one wades, where something falls in and where the stream does | `velvet/scene3d`, `velvet/scene3d/water` |
| The raft and stones | at the far shore lies a raft that floats, carries whoever steps onto it and glides on when they come with a run; near the water F throws a stone | `velvet/scene3d/physics`, `velvet/scene3d/water` |
| Walking | a body that climbs steps and slides along walls, a head that sways, keys, mouse and pad, and a pilot | `velvet/scene3d/physics`, `velvet/scene3d/game` |
| Dawn | C plays the flight. C again gives the view back. The walker waits while the eye crosses the valley. Tab returns to the walk and opens settings. C has no effect there. | `velvet/scene3d/sequences` |
| Light | one low sun with soft shadows, a sky, mist in the hollow | `velvet/scene3d` |

## Four looks

What a picture costs is said in one place, `src/looks.velt`: plain numbers in four sets. The valley begins with `quick`. Tab, or a gamepad's menu
button, opens a page over the picture (`src/page.velt`), on which one chooses a level, single values by hand on top of it, how many
pictures a second there are, and full screen; it is kept for the next start (`src/settings.velt`).
The levels are those of the engine's graphics settings, with the valley's own beside them (`src/levels.velt`): samples, corners, mirrors and detail the renderer does by itself. The key L goes from `quick` to `fine` and back.
No code asks for a system or a card.

![The valley's page of settings](../images/valley-settings.png)

| | `quick` | `medium` | `fine` | `highest` |
|---|---|---|---|---|
| Size of the 3D picture | 0.37 to 1, begins at 0.6 | 0.5 to 1, begins at 0.66 | 0.6 to 1, begins at 0.73 | 1 |
| Smooth edges | none (1 sample) | 4 samples | 4 samples | 4 samples |
| Darker corners | no | no | yes | yes |
| Edges of shadows | all as sharp | all as sharp | softer the farther from what throws them | as `fine` |
| Shadows end at | 90 m | 130 m | 170 m | 240 m |
| Their maps | 2 of 1024 | 4 of 1024 | 4 of 2048 | 4 of 2048 |
| Trees have all twigs to, and are cards from | 14 m, 45 m | 19 m, 57 m | 25 m, 70 m | 40 m, 110 m |
| Ferns end at | 35 to 60 m | 55 to 85 m | 75 to 110 m | 105 to 150 m |
| The pool's mirror | 0.35 of the picture | 0.5 | 0.75 | 1 |
| Rocks may be off by | 2 pixels | 1.5 | 1 pixel | 0.5 |

The renderer finds the size, for 60 pictures a second or as many as were chosen; words and figures over the picture stay sharp. What needs other shaders or
another wood is made ready while pictures go on in the old looks (by the renderer, and in `src/sight.velt`). Half or a third of
the screen's pictures are those that the window says are due, each second or third one (`src/beat.velt`): nothing waits by a clock of its own.

## Steps

| # | Step | Done when |
|---|---|---|
| 1 | The land, the wood, rocks, water, light | seven views are looked at (done) |
| 2 | Walking, by hand and by the pilot | a test walks all 410 m; feet and picture agree within 2 mm (done) |
| 3 | A start that is quick and says how far it is | the rocks come from files, the curtain is up at once (done) |
| 4 | What grows low: grass, better leaves, ferns with forms for each distance | the ground beside the way is no longer bare, and the dearest view costs no more than today without grass |
| 5 | Sound: wind in the crowns, water that is heard from where it runs, steps by what one treads on | with closed eyes one knows whether one is at the stream |
| 6 | The lantern: taken from its stone, carried, hung up (done) | its light falls on what is near; with shadows once a light to all sides can throw them |
| 7 | Saving: where one is, where the lantern and the raft are (done), the hour (with 8) | closing and opening goes on at the same place |
| 8 | The evening goes on into night while one walks | sky, sun, mist and exposure move, and no shadow jumps |
| 9 | The land in cells that come and go, from level files (E26) and not from code: this is the game for large worlds | the same walk in a valley four times as wide, with the same memory |
| 10 | Quiet edges: a title, a pause, settings (done), less motion for those who ask for it | someone who never saw it can begin, stop and come back |

4 comes first, as it is what the eye misses most. 5, 6 and 7 don't touch each other. 9 waits for levels that move things from
one cell to the next.

## Figures

What a picture may cost at 2560 by 1440: 8 ms on a good card, 16 ms on a middling one, and at most 4 ms of the processor. A step
of the game: under 0.5 ms. A Mac (M4) took 82 ms for a picture in the middle of the way before the ferns ended; on a software card a step takes 0.08 ms. The
dearest view, out of the wood, draws in 167 calls and 3.1 million triangles, without rocks and shadows (`tools/count.velt` leaves
out one kind after the other). It was 11.8 million while each fern was drawn however far away; now they end at some 110 m, each at a place of
its own, and beyond the ground has their colour. From some 25 m on a fern has 4 triangles a frond instead of 24, from some 55 m on 2.
All of these are from before there were several looks, and hold for `fine`.

## What is missing in the packages

- **Ground.** Tiles of one fineness do for 500 m. Square kilometres need levels of detail that join without a crack, and cliffs,
  which a height for each place can't give.
- **Grass** by the ten thousand that bends in the wind, and a far wood that isn't one card for each tree.
- **Night.** There are no stars and no moon, and nobody has measured what a sky that changes in each picture costs.
- **What a shader knows of its surroundings:** the ground at a rock's foot had to be told by hand, one height for each rock.
- **Birch bark** is so white that it shines in the shade, and ferns are stiff.
- **Shadows of a light to all sides:** a lantern that is carried lights what is near, and nothing throws a shadow in its light.
- **Words while loading** need all of `velvet/native`; a window alone can only draw.
