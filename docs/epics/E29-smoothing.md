# E29: smoothing over several pictures, the design

Pieces 8 to 10 of [E29](E29-graphics-settings.md). Pieces 1 to 3 of its order are built, as `RendererOptions.overTime`: what stands still, what moves
and has bones, and what shaders move. It is in no level until its cost is measured on a Mac and a PC. The steady depth, and what is drawn after it, are to come.

**What it is.** Each picture is drawn with one sample a pixel and the camera a part of a pixel aside, and is mixed with what the pictures before had at the same place of the world. `smoothing` gets a third
value: `off`, `samples`, `time`. It is for what samples don't help: leaves, needles, grass and everything else that is thinner than a pixel, and for a picture that is drawn smaller than it is shown.

## How others do it

The design follows the documentation below. Later, when counting texture reads, we also looked at the filters in Filament and Godot. No code was copied.

- **Filament** lets a game filter the new picture and the past separately.
  ([options in the React Native binding](https://margelo.github.io/react-native-filament/docs/api/interfaces/TemporalAntiAliasingOptions))
  We keep both filters. The new one finds thin edges and the old one keeps them sharp as the eye moves.

- **Bevy** wants samples off, and movement written for everything on screen, "very important". It is not for what is blended by alpha; particles are drawn after it. `reset` forgets the past, after a cut. It names its
  own faults: ghosts behind what moves, and thin things that flicker or disappear.
  ([TemporalAntiAliasing](https://docs.rs/bevy/latest/bevy/anti_alias/taa/struct.TemporalAntiAliasing.html))
- **FSR 2** takes colour, depth, movement and the shift. The places come from a Halton (2, 3) row of `ceil(8 n²)`, where `n` is how much larger the shown picture is on a side. Images are read finer than
  their distance says, by `log2(drawn / shown) - 1`. `reset` is for a cut; a mask says where something writes no movement; "locks" keep thin bright things from being held within their neighbours' colours. What is cut out
  by alpha, and what a vertex shader moves, is to write its movement. ([manual](https://gpuopen.com/manuals/fidelityfx_sdk/techniques/super-resolution-temporal/))
- **Unity's HDRP** needs movement too, and doesn't allow it together with samples, nor with a size that changes while it runs.
  ([manual](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@17.2/manual/Anti-Aliasing.html)) We need the second: see "A size that moves".
- **Godot** has it beside samples, and says that it blurs a little in motion and leaves ghosts.
  ([docs](https://docs.godotengine.org/en/stable/tutorials/3d/3d_antialiasing.html))

Where a thing was, for what isn't only seen from elsewhere:

- **Unity's HDRP** writes it for the things that moved or bend, in a pass before the picture; "camera motion vectors for pixels that did not write motion vectors" are worked out from the depth afterwards. A thing can be
  told to write none, and what is seen through writes none by itself.
  ([manual](https://docs.unity3d.com/Packages/com.unity.render-pipelines.high-definition@17.2/manual/Motion-Vectors.html))
- **Bevy** has a pass for it too, two half floats a pixel, with the last picture's matrices and bones.
  ([prepass](https://docs.rs/bevy/latest/bevy/core_pipeline/prepass/index.html))
- **Godot** runs each vertex shader a second time, "with the previous camera transform", and stores the difference in a texture.
  ([docs](https://docs.godotengine.org/en/stable/engine_details/architecture/internal_rendering_architecture.html)) Whoever sets a thing down elsewhere has to say so, or it leaves a ghost: `instance_teleport`.
  ([docs](https://docs.godotengine.org/en/stable/classes/class_renderingserver.html))

Ours is the first two's way, but without their pass and their texture: only what moved works its old place out, in the picture itself.

## What it needs from velvet/3d

**The shifted camera.** Only the matrix that the main pass draws with. What chooses forms, shadows, lamps and picking go on with the plain one, or they would tremble. 8 places at full size, more for a smaller picture.

**Movement,** in the alpha of what is solid: that is 1 always, and in a half float there are 16384 numbers from 1 up, 7 bits for each way of a pixel. So the main pass needs no second target, and the pipelines of it stay as
they are. (More bits, and rounding by chance, changed nothing that could be measured.) By three kinds:

| What | Where it was |
|---|---|
| stands still | from its depth and the last camera; nothing is written |
| is moved, turned, or has bones | the rows of its matrix, and its bones, as they were in this view's last picture; only of what changed |
| is moved by a shader: leaves, grass, a game's own | the same function a second time, with the last picture's `time` |

The third is twice the work for each corner of a leaf: its cost is the first thing to measure. A shader of a game's gets it by itself when `time` is all that changes in it; one whose values change as well needs the
last ones kept.

**Where the old rows are.** Each view saves its own rows on the card after drawing. Two cameras can draw at different rates. A short list says which groups of 64 objects and which skins changed since this view last drew.
The card copies their rows behind the draw indices in the same buffer. It moves the saved rows when that buffer grows. A surface with bones and two buffers of a game's own still needs only eight storage buffers.
In the ordinary draw list two bits per object distinguish unchanged rows, moved rows and no previous pose. A still object can sway with the wind, so its shader runs again at the previous time.
Changing the same object's shape, material or shadow setting keeps that previous time and uses the current rows.
A new object, one returning after it was hidden or one taking another's slot runs its shader only at the current time.
Fine pieces chosen on the graphics card have their own list without these bits. Their timed shaders still replay the previous time when they return.
The first picture saves all rows. After that, if the same group keeps moving, even the list of groups stays on the card.
With smoothing and a visible sky, the buffer takes 52.5 bytes per object and 48 per bone, with a quarter to grow. In a very large world that can exceed the size a card allows for one binding.

**Set down elsewhere:** a way of more than about 30 drawn pixels across or down counts as none that is known, and the thing begins anew there. So nobody has to say it.

**What isn't told yet:** a fine model, whose pieces the card chooses, when it is moved as a whole; and a shader's own values that change from picture to picture. Both are held within the colours around them, as
everything else, and are a little less smooth while they move.

Only the picture asks for it: the shadows' maps and the depth that is drawn before the picture need no movement, and their shaders work out one place. (The rough try worked out both there too, and paid for it.)

**Leaves** are cut by a plain test, which the shift makes smooth. Where a tree goes from one form to the next the pattern is another in each picture, so that it becomes a fading over.

**Images** are read finer than a pixel's distance says, by `log2(shown / drawn) + 1` halvings: several places of a pixel are looked at, and the target has more pixels than are drawn. It is done on the finished text of a shader, so a game's own
ones have it without a word.

**What was hidden** a moment ago has no past: the old colour goes when its depth doesn't fit, and otherwise is held within the mean and the spread of the 3 by 3 pixels around. Too tight and leaves flicker again, too
loose and there are ghosts: this is the one knob that matters, and it is set by numbers and by eye.

**The past is as large as the target,** two pictures by turns, in linear light.

**A size that moves** then throws nothing away: the drawn picture is another part of the same target, and this step enlarges it in the place of today's (`Small`).

**The player's hands** move with the camera: they are things with bones and a last place, the second row of the table.

**Mirrors** go without: their pictures are small and soft.

## What is drawn after it, and a depth that keeps still

The order: the world; this step; what is seen through, water, particles; bloom, colours, text. What is seen through has no single place to have moved from, so it is drawn at the target's size, onto the finished picture.
But it has to be hidden by what stands in front, soft particles fade where they touch something, and water is darker where it is deep: all of these read the depth. The depth of the main pass won't do: it is as small as the drawn
picture, and shifted another way each time, so that every edge of a leaf before the water would tremble by a pixel.

So this step writes a second thing, **a steady depth,** as large as the target, and those after it are tested against that and read that:

- For each pixel of the target the drawn depth is read at the place without the shift: the nearest drawn pixel, never a mean of two, as a mean of near and far is a place where nothing is.
- The last steady depth is brought to today's camera, as the colour is, and stays if it lies within the nearest and the farthest of the 3 by 3 drawn pixels around, a little wider for what stands at a slant.
  Else the drawn one is taken. An edge then stays where it is until something really moves.
- It costs one number a pixel for the past and one for the depth that the card tests against, at the target's size, and a small pass that writes the latter.

Its weakness: a leaf thinner than a drawn pixel is there or not there, while its colour is mixed. Behind it water may be seen a little too much or too little, but always the same. Edges of what is seen through are as with one
sample; if that shows, it is drawn with samples of its own.

## Shadows on the ground: no filter of their own

Their edges shimmer while one walks, twice as much in a picture of 60 % as in a whole one: the picture's pixels are too coarse for them. A wider look into the shadow's map was tried and left. On flat ground a pixel covers a long
thin strip of the map, so the nine looks were laid along that instead of over 5 by 5 of its pixels. How much the difference to a picture with 16 looks a pixel changes from one picture to the next, of 255, for the shadows alone
(measured on a software card, `medium`'s sharp shadows, 16 pictures of the valley's walk, at one place and one hour):

| | today | along the strip | rough smoothing over time |
|---|---|---|---|
| 60 % | 3.22 | 3.11 | 2.56 |
| 100 % | 1.52 | 1.26 | - |

A stronger one made it worse. So smoothing over time is what helps them, without a line about shadows.

## The past lags a little

It is read between its pixels, by a filter 4 wide. That can't move something as thin as a pixel by a tenth of one: it stays behind by some hundredths in each picture, and over ten pictures one measures it. On thin bars before a sky, that a
camera passes slowly, most of the gain went by that; a filter 6 wide, or a past of 5 pictures instead of 10, brought half of it back. In the valley's wood the same two changed next to nothing in how near it is to the truth, and fewer
pictures flicker more. So it stays at 4 wide and 10 pictures, which is the cheapest too. For a game of thin wires this is the place to look.

## When there is no past

- **A cut:** `camera.cut()`; and by itself when the camera went farther or turned more in one picture than anybody walks or looks around. That picture is as with one sample, and the next ones get better.
- **A still picture:** Velvet draws only when something changes. It goes on for one round of the places, then rests. A test counts them.
- **A lost card, another size of the target, `smoothing` chosen anew:** as a cut.

## What it gives back

The samples: their memory for colour and depth, and their time. It has to cost less than they do on the cards we have, or no level gets it.

On an M4, using two pictures in turns saved about 0.2 ms at 2560 × 1440 and 0.4 ms at 3420 × 2214. Gathering depth added 0.3 to 0.7 ms and skipping the past on flat patches added 0.05 to 0.12 ms.
Sharing samples in a compute pass saved only 0.1 to 0.4 ms once bloom and the finish had read its result, and changed some pixels. The mix still takes about 2.3 ms at 2560 × 1440. A later trial could use half precision where the card has it.

## The order

A rough try first, thrown away afterwards: the shift, the mixing, and leaves with their movement, on the valley's walk. It is filmed beside today's picture at the same size and at 60 % of it, measured against a picture with 16
looks a pixel, and timed on a Mac and a PC. **If it isn't clearly calmer than today, and no dearer than 4 samples, it ends there.**

| # | Piece | Done when |
|---|---|---|
| 1 | The shift, the past, what stands still; `camera.cut()`; rest | a still picture after 16 is nearer to one with 16 looks a pixel than 4 samples are; after a cut nothing of before is seen; it rests |
| 2 | Things that move, and bones | each kind against its place worked out by hand; something that crosses a wood leaves no trail |
| 3 | What shaders move | leaves in the wind while walking, against 16 looks a pixel |
| 4 | The steady depth, and what is drawn after | the edge of a trunk before water stays on the same pixels while the camera stands; particles fade as they do today |
| 5 | Enlarging by it, a size that moves | beside today's at 0.6 and 0.67; no jump when the size changes |
