# A liquid in a browser: thousands of grains on one thread

The trial of liquid (`docs/epics/E18-fluids.md`, task 7), flat at first, 2026-12-28, with Velt 0.6.0 at `42aada81d1`. The question: can
drops of a liquid without weight, that meet, part and splash, run in a browser as WebAssembly, and with how many grains? **They do.**
The liquid is `packages/liquid`, which needs nothing else; the page is `apps/web/src/liquid.velt`, the way in of `docs/spikes/web.md`.

## The method

Double density relaxation (Clavet, Beaudoin and Poulin, [Particle-based Viscoelastic Fluid Simulation](https://diglib.eg.org/handle/10.2312/SCA.SCA05.219-228), 2005).
A grain goes on as it did; then it is pushed away from where it is crowded and drawn to where it is empty, and more strongly pushed from
what is very near; its speed is the way it really made. The other choice was
[Position Based Fluids](https://history.siggraph.org/?p=108378) (Macklin and Müller, 2013), which keeps the density better by going
through the neighbours in several rounds a step. Here two passes are enough, so there can be more grains, and the first one's pull holds
a drop together without anything else.

- **Every grain works out its own way** from numbers that nobody changes meanwhile. The paper moves both of a pair at once, which is half
  the work, but then no two threads could share a step, and no card.
- **Rounder drops:** that pull reaches 2.2 grains. How full each cell of the grid is, smoothed over its neighbours, gives a second one that
  reaches farther. It costs next to nothing, as there are far fewer cells than pairs.
- **Never apart:** a grain goes at most 1.5 lengths by its speed and 0.5 by its neighbours in a step, and walls turn it back.
- **Steps** of a sixtieth of a second; pictures show places between two of them. So 30, 60 and 120 pictures a second give the same.

## How others do it

- **Unreal** ([Niagara Fluids](https://dev.epicgames.com/documentation/unreal-engine/fluid-simulation-in-unreal-engine-overview)): liquids are grains and a grid together
  (FLIP): the speeds are solved on the grid. Good for a lot of water in a box; for a few drops in the open most of the grid is empty, and
  small drops need a fine one. Not taken, but it is what to look at first for a pool.
- **Drawing:** games draw such grains as one surface from what they cover on the screen
  ([van der Laan, Green and Sainz](https://www.win.tue.nl/~wstahw/edu/2IV05/andrei/particle_rendering/provided/p91-van_der_laan.pdf), 2009, and
  [NVIDIA's talk](https://developer.download.nvidia.com/presentations/2010/gdc/Direct3D_Effects.pdf), 2010): depth and thickness into pictures, smoothed, then lit. Taken, without the depth, as it is flat.
- `packages/particles` doesn't fit: its particles live on the card, in worlds of scene3d, and know nothing of each other. Steps and time
  are kept the way it keeps them.

## Figures

One step, of the processor's, one thread, a shared cloud machine whose speed wanders: the best and the middle of 240 steps of drops that were just thrown about (`packages/liquid/bench/steps.velt`), in ms.

| Grains | WebAssembly (node, optimised) | native, LLVM |
|---|---|---|
| 5,000 | 2.5, 2.7 | 1.5, 2.3 |
| 10,000 | 5.2, 5.6 | 3.0, 3.2 |
| 20,000 | 11.0, 11.8 | 6.2, 6.5 |

Both end with the same places. By these figures about 10,000 grains leave room in a picture of 16.7 ms, and 20,000 take most of it.
To put the grains where they are drawn takes 0.03 to 0.17 ms more; what the page does for a picture, that and all calls for the card,
0.4 to 0.9 ms. The card's own time wasn't measured, nor was a picture natively: the page is the only program that draws a liquid.

Two things that made it fast, for whoever writes the next such loop:

- Of those a grain looks at only a third are near enough. A processor can't guess which, and that cost more than all the arithmetic. Now one
  pass only writes down who is near, without an `if`, and the two that calculate meet only those: twice as fast natively.
- V8 begins with quick, plain code and can't change a function that is running. A program whose `main` never ends stays in it,
  about twice as slow. The page comes back after each picture and is changed; the bench needs `node --no-liftoff`.

## On the card

`velvet-liquid/card` has `CardLiquid`, with the words of `Liquid`. A step is the same functions, marked `@gpu`, that the processor runs; only
the sorting is written again (`sorting.velt`), as loops whose turns can run at once: count who is in which cell, add up in blocks where each
cell begins, take a place with an atomic, move there. A step is 20 runs of the card, ten of them the sorting's; all
steps of a picture are in one pass.

After 12 steps with a pull and a splash every grain is within 0.01 lengths of where the processor has it, with a card (a program that stands
in for one, on Linux) and without. Later they part, as in any liquid: in which order the grains of one cell lie is open on the card,
so their sums differ in the last bits, and that grows.

Finer grains are slower on the screen, as each goes at most so many of its own lengths in a step. So with more than 9,000 the page lets the
liquid's time go by faster, by the root of their number: 2.4 steps a picture for 50,000.

Finer grains also hold together less against a push, and what flies off gets smaller with them. So the page pushes 50,000 less than 9,000,
by a measured rule: the drop opens as wide (179 points from the middle, against 187), and seven pieces are left after 0.8 s, not 35.
A finger that pulled too hard pressed the liquid to 62 % of its area, and it tore into small holes when it was let go; that is the step
and not the picture, and the pull is a quarter of what it was.

The page takes the card by itself and begins with 50,000. In the first second it has more, up to 200,000, if the card works less than
half of the time between two pictures, and half as many below 55 pictures a second. After that it changes only below 50, for five
seconds. `&thread` has the processor do it. The module has 3.6 MB with both.

**Too slow all the same:** the liquid's time goes by the clock, so with fewer pictures there are more steps in each, up to 12. That holds
50,000 grains in real time down to about 12 pictures a second. Below that it runs in slow motion; steps are never saved up.

**Seen in a window:** on a Mac and on an iPad with M4, 60 pictures a second with 50,000 grains, most likely the screen's pace and not the card's.
On an NVIDIA card in Chrome, without a window, no error; that card was held to a quarter of its clock and less, by heat, and gave 33 to 45.

**What is dear:** `&times` shows what each part costs the card, where the browser says. With a program in place of a card, drawing the
grains was by far the most, and all steps together a tenth of a picture. A real card may differ. For that the thickness has a quarter as
many pixels where a grain's disc still covers some.

## The page

Six passes: grains as soft discs that add up to a thickness (at half size, or a quarter), grains as dots, three that shrink and blur the thickness
widely, and one over all pixels that makes the skin. It chooses the number of grains by what a step takes in the first second, then leaves
it, unless there are fewer than 50 pictures a second for five seconds. If the number changes, the drops keep their size, and their grains are finer or coarser.
In a hidden tab the browser asks for no pictures, so nothing is worked out; after a pause it goes on where it was.

`?grains=8000` sets the number, `&first=20000` where the card begins to choose, `&hue=0` to `2` the colour, `&copied` is for a browser without a window.

## Open

- A phone and Firefox.
- The card's own times, on three cards.
- Threads: strips of cells for each worker, once WebAssembly has them.
