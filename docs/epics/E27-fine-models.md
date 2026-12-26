# E27: fine models

**Folders:** `packages/fine` (new: preparing), then files of its own in `packages/scene3d` (drawing). **Goal:** a model of millions of
triangles, and a scene of many such, drawn at a cost that follows the pixels of the picture and not the triangles of the model: no
visible popping, no cracks, and memory that follows what is seen. **Done when:** the bench's scenes of 1, 10 and 100 million triangles
cost nearly the same on each card, and an app without such a model costs what it cost before.

**The words.** A *fine model* is prepared ahead. It is made of *pieces* of at most 128 triangles, in *levels* from the source to a handful
of pieces. Neighbouring pieces of a level are a *group*. Its *error* is how far, in metres, a level may be from the source. A *cut* is the
set of pieces that is drawn: each part of the surface once, at one of its levels.

## How it works

1. The source's triangles are cut into pieces. 8 to 32 neighbours are a group.
2. A group's triangles are simplified to half as many. The edges it shares with other groups stay as they are. The result is cut into
   new pieces, half as many, which belong to the next level. There, other neighbours are grouped, so an edge that was held now is free later.
3. This goes on until one group is left, or until nothing gets simpler.
4. Each piece knows the error and the sphere of the group it was made *from*, and those of the group it goes *into*. It is drawn when
   the first is small enough in the picture and the second isn't. All pieces of a group are asked with the same numbers, so they come
   and go together. As a group's outer edges are the same before and after, no crack can come, whichever cut is chosen.
5. That holds only if errors grow upwards and each sphere holds those below it. The preparing sees to both, and the tests prove it.

So each piece is asked by itself, on any thread or on the card, without a word to its neighbours.

**Seams.** Corners at one place with other normals or other places in an image are one *point*. What moves is the point, with all its
corners, and each of them goes to the corner of the other point that lies on its own side of the seam. If one has none there, the point
stays. So a seam only gets simpler along itself, and never opens.

**What the error counts.** Places alone aren't enough: a level would pop by its light, or its image would slide. So the error, in
metres, is the largest of three: how far a corner that went is from the new surface; how far the image slides there on the surface; and a
quarter of the length that was crossed times the change of the normal (the height of a bump that would turn it so far), or of the colour.
One number says all, and one pixel of it is one pixel of any of them. The step from one level to the next is measured and added to
what was there, so the sum is never less than what it says for any corner of the source.

## What the cards allow

Read in the source of wgpu 29 (what our wgpu-native v29.0.1.1 is built from), not tried on cards yet:

| What | Metal | Vulkan | D3D12 | So |
|---|---|---|---|---|
| One indirect draw | yes | yes | yes | what we use |
| Many with one call | a loop over all of them | yes | yes | no use of it: on Metal it would cost a call for each piece |
| Their number from a buffer | no | 1.2 | yes | the same |
| `firstInstance` in an indirect draw | a feature | a feature | the shader sees 0 | it is always 0 |
| `baseVertex` in an indirect draw | yes | yes | the shader sees 0 | it is always 0 |
| Index buffer written by a compute shader | yes | yes | yes | what we use |
| Highest index | 2³² | 2²⁴ is sure, more is a feature | 2³² | below 2²⁴ |
| 64-bit atomics on a texture or buffer | some | some | some | only step 4 may ask for them |

- D3D12's zeros come from our own settings: wgpu puts the numbers right only when it checks indirect calls, which we leave off because it
  runs a compute shader before each pass that has some. Our shader must then never write a wrong number: a test reads them back.
- Sizes: we ask for the least that every card has, 128 MB in a binding, 256 MB in a buffer. Corners take 32 bytes, so 4 million of them
  fit in one binding. More than that are more buffers, and a draw call for each.

**The draw call that follows from this.** One for each material and each buffer of corners, whatever the number of objects and pieces.
The compute shader writes a list of what was chosen, two numbers for each piece (its object, its first corner), and an index buffer in
which each index is `place in that list × 256 + corner of the piece`. That stays below 2²⁴ for 65,536 pieces, 8 million triangles, in a
call. The vertex shader looks its piece up there, and then goes on as for any object.

**Bindings.** None more. The surface's shader has 14 of the 16 that count, and the list goes where `seen` is, which has the same use for
other objects (`Look` gets one bit, so these are pipelines of their own). The shaders that choose are ours alone: at most 7 storage
buffers.

**What `packages/gpu` needs** (its C header, all systems at once, before step 2's second half): `vgpu_pass_draw_indexed_indirect(buffer,
offset)` and `vgpu_compute_dispatch_indirect(buffer, offset)`. `VGPU_BUFFER_INDIRECT` is there already. No new feature of a card.

## The steps

Each is a pull request that is useful alone.

**1. Preparing** (`packages/fine`). A library and a small program: a mesh in, a fine model out, as bytes. In Velt, on all threads, with no
foreign library. The same bytes on every system: only `+ − × ÷` and square roots, which are exact everywhere; no sines; the threads' results
are joined by number, not by who is first. It simplifies by moving to one of an edge's own two corners, by the least sum of
squared distances (quadrics), so all corners of all levels are corners of the source, with their own normals and images' places.
*Tests:* every cut is closed; errors grow; spheres hold; how far each level is from the source, measured; a cube with hard edges and
a surface with a seam in its image; the bytes' sum, the same on each system.
*Exact:* only as long as no compiler joins `a × b + c` into one step, as others do on arm64. Velt's asks LLVM for no such thing. The
sum is compared on the Mac before the format settles.
*Broken input:* an edge with three triangles, flat triangles and open edges are carried: what can't be simplified safely stays as it is.
Numbers that are none, and corners that don't exist, are an error that names them. There are limits for sizes, and no loop without
an end: each level must take away a part of the triangles or it is the last.
*The format* has a version, and all it says is checked when it is read, as a file may come from anybody.
*Costs:* about twice the source's corners and indices on disk, as each level has half of the one below. Aim: a million triangles in
4 seconds on 4 threads, and less than 300 bytes of memory a triangle.

**2a. Drawing, chosen by the processor.** With what every card has, a plain draw call for each run of pieces. It proves the picture
and the choice, and stays as the way back. *Tests:* pictures beside the source's; no pixel of background through a closed model, from
any distance; picking; shadows.
*Shadows:* the sun's map may show another level than the picture, and a surface would throw a shadow on itself. So a map's choice is
finer than its own pixel, by half, and the place that is looked up moves off the surface by what the two errors can be together (it is
moved by 0.6 of a map's pixel today, `shadowOffset`). A test looks at a lit slope from near to far for dark dots.
The sun's far maps take a whole pixel, as the measured errors are far below what a group states as its worst: over their borders the first dots
came at five pixels (`far_maps.test.velt`). The nearest map and those of spots stay at a third of one.

**2b. Drawing, chosen by the card.** Compute shaders: objects, then groups in a tree, then pieces: by their error in pixels, what is out of
the view, what is hidden behind the last picture's depth. What is hidden is asked again after the first draw, against the new
depth, so nothing is missing for a picture. The sun's and the spots' maps choose for themselves, by the size of their own pixels.
*Costs:* a second pass over the world's picture for what came into sight. On cards that draw in tiles (Apple's, phones') that is dear,
so it is measured with and without, and can be off.

**3. Loading.** Groups lie in pages of 128 KB in a pack (`velvet-packs`), the coarse ones first. A limit of memory on the card. The coarsest
level is always there. What the choice wanted and didn't find is read back some pictures later and fetched on another thread; until then
the next coarser one is drawn. A group is there whole or not at all, so there is no crack then either. Never a wait in a picture.

**4. The smallest triangles drawn by our own code**: only if the figures of step 2 ask for it, and only as a choice for cards that can.

## To be measured before 2b is written

An index buffer costs 12 bytes for each triangle and picture (3 million: 36 MB) and lets the card use a corner again. The other way is one
*instance* for each piece, without indices: no memory, but each corner is worked out up to three times. A small bench with both runs on
the Mac, NVIDIA and Intel, and the better one is built.

## Cards without it

| A card without | gets |
|---|---|
| compute or storage in the vertex stage | nothing changes: scene3d needs both already |
| clocks, 64-bit atomics | the same picture; only step 4 is off |
| enough memory | a lower limit: coarser, never broken |
| speed in 2b's second pass | 2b without the look at what is hidden |

Phones: every step stays within WebGPU's least limits, so nothing here shuts them out.

## What works as for any model, and what doesn't

Materials with their images, own shaders' `surface` and `light`, lamps, shadows, fog, mirrors and picking work. Picking asks the
finest level that is there. Not in the first version, and refused with an error: bones, glass and all that is seen through, holes (leaves), and
own shaders with a `vertex`, as the bounds wouldn't hold. Many sheets that touch nowhere (hair, a tree's leaves) get simpler only down
to a point: they are what this way is bad at.

## What an app without one pays

Nothing: no binding, no pass, no line in a shader. Shown by the shaders' texts before and after, the count of passes, and
`scripts/round-cost.sh`.

## The benches

One command each, best and median: preparing (triangles a second, memory); choosing (processor, card); drawing 1, 10 and 100 million triangles
beside the same as plain meshes, with 1 and 4 samples. The large models are made by code when the bench runs.

## Open

1. The corners' size: 32 bytes as now keeps one shader. 16 would halve the memory and need another way to read them. After step 2's figures.
2. Whether objects far away, of which only the coarsest level is seen, go into the ordinary instanced draw. Probably the best way for forests
   and crowds of stones.
3. **Shadow maps when pages come.** Each arrival draws all maps anew that show a model of that kind. Only those need it in whose sight the changed
   groups lie, and while much is loading the far ones may wait and be drawn once for several arrivals.
4. **The pool by the card.** 128 MB is the same for a phone and for a large desktop, whose view at 2560×1440 needs all of it. A proposal: 64 MB on
   phones, 128 MB on cards that share the computer's memory below 16 GB, 256 MB above, 512 MB on cards with 8 GB of their own, and never more
   than the largest buffer the card binds; `finePool` still sets another. Not before a card tells its memory: WebGPU doesn't.
