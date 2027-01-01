# E8: a curtain that moves until a world's first picture

A plan, with what is known so far (`apps/neon/bench/start.velt`). Built: steps 1, 2 and 4. Step 3 is dropped: the Mac's figures don't ask for it.

On the Mac the city's curtain stood for some 325 ms before the first picture, and for some 50 while the people were read. Wanted: 16 ms at most, or to know what is left.

## What it is now

An M4, no window, 2880 by 1800, before and after by turns; for how long the curtain stands, best / median / worst in milliseconds:

| | before | after |
|---|---|---|
| the first picture, the processor's part | 34 / 35 / 49 | 27 / 31 / 32 |
| the first picture, until the card is through | 55 / 82 / 151 | 27 / 31 / 33 |
| the same, of programs under a new name | 56 / 123 / 126 | 28 / 30 / 32 |
| the people's files and the city | 48 / 54 / 61 | 48 / 51 / 56 |

The first run of all was the only one whose shaders the system hadn't kept from before: there the curtain stood 346 ms, and 269 of them were the six pipelines of step 1. So those are the 325 ms that were seen. How
long it stands on such a cold machine now isn't measured. The whole start takes as long as before.

What stands longest now is the making of the city: some 42 ms in one go. No piece of it keeps the processor for so long on Linux (20 at most).

## What the way was made of

Counted without a card (`VELVET_GPU=none`, so these are the same on every machine); milliseconds of the processor alone, Linux, release by Cranelift:

| Part | what the card is told | the thread stands, longest |
|---|---|---|
| the people's files | 3 pipelines made while the thread waits: `generateMips`, one for each format | 6 |
| the city | 17 pipelines beside the thread; 417 passes that paint its images | 19 |
| `prepare` | 50 pipelines beside the thread, but their texts are put together in one go | 22 |
| the first picture | **6 pipelines made while the thread waits**, 25 MB into 106 buffers, 21 textures, 26 passes that compute | 10 |
| the ones after it | 0.7 MB, no pipeline | 4 to 5 |

So the processor alone takes 10 ms for the first picture. What was over that was the driver and the card:

1. **Six pipelines that nobody made ready.** All are of velvet/scene3d/particles: three that compute, three that draw. `Renderer.prepare` doesn't reach what draws itself (`Drawn`). On Linux's software card they take 60 to 67 ms, on the thread.
2. **All that is seen goes to the card at once:** 25 MB of corners and tables. Images are paced since round 40, geometry isn't.
3. **`waitForGpu` at the end of `raise`** keeps the thread until the card has done all that it was given, also what it hadn't done before.

It isn't shadow maps: this city draws none in its first picture.

The 50 ms while the people are read were not the three pipelines of `generateMips`, as was thought first: without them it is the same on the Mac. (On a machine that has kept no shaders they may count, as the six do.)

## The plan

Each by itself. The first two need no figure: a pipeline that is made while the thread waits is wrong with every driver.

1. **Built.** `Drawn.ready` makes the pipelines of what draws itself beside the thread, and `Renderer.prepare` calls it, for what mirrors show too. Particles have it. For one that doesn't, the first
   picture with it waits, as before. The city's first picture waits for no pipeline now: 60 to 70 ms less on Linux's software card.
2. **Built.** `readyMips` makes the shader of `generateMips` for a format beside the thread; reading a glTF file waits for it before its first image, and the city before it paints its own.
3. **Dropped.** `prepare` could put the shaders' texts together with a turn between, and send what is seen in pieces, by the measure that images have (`turnFor`). But all 25 MB with everything else of the processor's part take 22 ms on
   the Mac, and while the shaders are made the curtain stands no longer than from one of its beats to the next.
4. **Built.** `gpuDone`, beside `waitForGpu`: resolves when the card has done all that it was given, and leaves the thread to others. It asks the card and sends nothing for that: on Linux's software card a second submit keeps
   the thread until the work before it is done. `raise` uses it, so the curtain is drawn meanwhile. A card that is lost behind the curtain no longer ends the app: all begins anew, three times at most. (If the driver can't give a
   new one yet, `reopenGpu` throws, and that does end it; so does a third loss, also for one who has closed the window by then.)

The first picture stays the same to the last bit, and who doesn't call `prepare` sees nothing of it. The tests count without a card what is told between two turns: no pipeline, and no more bytes than a piece has.

What it can't do: the card does one thing after the other, so a curtain's picture waits there for whatever was sent before it, however free the thread is.
