# The tide gate · trial A

A fixture for measuring a wall, before building the playable scene. In this folder, after
selecting the repository's toolchain and installing the packages, the short native run is

```sh
velt run --release --backend cranelift bench/wall.velt shot wall 10 1
```

The arguments are the run, layout (`wall` or `stacks`), thousands of stones (1 through 10)
and requested participants (1, 2, 4 or 8, including the caller). Compare both layouts at
the same count. Use a fresh process for each timing. Only the time in `World.step` counts.

| Run | What it does |
|---|---|
| `shot` | Let gravity act for 120 ticks, fire and take 132 more ticks. Separate the tick of the first ball contact from the 120 ticks after it. |
| `full` | Same shot, then keep stepping until everything sleeps, ball included, up to 16 seconds after firing. |
| `minute` | One minute without a shot. Check sleep and every pose after sleep. |
| `awake` | Same minute with sleeping disabled. Both minute runs report maximum drift from the pose at 30 seconds. |
| `replay` | Run the shot against one thread in lockstep. Compare poses, speeds, spins, sleep and ordered events on every tick at full precision. |
| `record` | Give an output path as a fifth argument. Save the poses for the lighting trial. |

A zero sleep or rest tick means sleep was never observed in that interval.
`awake` includes the ball once fired. The largest group counts stones joined by contacts,
including sleeping ones. Compare it with the requested stone count before firing.
Contact points and maximum overlap are snapshots at the named ticks. The shared floor
and the ball never join two groups in that count. `dropped` counts stones a course or
more below their starting height at that tick.

`runtime_workers` counts workers in the runtime. `lanes` is the number of pieces the
solver made, zero when the caller did it alone. A split need not have kept all the
workers busy. Run replay and recording separately from timings.

From the repository root, the one-thread baseline in a headless browser uses the same
`shot wall 10 1` trial. It measures physics alone and draws nothing.

```sh
LIMIT=600 scripts/web-test.sh apps/castle/bench/browser.velt
```

## The whole castle

All 10,000 stones of [castle-layout](../castle-layout), and one steel ball once they sleep: at a `wall`, at the tall tower's `foot`, from the
sky onto the middle of that tower (`slant`) or down on the short one (`roof`). `stand` throws none. It says by part how many stones fell, and
how far the furthest is from its place.

```sh
velt run --release --backend cranelift bench/whole.velt foot 8 1
velt run --release --backend cranelift bench/whole.velt slant 6 1 target/slant.bin
```

Beside a recording lies `slant.bin.ball.txt`: a line for each frame with the middle of the ball, which is 3 m across in `slant` and 2.5 m else.

It asks for eight small steps: with the four that are usual its towers of 30 and 42 courses tremble and never sleep.

## Recording


From this folder, with an existing output directory, for example

```sh
velt run --release --backend cranelift bench/wall.velt record wall 10 1 target/fall.bin
```

Keep the revision, command and SHA-256 beside the result, outside the source tree.
All words in the file are little endian, without padding.

| Order | Words |
|---|---|
| Header | Four u32 values giving version (1), stone count, frame count (133) and ticks/s (60), then three f32 values for the full width, height and depth in metres. Zero for the whole castle, whose stones differ: `castle-layout` has their sizes. |
| Each frame | u32 tick starting at zero just before the shot. Then one record per stone. |
| Each stone | u32 number starting at zero in order, then seven f32 values giving centre x y z and rotation x y z w from stone to world. Y points up. |

The first tick begins at byte 28. A frame takes `4 + 32 * stones` bytes. The floor and
ball have no records. Live drawing can replace the number with an awake flag and put it
between centre and rotation. File precision is for pictures only.
