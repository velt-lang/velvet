# Programs for `@gpu`

A function marked `@gpu` (`velt/gpu`) becomes code for the graphics card and stays an ordinary one. These are programs for its first step: numbers, `if`, loops, arrays and calls. Here they run on the processor; packages/gpu's tests run the same on the card. Each file stands by itself, and `refused.velt` is for `velt check`, which has to refuse it:

    velt run particles.velt

| File | What it asks of the graphics card |
|---|---|
| `particles.velt` | seven arrays, whole numbers that wrap, a helper that returns early |
| `wave.velt` | reads two arrays and writes a third, a helper that takes an array and is called with two different ones, indices with a sign, division and remainder |
| `counting.velt` | `break`, `continue`, `return` out of a loop, a table, whole numbers only |
| `refused.velt` | nothing: each function in it must be an error, at the line marked `ERROR` |

The first three run once from the first index to the last and once the other way round, and say whether that made a difference. It must not.

## Comparing the results

The checksums are of the exact bits, by the processor. Whole numbers must be the same everywhere: `counting.velt`'s checksum, and `particles.velt`'s line `ages`. WGSL lets a graphics card round each `f32` up or down and join a multiplication and an addition, so the others differ a little. How much was measured with the same sums in C, rounded in each direction, joined, and in `f64`:

| File | Most it differed by | Compare with |
|---|---|---|
| `wave.velt`, after 500 steps | 0.00041 | 0.001 for each place |
| `particles.velt`, after 600 steps | 0.000091, but for the particles below | 0.001 for all but one particle in a hundred |

Those few particles touch the floor a step earlier or later, and are elsewhere from then until they begin anew: rounded up it happened to 31 of 4096 in 600 steps, and 4 were still apart after the last. No tolerance for each number covers that, so count them.

|  | Checksum on the processor |
|---|---|
| `particles.velt` | `1b300b32`, ages `74f4aac` |
| `wave.velt` | `1592cc6` |
| `counting.velt` | `1a7030dd` |
