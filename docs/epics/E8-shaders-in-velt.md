# E8: our 3D shaders in Velt instead of text

**The question:** should the shaders of `packages/scene3d` become functions in Velt (`@gpu`) that the compiler prints as WGSL?

**Decided (24 December 2026):** yes to steps 0 to 2, which give the most and risk the least speed. Steps 3 and 4 touch what each
pixel of a picture runs through; they are a new question once step 1 has been measured on real cards. Each step stands by
itself and may be the last.

**The goal:** a function in Velt is as fast as a shader written by hand, in every case, and nobody needs text. What isn't as
fast yet stays text until it is. Steps 3 and 4 are wanted then, each when the three cards show the same speed.

## What still stands between

Counted on Velt 3925e88126: each case as a small function beside the same by hand, as SPIR-V, without what only moves numbers.
Of 45 cases 39 are the same (20 on d68460818), where the function uses the words of `velt/gpu`. What costs more:

| What | By hand | In Velt | What to write instead |
|---|---|---|---|
| `Math.pow` with an odd constant, where the compiler doesn't see that the base is 0 or more | 1 | 5 | `pow` of `velt/gpu` |
| `Math.pow` with an exponent that isn't constant, the base 0 or more | 1 | 3 | the same |
| `Math.round` | 1 | 5 | `roundEven`, where a half may go either way |
| `1.0 / Math.sqrt(x)`, `x >= edge ? 1.0 : 0.0` | 1 | 2 | `inverseSqrt`, `step` |
| `smoothstep` of a vector written out | 1 | 7 | `v.smoothstep(low, high)` |
| Four bytes of a `u32` as a colour, the bits of a `u32` turned round | 3, 4 | 13, 26 | `unpack4x8unorm`, `reverseBits` |
| `%` of whole numbers | 1 | 3 | nothing |
| Parts of a vector in another order | 0 | 0, and two moves more | nothing |

Our own shaders, instructions a pixel, and with the moves:

| | As text | In Velt | Text with moves | Velt with moves |
|---|---|---|---|---|
| The sea of the tests | 1,263 | 1,263 | 2,274 | 2,314 |
| The flag | 1,119 | 1,119 | 2,052 | 2,080 |
| The wet stage, with the engine's own light | 3,122 | 3,121 | 5,592 | 5,706 |
| All light on a surface (a trial): sky, up to 26 lamps, shadows | 1,073 | 1,046 | 1,862 | 1,777 |

**What is called many times in a pixel gets values, not a struct.** A function takes a struct apart anew at each call. The soft
shadow looks at its map 45 times a pixel: with what it needs in structs all light had 243 moves more than with parameters. A
struct that is handed over once is no harm.

No real card has been measured yet with these.

| Only text can do it | What of ours uses it today |
|---|---|
| Read a colour picture with several samples a pixel | the finish, the resolving, bloom's first step |
| How fast a number changes between two pixels: `fwidth`, `dpdx`, `dpdy` | the edge of the sun, the edges of holes, bumps without tangents, how far a highlight spreads |
| What the runs of a group share, and wait for each other | the sorting of particles |
| An array of a fixed length in a struct | the shadows' eight parts. (Written as eight fields it works.) |
| `textureGather`, a bias or a gradient for `sample` | nobody |
| A function whose body is the library's WGSL | `lit`, `sky`, `lamps` and `lamp`: our library puts them in itself |

## What there is

About 1,100 lines of WGSL in strings, in 32 pieces (round 32). They are joined by `#include` and by replacing marks (`LOOKS`, `SHINES`,
`UNLIT`) for each kind of surface. A mistake shows when a test makes that kind of shader. The bytes of each uniform block are
written by hand, by index, and nothing but a picture tells when they don't fit.

## What it gives

1. **Mistakes at build time**, at their line, also in kinds of surfaces that no test draws.
2. **The bytes by themselves**: the struct that Velt code fills is the one that the shader reads.
3. **One function for both sides.** A test calls it on the processor, without a card, for one pixel. The sky's colour, a
   shadow, a particle's step can also be asked for in the program.
4. **For apps**: a `Shader`'s `surface`, `vertex` and `light` are functions beside the component, with the editor's help. Today
   they are text.

What it does not give: faster pictures. Nor does all text go: entry points, bindings and the choice between kinds of surfaces
stay ours, in short WGSL around the functions.

## What is known already

Trials on a compiler that isn't ours yet, drawn into whole floats beside our own text, on Linux with a GPU in software. The
last two columns are the instructions that the card is given (SPIR-V, calls taken in, loops counted once, without mere moves).

| What | Numbers that differ | Ours | Velt's |
|---|---|---|---|
| Shadows of sun and spot, whole | none | 849 | 901 |
| Light from the sky, by roughness | none | 27 | 30 (40 before a struct was padded) |
| A surface with five images | none | 36 | 38 |
| The sky blurred, a pixel's 256 looks | at most 0.000008 | 98 | 141 |
| The sharp enlarging | none | 359 | 402 |
| The blur behind glass | none | 67 | 72 |
| Hearth's fire, whole | at most 0.0000006 | 833 | 986 |

Pixels without a colour, results in two images, samples of depth and six faces in one pass were right to the last bit too. The
processor gives nearly the same, but not for noise that is the fraction of a large number: neon's grain was 5 of 255 steps off.
Not tried: the loop over the lamps, bloom, the finishing pass, bones, and any real card.

## What it costs

- **Speed.** The trials above had 6 to 18 % more instructions in most, 44 % in one. What made them is mended in Velt since:
  the table under "What still stands between" is how it is now. A driver may take such things out again, or not: 26 instructions
  too many on the way of a lamp cost up to 10 % on an Intel card, and nothing on the two others. So counting warns; only
  measuring decides.
- **Dependence on a young compiler.** Twice within a day a new version of it wanted another field from `packages/gpu`, and
  nothing built until that was there. Everything stays on the pinned version.
- **Two ways at once** for as long as it lasts: some functions in text, some in Velt. The text calls the printed functions, so
  they go together, but whoever reads has to know both.
- **Not known:** how much longer the package takes to build, and what the printed text does to the time Windows takes to
  compile a pipeline.

## The order

**0. What has to be there first.** A pin with small arrays, results as structs, `null` for a pixel, textures of depth, cube
maps, and arrays in uniform memory and of textures: all are built and were tried here, none of them is in round 32's compiler. And
`packages/gpu` learns to make pipelines that draw, and to bind textures and structs, from such a function: today it runs those
over arrays of numbers. The trials did this by hand.

**1. What is made once, or once a picture** (about 380 lines): the sky's images, bloom, resolving, enlarging and the finishing
pass. Few kinds, each a pass of its own, easy to compare and to take back. *Done when* no picture changes and the three cards
are measured.

**2. Own shaders and effects for apps.** `new Shader({ surface })` takes a function as well as text; text stays. The engine's
own surface needs no change for it. *Done when* the sea and the flags of our tests exist both ways with the same picture, and
the errors name the app's line. How it is written: `E8-3d.md`, "Own shaders". Effects still take text. A `light` may ask for the engine's own light.

**Beside these, the particles** (about 300 lines). Written: `packages/particles/src/flying.velt` has the step, `showing.velt` how they
are drawn. One function is the step for all kinds: solids that go with the object and balls that push the air are a `bool` and a
number, constants in the entry point, so that a driver leaves out what isn't asked for. Two things stay WGSL round it: the loop
over a picture's steps with the places for those that a hit lets be born (`atomicAdd` for several at once), and what the engine is
asked: light, fog, what is behind. The sorting stays text. `bench/functions.velt` holds both against the text, pair by pair.

**3. Shadows, fog, and what small things in the air ask** (about 200 lines).

**4. The surface itself** (about 480 lines): materials, the lamps' loop, corners with bones, the shadows' casters. Last, as each
pixel pays for it, and as its kinds are what replacing marks does well: they would become constants of the pipeline or `bool`s
of the uniform block. Leaving it in text for good is a sound end, too.

## How we prove that no picture changes

1. **Function beside text.** As long as both exist a test draws both over the same inputs into whole floats and compares every
   number; the bound is 0.00001, and a function that can be the same to the bit has to be. A third run on the processor. This is
   what the trials did; the tests are written for a good part of steps 1 and 3.
2. **Every picture that is kept**, written out before and after, the same to the byte on Linux. On the Mac and on Windows the
   pictures kept there.
3. **Speed: each step on the Mac, NVIDIA and Intel** with `scripts/round-cost.sh`, the step before against it. More than 3 % in
   any scene goes back to text, or to the owner. The count of instructions goes with each pull request, as a warning.
4. **One step, one round.** The text leaves the round after its function came: until then going back is one line.
5. **Breaks**, as everywhere: a wrong constant in each function has to be noticed.

## Decided

1. Steps 0 to 2 are done, one step a round.
2. Apps may give their shaders as text for good, as much of what is written about shaders elsewhere is WGSL.
3. Still open: steps 3 and 4, after the figures of step 1.
