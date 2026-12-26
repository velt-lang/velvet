# E19: a step of the physics on several threads

A plan, with the figures it rests on (`packages/physics/bench/parts.velt`). Built: steps 1 and 2.

## Where the time goes

One thread, Linux, a server's processor with 4 cores, release by Cranelift, 40 steps after 90 of falling, all bodies awake; best / median in
milliseconds. The bench goes through the parts of `World.step`, and all bodies end where that puts them, to the last bit.

| Scene | Step | Where pairs touch | Solver | All else |
|---|---|---|---|---|
| heaps of 20: 1,000 bodies | 3.35 / 3.93 | 0.94 / 1.10, 28 % | 2.12 / 2.57, 65 % | 6 % |
| 5,000 | 17.96 / 18.25 | 5.02 / 5.12, 28 % | 11.28 / 12.00, 66 % | 6 % |
| 20,000 | 92.33 / 99.09 | 26.35 / 28.55, 29 % | 59.75 / 63.38, 64 % | 6 % |
| one heap: 1,000 | 5.95 / 6.09 | 2.28 / 2.33, 38 % | 3.45 / 3.53, 58 % | 3 % |
| 5,000 | 34.25 / 35.80 | 12.85 / 13.97, 39 % | 19.04 / 20.37, 57 % | 4 % |
| 20,000 | 155.6 / 165.4 | 59.97 / 63.73, 39 % | 86.90 / 93.27, 56 % | 5 % |
| 200 ragdolls, 2,055 bodies awake | 19.39 / 24.40 | 2.00 / 2.57, 11 % | 16.83 / 21.32, 87 % | 3 % |

All else is finding pairs, seams, what comes fast, the boxes with the tree, and sleeping: none is over 4 %.

Of the solver its loops are three quarters in heaps and over nine tenths in ragdolls; the rest makes the rows and writes back. The heaps of
20 are 2,969 groups at 5,000 bodies, the largest with 0.4 % of the work; the ragdolls 87, the largest 4.4 %; the one heap has 95 to 99 % in
one group.

## What four threads could give at most

By Amdahl, all that is shared out at its best, nothing for the sharing itself:

| Shared out | Heaps of 20, 5,000 | One heap, 5,000 | 200 ragdolls |
|---|---|---|---|
| where pairs touch | 1.27 | 1.41 | 1.09 |
| the solver's loops, by groups | 1.58 | 1.0 | 2.6 |
| the whole solver, by groups | 2.0 | 1.0 | 2.9 |
| the whole solver and where pairs touch | 3.4 | 1.4 | 3.8 |

So the solver comes first, not where pairs touch: it is the larger part everywhere, and it is the easier one. It counts with plain numbers in
lists of its own, while finding where two touch reads the shapes, which are objects, and changes the contacts.

## What Velt gives

Enough, without `unsafe`. `Mutex.with`, `Atomic`, `Channel.trySend` and `Backoff` work from an ordinary function, so `step` stays one. Tried with
lanes of numbers behind a `Mutex` each, helpers asleep on a channel, the caller taking part: 1.1 ms of work takes 0.65 ms on two threads
and 0.33 on four (medians of 400), 0.11 ms takes 0.085 and 0.067, and with 0.012 ms it is slower. Waking helpers costs 10 to 25 µs.
Nothing is copied: a lane's lists stay in it.

- An object that nobody else holds is *moved* through a channel. So the lanes need no `Mutex`: whoever takes one has it alone, and gives
  it back. That is how it is built.
- An object in `shared` can be read by all threads without a copy, with the objects in it and their methods: a table of shapes.
- What is missing: a task takes a small block of memory each time it goes to sleep on a channel, and gives it back when it wakes. It is the
  only memory that a shared step takes, one for each helper.
- What to mind: a task that looks at anything of a module holds a lock for the whole program until its next `await`. So helpers are given all
  they need, and a world has its own; they end with it (`[Symbol.dispose]`), and a cloned world makes its own (`clone`).

## Rules

- **The same to the last bit** for any number of threads, and as today. In a group rows are solved in today's order. Two groups never read each
  other's numbers: what stands or is moved by hand belongs to both, and no push changes it.
- **Nobody waits for a busy thread.** The caller takes every lane that no helper has begun; it only waits for those under way.
- **A small world asks no thread.** Below some number of rows (to be measured; by the trial some 50 µs of loops) all is as today.
- **No memory in a step** once it runs steadily, on no thread, but for what Velt takes to let a helper sleep.
- **Which threads:** `velvet-threads` chooses, as for all else: never the one that draws, nor the last. A world stepped on another thread takes
  those that are left. With one or two cores there is no helper.

## Steps 1 and 2, as built

| File | What it is |
|---|---|
| `rows.velt` | the numbers of the loops, and the loops: what they always were |
| `groups.velt` | which bodies hang together |
| `lanes.velt`, `lane.velt` | gives whole groups to lanes, as even as they come; says whether that is worth it |
| `joints.velt` | a lane has `Joints` of its own, which borrow what the step solves of its groups, plant their trees, and say back how hard they pushed |
| `helpers.velt` | tasks on other threads that sleep until a world calls them |

The caller does the largest lane, then all that no helper has begun, and waits for those under way. Who
touched is told in the order of a step on one thread, whoever worked it out.

The solver at a game's pace, a step in 16 ms, heaps of 20; medians in milliseconds:

| Bodies | 1 thread | 2 | 3 | 4 |
|---|---|---|---|---|
| Linux, 4 cores: 100 | 0.27 | not shared | | |
| 200 | 0.54 | 0.50 | 0.44 | |
| 400 | 1.11 | 0.93 | 0.82 | |
| 1,000 | 3.06 | 2.41 | 2.05 | |
| 5,000 | 16.1 | 13.1 | 10.9 | |
| A Mac with 10 cores of two kinds: 1,000 | 1.50 | 1.04 | 0.86 | 0.82 |
| 5,000 | 7.59 | 5.38 | 4.41 | 4.31 |

Eight threads give 0.75 ms in place of 0.82 there: so 4 are asked for at most. One, three or six lanes for each thread are alike there, so slow
cores hold nobody up. Below some 150 bodies in heaps nothing is shared.

Ragdolls of 15 bodies, on the same Linux machine; with 4 threads not measured yet:

| Ragdolls | 1 thread | 2 | 3 |
|---|---|---|---|
| 2 | 0.28 | not shared | |
| 5 | 0.69 | 0.52 | 0.47 |
| 10 | 1.29 | 0.89 | 0.74 |
| 20 | 2.57 | 1.67 | 1.38 |
| 100 | 12.9 | 8.4 | 6.4 |

With every other thread busy no helper comes, and to share a step costs 4 to 6 % for nothing. So after 8 such steps in a row a world shares
none for 600 steps, and then tries once: 1,300 steps of 1,000 bodies beside busy threads take 5,177 ms with `threads: 4`, 5,176 with 1.

What keeps heaps at 1.8 times: a quarter of the solver is still done by the caller alone, before and after the loops. It finds the groups, makes
the rows and writes back what they did (step 3). With that quarter four threads can give 2.2 at most.

`WorldOptions.threads` says how many threads take part at most, 4 without it; 1 is none but the caller. Two helpers of a world that sleep take
1.5 KB. They are made when a step is worth it for the first time.

## Steps

1. **The solver's loops, by groups** (built). Rows, points, pushes and the bodies' speeds go into lanes, whole groups each, as even as they come; `#accelerate`,
   `#warm`, `#solve` and `#move` run there. Gives heaps up to 1.6 with 4 threads.
2. **Joints in lanes** (built), also the exact ones, whose trees never leave a group. Gives ragdolls up to 2.6. This is what people in a game are.
3. **Rows made and written back in the lanes.** Not now: that part is a quarter of the solver in heaps, which would go from 1.8 times to 2.2 at
   most, and under a tenth with ragdolls; and the bodies' numbers it reads would have to be shared.
4. **Where pairs touch:** each lane finds with a `Collide` of its own, from one shared table of shapes; the contacts take what was found in today's
   order, as that decides about waking and events. The only step that helps one large heap.

Not planned: one large group on several threads (it would need the rows in colours, another order, so other bits), and the tree and the boxes,
which are too small a part.
