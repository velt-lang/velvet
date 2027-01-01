# E29, piece 4: shadows as a graphics setting

**Goal:** whoever plays, or the level a card begins at, says how much shadows may cost, in every game, with one word. Today a game can only change its own light
(`Light.shadowDistance`, `Light.size`), as the valley does with two settings of its own, and nothing makes the maps smaller: a sun takes four of 2048 by 2048, 64 MB, on a phone too.

**Status:** pieces 1 to 3 are built; nothing is measured on a card yet. **Folder:** `packages/scene3d`. **First users:** Lamplight, the valley. The rest of piece 4 (a low occlusion, plants) is not in it.

## What is chosen

```ts
graphics.set({ shadows: "low", softShadows: false }); // as every other setting: by a level, or by hand on top of it
```

| `shadows` | Maps of the sun | Pixels along a side | How far, of `shadowDistance` | A spot's map | Memory for a sun |
|---|---|---|---|---|---|
| `high`, as today | 4 | 2048 | 1 | 1024 | 64 MB |
| `medium` | 4 | 1024 | 0.75 | 1024 | 16 MB |
| `low` | 2 | 1024 | 0.5 | 512 | 8 MB |
| `off` | none | | | none | none |

`softShadows`, `true` or `false`: edges as wide as their light is large (`Light.size`), or all as sharp.

![The four steps in the valley, at its level fine](../images/shadows-valley.jpg)

![The four steps in Lamplight](../images/shadows-lamplight.jpg)

The numbers are a first guess. They stay when the pictures of each step have been looked at and the steps are measured; else they change, and the names don't.

- **Graphics only take away.** The scene says how far its shadows reach and how large its light is; a light without shadows gets none. The values are factors, never metres.
- **Nothing changes without a `Graphics`,** nor with one at `high`: every picture of today's tests stays as it is.
- **The engine's levels:** `low` has `low`, `medium` has `medium`, both with sharp edges; `high` and `highest` have all.
- **What must not be lost:** something that stands has to look as if it did. Lamplight's robot has a round, dark spot under it that is no shadow map; at `off` that is all there is. Its picture at `off` is flat, and
  at `low` hardly to be told from `high`, so `plain` has `low`.

## How

- `Given` carries the two, as it does mirrors and occlusion, and hands them to `Shadows.prepare`. They belong to the renderer, not to the world: two renderers of one world may differ.
- **`shadows` holds at once, without a shader.** The shader goes through the sun's maps in turn and passes by one that says it has nothing at that depth. So fewer maps are entries of the table that say so, and `off` is all of
  them, as is a spot whose place is behind it. The price: at `off` the shader still asks, which is some instructions for each pixel; what costs is gone, the maps' drawing and the looks into them. Another shader
  for `off` comes only if that is measured to matter.
- **They fade where they end before the light says,** over the last quarter of the way. With all of them (`high`) the last map goes over into light at its edge, as it always did.
- **The widest edge stays as wide in metres:** it is counted in pixels today (`WIDEST`), so it goes with the map's side. So does the step in which a map moves.
- **`softShadows` holds when its shaders are there,** as smoothing does: the shader for sized lights is long, and a phone that begins without them mustn't have to make it. Until then the picture stays as it was.
- **A mirror** that looks up the eye's maps has what the eye has; one with maps of its own gets the same choice. `Mirror.wideShadows: false` still takes them from that mirror alone.
- A change makes the maps anew, and the next picture draws all of them: one dear picture, as the first. Nothing here moves by itself (E29, section 4: a shadow that changes while one looks is seen).

## In the games

- **Lamplight:** `fine` has all, `middle` has `medium`, `plain` has `low`.
- **The valley:** its own `valley.shadows` and `valley.softShadows` go, and the page shows the engine's two instead. Its sun always has its size, and the distance of its level, divided by what the engine takes, as its mirror is
  done. What somebody had chosen by hand for the two is left out when it is read again, as E29 has it for a setting that is no more.

## The pieces

| # | Piece | How it is tested |
|---|---|---|
| 1 | `shadows` in the engine | how many maps each step draws; where its shadows end, and that they fade there; `high` is the picture without a `Graphics`; `off` is the picture without shadows, for a sun and a spot; there and back leaves the same picture and no memory |
| 2 | `softShadows` | `false` is the picture of a light without a size; a renderer that begins without never asks for the long shader; the picture stays until it is there |
| 3 | The valley and Lamplight use them | their pages and levels; a picture of each level, looked at |
| 4 | Measured | passes, draws and triangles of the maps (counted); then ms on a real card, one program in turns: old, new, old. Linux here draws on the processor and says nothing of a card |

## How others do it

Read in their documentation; none of their code was looked at.

- **Unity** ([the pipeline's settings](https://docs.unity3d.com/6000.4/Documentation/Manual/urp/universalrp-asset.html)) has the distance in metres, 1 to 4 maps, the map's pixels, and soft edges in three grades or none, each on its own in the asset of a quality
  level. It [warns](https://docs.unity3d.com/6000.2/Documentation/Manual/shadows-optimization.html) that soft edges may cost much on phones, whose cards draw in tiles, and says that more maps are slower.
- **Godot** ([lights and shadows](https://docs.godotengine.org/en/stable/tutorials/3d/lights_and_shadows.html)) has one size of the map for the whole project, and names a shorter distance as what makes shadows both better and faster. Edges that widen with the distance
  cost much, above all for a sun, and it advises to let who plays turn them off. Phones have [defaults of their own](https://docs.godotengine.org/en/stable/classes/class_projectsettings.html): a map half as wide, and the cheapest edges. Both can change while a game runs.

What is taken: the four things that are turned down are the same, and soft edges can be turned off by themselves. What is different: one word sets pixels, number and distance together, since a shorter distance is what lets a
smaller map stay sharp, and who plays needn't know that; factors and not metres, since only the scene knows how large it is; and nothing is different on a phone by itself: a game's first level says so (E29, section 7).

## Open

- What each step saves on a phone's card: measured with Lamplight on one.
- More than these for spots: how many throw shadows at once (16 today).
