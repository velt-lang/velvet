# E8: a curtain that moves until a world's first picture

A plan, with what is known so far (`apps/neon/bench/start.velt`). Built: steps 1, 2 and 4. Step 3 waits for the Mac's run of the bench.

On the Mac the city's curtain stands for some 325 ms before the first picture, and for some 50 while the people are read. Wanted: 16 ms at most, or to know what is left.

## What the way was made of

Counted without a card (`VELVET_GPU=none`, so these are the same on every machine); milliseconds of the processor alone, Linux, release by Cranelift:

| Part | what the card is told | the thread stands, longest |
|---|---|---|
| the people's files | 3 pipelines made while the thread waits: `generateMips`, one for each format | 6 |
| the city | 17 pipelines beside the thread; 417 passes that paint its images | 19 |
| `prepare` | 50 pipelines beside the thread, but their texts are put together in one go | 22 |
| the first picture | **6 pipelines made while the thread waits**, 25 MB into 106 buffers, 21 textures, 26 passes that compute | 10 |
| the ones after it | 0.7 MB, no pipeline | 4 to 5 |

So the processor alone takes 10 ms for the first picture. What is over that is the driver and the card. Three things do that, and which is how much only a real card says:

1. **Six pipelines that nobody made ready.** All are of velvet-particles: three that compute, three that draw. `Renderer.prepare` doesn't reach what draws itself (`Drawn`). On Linux's software card they take 60 to 67 ms, on the thread.
2. **All that is seen goes to the card at once:** 25 MB of corners and tables. Images are paced since round 40, geometry isn't.
3. **`waitForGpu` at the end of `raise`** keeps the thread until the card has done all that it was given, also what it hadn't done before.

It isn't shadow maps: this city draws none in its first picture.

The 50 ms while the people are read may be the three pipelines of `generateMips`: one of them took 11 to 25 ms of the longest wait there on Linux's software card. The bench says for each long wait how many pipelines were made in it.

## The plan

Each by itself. The first two need no figure: a pipeline that is made while the thread waits is wrong with every driver.

1. **Built.** `Drawn.ready` makes the pipelines of what draws itself beside the thread, and `Renderer.prepare` calls it, for what mirrors show too. Particles have it. For one that doesn't, the first
   picture with it waits, as before. The city's first picture waits for no pipeline now: 60 to 70 ms less on Linux's software card.
2. **Built.** `readyMips` makes the shader of `generateMips` for a format beside the thread; reading a glTF file waits for it before its first image, and the city before it paints its own.
3. `prepare` puts the shaders' texts together with a turn between, and sends what is seen in pieces, by the measure that images have (`turnFor`). Only if the Mac says that it is worth it.
4. **Built.** `gpuDone`, beside `waitForGpu`: resolves when the card has done all that it was given, and leaves the thread to others. `raise` uses it, so the curtain is drawn meanwhile.

The first picture stays the same to the last bit, and who doesn't call `prepare` sees nothing of it. The tests count without a card what is told between two turns: no pipeline, and no more bytes than a piece has.

What it can't do: the card does one thing after the other, so a curtain's picture waits there for whatever was sent before it, however free the thread is.
