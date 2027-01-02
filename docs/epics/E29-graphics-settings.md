# E29: graphics settings, for every game

**Goal:** a game looks as good as the card it runs on allows, and runs as fast as its screen, without its author measuring cards and
without the player having to know what a shadow map is. Who wants to choose by hand can choose each thing.

**Status:** the valley has a page of its own with levels, values by hand and `most` (`apps/valley/src/settings.velt`); it takes its lines from the engine's `Graphics` (pieces 1 and 3). **Folder:** `packages/3d`; plants read the same
object. **First users:** the valley (E28) and the city (`apps/neon`).

**Why now:** at 2560 by 1440 and 4 samples the valley takes about 41 to 43 ms a picture on an M4, where 60 a second leave 16.7. No single
part is to blame, and what is left without shadows, trees, mirror and occlusion still takes 20.

| Left out, or made less (the rest as it was) | ms, median of a walk |
|---|---|
| nothing | 41 to 43 |
| picture 3/4 as wide and high; 2/3 | 34; 30 |
| 1 sample a pixel, not 4 | 34 |
| the pool's mirror half as large; none | 39; 33 |
| no ambient occlusion; no shadows; no trees | 36; 36; 37 |
| mist, stream or ferns | no difference that could be measured |

These are one scene on one card, each alone, and they don't add up. They say what is worth a setting, not what it costs elsewhere.

**Settings choose between looks; they don't hide what is slow.** The 20 ms for ground, rocks and sky aren't taken as given: first `velvet/3d` is
searched for waste of its own, pass by pass, and pieces 1 to 3 begin when that table is there. The figures above are from before it.

## 1. One object

```ts
import { Graphics } from "velvet/3d";

const graphics = new Graphics();                  // level "high"
const renderer = new Renderer({ graphics });
const wood = new Forest(world, { graphics, … });

graphics.level = "medium";                        // all of it
graphics.set({ shadows: "low", mirrors: "off" }); // these by hand, on top of the level
graphics.set({ shadows: null });                  // as the level says
graphics.now.shadows;                             // what holds
```

The scene still says what it *wants* (this pool is a mirror, the sun's shadows reach 170 m); `Graphics` says how much of that is *given*.
So its values are steps or factors, and never the scene's own metres. A renderer without one draws exactly as today: no picture of a test changes.

| Setting | Values | What it changes | Costs mainly | Seen |
|---|---|---|---|---|
| `size` | "auto", 0.5 to 1 | the 3D picture beside its target (`Renderer.scale`) | card, by pixels | at once |
| `smoothing` | `off`, `samples` (4), later `time` | edges | card, memory | when its shaders are ready |
| `shadows` | `off`, `low`, `medium`, `high` | pixels of a map (1024, 2048), how many maps, a factor on the reach | card, memory; draw calls | at once |
| `softShadows` | on, off | edges as wide as the light is large (`Light.size`) | card | when ready |
| `occlusion` | `off`, `low`, `high` | ambient occlusion: `high` is today's, worked out at half the picture's size; `low` is new, with fewer looks around | card | when ready |
| `mirrors` | `off` (the sky only), `low`, `medium`, `high` | a factor on their size: 0.5, 0.7, 1 | card; draw calls | at once |
| `bloom` | on, off | the light around what is bright | card | when ready |
| `plants` | 0.5 to 1.5 | how far leaves, ferns and grass are drawn, and how dense | triangles | at once |
| `detail` | 0.5 to 2 | `fineError`, and where simpler forms begin | triangles | at once |
| `textures` | `low`, `medium`, `high` | the largest size kept on the card, `fineMemory`, sharpness at a slant | memory | as they are read again |
| `aim` | pictures a second: 30, 60, "auto", the screen's, or any number between | how often one is drawn, and how small `size` may get for it | heat, battery | at once |

- **No restart and no long stop.** A value that needs other shaders holds only when they are made: until then the picture stays as it was,
  not half of each. `Renderer.prepare` and `Unready` do that work today; new is that `samples` can change after the renderer is made.
- **What the game needs to be fair isn't a setting.** Mist that hides an enemy, or how far off people are seen, is the scene's. The mist
  of today costs nothing that could be measured; shafts of light in it, once there are any, get a setting.
- Text and menus have no part in it: they are drawn at full size, always.

**What is built** (piece 1, `packages/3d/src/graphics.velt`): `size`, `smoothing`, `occlusion`, `mirrors`, `bloom`, `detail`.

- Graphics only take away. `size` is a factor on `Renderer.scale`, `detail` divides `fineError`, and a renderer with 1 sample keeps 1; a camera without bloom has none, whatever is chosen.
- Nobody calls anything after a choice: each renderer made with the object sees it at its next picture. What needs no shader is in that picture: size, mirrors, detail, and all that is
  only taken away. Smoothing, and bloom or occlusion that comes back, are there once their shaders are made; until then the picture has what it had, and nothing else waits for them.
  So a size that moves by itself in every picture holds nothing up. The last choice wins.
- `Graphics.now` is what is chosen, `Renderer.given` what the picture has, and `Renderer.waits` says that shaders are being made: a page then says "getting ready".
- What can't be made is said once, and the old picture stays.
- `Graphics.changes` counts the choices. `velvet/3d` knows no signals, so a page that is made of components keeps that number in one of its own.

## 1b. A game's own settings

How far ferns reach, how many people walk in a street: only the game knows. It puts such a setting into the same object, and then a level sets it, the page shows it, and
what is kept has it, all in one list.

```ts
const graphics = new Graphics({
  own: [{ name: "valley.trees", values: ["near", "far"], costs: ["triangles"], levels: { low: "near", medium: "near", high: "far", highest: "far" } }],
});
graphics.of("valley.trees");  // the game reads it, and does what it says
```

- **Its name has a dot**, or making the object throws. The engine's names never have one, so a setting that the engine gets later can't be one of a game's.
- Each level needs a value for it. `when: "ready"` says that it takes the game a while; when it is there the game knows, and `Renderer.waits` is about the renderer alone.
- `graphics.kept` is the level and what was set by hand, plain data for `persist`. `restore` takes it back, and leaves out one by one what there isn't any more;
  `Graphics.read` gives it from a file's text, also from a damaged one.

## 2. Levels

`low`, `medium`, `high`, `highest`: each is a plain table with a value for every setting. A game gives its own instead, with names of its own
(`new Graphics({ level: "fine", levels: { quick: {…}, fine: {…} } })`), in the order in which they are stepped through; one without a value for a setting doesn't compile. What is set by hand lies on top
until a level is chosen, also the one that is on: that takes all of it back, as one change. (A game that wants the other keeps `graphics.kept.hand` and sets it again.) A first guess: neither is it measured on the Mac and the PC, nor looked at in both games.
Until occlusion has a `low`, `medium` has none:

| | `low` | `medium` | `high` | `highest` |
|---|---|---|---|---|
| `size` | 0.67 | 0.75 | 1 | 1 |
| `smoothing` | samples | samples | samples | samples |
| `shadows`, soft | low, no | medium, no | high, yes | high, yes |
| `occlusion` | off | low | high | high |
| `mirrors` | off | low | high | high |
| `plants`, `detail` | 0.6 | 0.8 | 1 | 1.5 |

`high` is what a scene shows today, so that nothing looks worse by an update. `low` keeps its samples: a smaller picture without them
has stairs and is soft at once, so shadows, mirrors and occlusion go first. No samples is a choice by hand, and for a card that has no other way.

## 3. The first start

- **Measured, never guessed by the card's name.** `await graphics.choose(picture)`, behind the curtain: `picture` draws one dear place of the
  game. It begins at `medium`, leaves out the first pictures (a card needs a moment to reach its speed), times some 30, and goes a level up or
  down until one fits the wished time with a fifth to spare. At most three levels are tried; the aim is 2 seconds, without the shaders' own time.
- **What a person sets wins**, and is never measured over. The level and what was set by hand are plain data that `persist` (E7) keeps:
  the game puts them into its own settings, and `velvet/3d` writes no file.
- It is measured again only when asked for, or when the card, the screen's size or the game's own number for its graphics isn't the one kept. The card's
  name serves for that comparison alone.
- **A card that can't time itself** gets the level by whether pictures come in time. If that can't be told either: `medium`, on a phone `low`.

## 4. By itself, while it runs

The size is "auto" until a person chooses one: the 3D picture gets smaller when the card is too slow and larger when it has time (`Pace`, `3d/src/pace.velt`, which each renderer has for itself).

```ts
const graphics = new Graphics({ auto: { from: 0.6, to: 1, start: 0.73 } }); // the game's bounds; a level may have others (`autos`)
graphics.aim = "screen";                     // 60 at first: as many pictures a second as whoever plays wishes
if (frames % graphics.every(interval) === 0) // one picture for so many of the screen's
renderer.shown(seconds, interval);           // after each picture that was shown
```

- **The aim is a wish and no quality:** a line of its own in `graphics.settings`, that no level says and none takes back. It is kept with the rest.
- **What isn't drawn is left out evenly.** `every` says how many of the screen's pictures there are to one of the game's: 2 for 60 on a screen of 120. Where the aim is no whole part of the
  screen's rate it is the next that is more: 72 for 60 on a screen of 144. On a slower screen than the aim it is the screen's own.
- **"auto" is sixty, and more where there is room:** each of a quick screen's turns once sixty were held for five seconds at the largest size. A picture that is late takes half a second off those; it doesn't begin them anew, as a screen misses one now and then. By trying, as for the size, since a card
  that rests tells nothing of what more it could do. At the third turn missed of sixteen it is sixty again, and the next try comes twice as late, up to five minutes. The size stays
  as it is meanwhile. It needs `renderer.shown`.
- **A size chosen by hand stays,** also when the aim is missed.
- **The bounds go with what is chosen.** Something set by hand to more than the level has moves the least size up to that of the first level that has as much: the shadows of a high
  level aren't drawn in the coarse picture of a low one. The size goes on from where it is.
- **It says when it is too much.** `renderer.tooMuch`: pictures were late for two seconds, the card is why, and the size can't get smaller, or was chosen. A page of settings says so.
- **Time that isn't the game's says nothing:** a window that nobody sees, a level that is loaded, a machine that slept, shaders that are made. Nor does the second after it.
- The city doesn't use it yet: it draws into a smaller picture of its own and colours that, with a `Pace` of its own.

What `Pace` holds to:

- **Quicker down than up.** Down after a quarter of a second of slow pictures, up only after some seconds. A step up that had to be taken back
  isn't tried again for twice as long each time: that, and a gap between the two limits, keeps it from swinging.
- **A bad beginning is made up for in seconds.** The first second isn't judged, nor the one after a pause or a change of the window's size. After it had to get smaller
  it tries again soon, and while tries are kept two sizes at a time. Only a try that failed makes the next one wait longer, also one that was too much within 20 seconds.
- **Straight back after a heavy moment:** to the size that had held before it, in one step and no further, as each change is a jolt through the whole picture.
- **The card's own time counts, not the picture's.** When the processor is what is late, a smaller picture helps nobody.
- **A card that rests runs slower.** With little to do its clock goes down and its times go up: half the size took an M4 13.5 ms with rests between the pictures and 9.5 without. So
  the card's times never say that there is no room for more. It gets larger only by trying, and back at the first late picture; its times count only once pictures are late, for then it is busy.
- **A fast screen isn't worth a picture nobody can read.** Below half the size only 60 pictures a second count, also on a screen that shows 165.
- **Steps nobody sees:** at most a tenth of the width, but for the seconds in which it finds its size. Each size needs textures of its own today; with 5 steps they are kept, and what that takes is measured.
  Drawing into a part of the largest one takes no more memory, but every pass that reads the picture has to know of it: only if 5 steps are seen.
- Only `size` moves by itself. Shadows or plants that change while one looks are seen.

## 5. Smoothing over several pictures

Each picture is drawn with 1 sample, a part of a pixel aside of the last one, and put together with those before. Edges get smoother than with 4 samples, shimmer in fine
leaves goes, and a smaller picture can be enlarged better than from one alone. It needs:

- **How far each pixel moved,** also in what isn't stiff. The camera's part follows from the depth. For the rest every kind of thing has to say where it was: turned and moved
  objects, bones (last picture's), leaves and grass in the wind and shapes a game's own shader moves (the same function, with the time before), water. Particles and glass write no depth: they are drawn after it.
- **What to do where something was hidden:** the old colour goes if its depth doesn't fit, and is held within the colours around the pixel.
- **Memory:** two pictures of the past and the movement, about 75 MB at 2560 by 1440; 4 samples go for it. **Time:** it has to cost less than 4 samples do (7 to 9 ms in the valley), or it isn't worth it.

Known faults, each with a scene in the tests: trails behind what moves in front of leaves, thin twigs that come and go, a softer picture while walking, water and mirrors that smear.
**One is ours alone:** Velvet draws only when something changes. A still picture isn't done after one: it goes on for some 8 to 16 and then rests, and a test counts them.

How it is to be done, with the order of the work: [the design](E29-smoothing.md).

It is our own code, the same on all three systems. MetalFX, DLSS, FSR 2 and XeSS want the same inputs (colour, depth, movement, the shift), so one of them can take the last step's place later; none is planned.

## 6. A game makes its own page

Games look different, so there is no ready page, and nothing in the kit. The settings describe themselves, and a game draws them in its own look:

```tsx
{graphics.settings.map((s) => <Row key={s.name} name={words(s.name)} value={s.value} onLeft={() => s.step(-1)} onRight={() => s.step(1)} />)}
```

Each has its `name`; its `values`, or a range with a step; `value`, and whether that is by hand or the level's; `possible`, and if not, why; `costs` (`card`, `memory`, `triangles`: a kind, not a promise in ms);
`when` (`now`, `ready`, `loading`). `step` goes one on, which is all that keys and a gamepad need. Reading them in a component follows them, as any signal. The names are for the program; the words are the game's, in its language.
The valley's pause (E28, step 10) is the example to copy from. The editor (E20's tools) reads the same list.

## 7. Phones, and cards that lack something

Nothing is taken for granted: each feature is asked of the card once, and what it can't do is `possible: false` and has the next lower value, without an error. That holds for timing, for fine models chosen on the card, for
large buffers, and for memory that is refused. A phone (E24) starts at `low` with `most` 60 and warms up slowly: section 4 matters more there than the first start.

## 8. The pieces, a pull request each

| # | Piece | First seen in | How it is tested and measured |
|---|---|---|---|
| 1 | `Graphics`, `set`, `now`, `settings`, for what exists: `size`, `smoothing` (samples that change), `occlusion`, `mirrors`, `bloom`, `detail` | valley, city | without it all pictures as before; each value gives the picture of a renderer made that way; a change makes no picture wait |
| 2 | Its size by itself; the city's `pace` goes | valley, city | made-up times: too slow, just at the limit, a slow second, a card that rests; it settles, and the number of steps is counted. Then the valley's walk: how many pictures were late |
| 3 | Levels, by hand on top, kept by `persist` | valley | what is kept and read again; a level with a value missing doesn't compile |
| 4 | `shadows`, `softShadows` ([the plan](E29-shadows.md)), low `occlusion`, `plants` | valley | pictures of each step, looked at; the walk's time for each |
| 5 | `choose` at the first start | valley, city | made-up cards; then the Mac, NVIDIA and Intel: is what it chose what the walk confirms? |
| 6 | The valley's page, by mouse, keys and pad; `most` | valley | each setting reached by keys alone; heat and time at a half of the screen's rate |
| 7 | `textures` | city | memory on the card before and after, and nothing left behind |
| 8 | Movement of each pixel | a picture of it | each kind of thing against its place worked out by hand |
| 9 | Smoothing over time at full size | valley | the scenes of its faults, after a set number of pictures; time against 4 samples |
| 10 | The same from a smaller picture | valley, city | side by side with today's enlarging at 0.67 |

1 and 2 give the most for the least work: on the M4 they are what brings the valley near 30 a second at full quality otherwise, and 60 takes less waste, `low`, or 9 and 10. That is a reckoning from the table above, not a
measurement. 8 to 10 are the largest part, and wait until 1 to 5 are used in both games.

**Risky:** samples that change while it runs (every pipeline depends on them); 2 on a Mac without a fan, whose card changes its speed by itself; 8, which touches every kind of surface, and every shader a game wrote itself.

## How others arrange it

Read in their documentation, for names people know; none of their code was looked at.

- **Unity** has quality levels by name, each with its own set of values: render scale, shadow distance and number of maps, a factor for simpler forms (*LOD bias*).
- **Godot** has the scale and the way of enlarging on each view, beside a choice of smoothing; temporal smoothing is one of them.
- **Bevy** has smoothing by components on a camera. Its temporal one asks for depth, movement and a shifted camera, and for samples to be off; it warns of what is seen through and of particles.

What is taken: levels by name, single values on top, a factor for detail, a measured first choice. What is different: one object for all of it, and each setting says itself what it is.

## Decided

1. **60 pictures a second come before the full look.** The first start aims at 60; "looks first", which aims at 30, is the other choice.
2. **The size moves by itself** (section 4) without being asked for, between 0.6 and 1, until a person sets `size` by hand.
