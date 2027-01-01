# E43. The tide gate

A plan for `apps/castle`. At dusk a causeway climbs out of the salt marsh to a gate between two
unequal towers. A stair winds up the outside of the taller one to a beacon. Through the gate
you see a second flight of steps, picked out in amber against the blue of the far bank.
Knock a hole low in the tower and watch the light come through before the stair gives way.

Generate exactly **10,000 loose stones** by courses, with staggered joints, returns at the
corners, corbelled openings and broad feet. Record the count per part and reject intersections.
The rock below is fixed. Every stone is a dynamic box with mass from its volume. No glue,
invisible supports or change of body type on impact. The physics owns the result. A small
bevel, chips and colour come from the stone's number. No model or texture to download.

Drag to look, tap or click to fire a steel ball at the point under the finger or pointer.
Keep a sight, slow motion, rebuild, and Auto, High and Low within reach. Rebuild lays the
same stones in the same order and clears the debris. Slow motion changes how often we step.
It never changes the length of a step. Count the stones that are awake beside the frame time.

One Velt source for a browser on Mac, iPad, Windows and Android and a window on Mac, Windows
and Linux. Keep the layout, simulation, recorded input and lighting functions common. The
page supplies the canvas and input. Only the small download trial uses HTML controls.

## How others do it

* [Simulation islands](https://box2d.org/posts/2023/10/simulation-islands/) explain why a pile
  sleeps and wakes together. [Colouring constraints](https://box2d.org/posts/2024/08/simd-matters/)
  lets several contacts run together if they write to different bodies. [Determinism](https://box2d.org/posts/2024/08/determinism/)
  shows why even a thread-safe queue can give a different fall. Preserve a fixed contact
  order when collecting work. Try colours only if one awake group dominates.
* [Ize, Wald and Parker](https://www.sci.utah.edu/~thiago/papers/async_bvh_build.pdf)
  explain why updating the bounds of a tree gets less effective as objects move apart.
  Measure visits during the collapse before deciding when to rebuild. At the leaves
  use an [oriented box test](https://jcgt.org/published/0007/03/04/).
* [Resampling lights](https://research.nvidia.com/labs/rtr/publication/bitterli2020spatiotemporal/)
  separates choosing a promising light from the expensive test of whether it shines here.
  Start with two independent choices and known probabilities. From [variance-guided filtering](https://research.nvidia.com/labs/rtr/publication/schied2017spatiotemporal/)
  take a history of light and its variation, then smooth the noisy places along a surface.
* [Visual simulation of smoke](https://graphics.stanford.edu/papers/smoke/) shows what a coarse
  grid loses to dissipation. [Volumetric fog](https://www.advances.realtimerendering.com/s2014/wronski/bwronski_volumetric_fog_siggraph2014.pdf)
  separates lighting a volume from adding up light along the view. Carry dust in world space
  so that it stays in the breach as the eye moves.

## What we can start with

These are earlier measurements and budgets. None measures this castle.

| Part | Evidence and consequence |
|---|---|
| [E19](E19-threads.md), `velvet/scene3d/physics` | One awake heap on one thread, median step at 5,000 bodies **35.80 ms**, including contacts 13.97 and solver 20.37. At 20,000 it was 165.4 ms. One group held 95–99% of the work. The separate heaps of 20 that went from 7.59 to 4.31 ms on four threads at 5,000 bodies on a Mac are a poor predictor here. |
| [E8](E8-3d.md), `velvet/scene3d` | Share one mesh per shape and one material, change only moved rows. The street with 286 lamps at 2880 × 1800, four samples on M4 took 7.32 ms for the world pass and 1.41 ms on the processor. Its lists of nearby lamps are useful. It didn't trace these rays. |
| [E29](E29-smoothing.md) | The valley's mix on M4 at 2560 × 1440 took about 2.3 ms. Try the ordinary instance list with movement, one sample and `overTime`. Account for the light filter separately and check the two together for trails. |
| [Particles](E8-3d.md) and [E18](E18-fluids.md) | `velvet/scene3d/particles` steps and draws sparks on the card. Its `Air` takes four moving balls. E18's 256² smoke grid under 0.5 ms is an aim for a flat field. A lit volume needs its own measurement. |
| [E33](E33-web.md) | The city went from 2.4 to 2.0 MB gzip for the module. Its start took 3–9 s. The liquid trial sped up about threefold with four workers in Chromium. Grains have different dependencies from stones. Check worker startup and actual participation on each browser. |

## Three decisions before the full scene

Each trial below stops after a day with a result or the smallest obstacle. Use a generated
wall and tower, a fixed shot and a recorded series of box poses so the light and download
trials can proceed even if the wall falls slowly. A replay is labelled as such.

### A. Will a wall stand, and what wakes at the first hit?

We may need **four to five times the throughput** to reach 16.67 ms a step with
10,000 awake stones, by sharing contacts, solving colours on four lanes and trying
`f32x4` in the solver. That is a rough extrapolation from 35.80 ms at 5,000.
Even perfect sharing on four lanes would leave little time to draw.

Start with a connected 10,000-box fixture. Check the contact graph after settling. Count
how many bodies belong to its largest component, ignoring the fixed ground. Keep a second
layout of separate stacks with the same count as the control. Start awake under gravity.
Use 60 steps/s and the usual four substeps, continuous collision for the ball. Record
construction and time to sleep separately. Do not start the timer with a frozen wall.

1. Leave it alone for one simulated minute. Record awake count, deepest overlap and the
   largest displacement and turn of any stone in the last 30 s. Require no fallen stone,
   sleep and no change of pose after sleep. Repeat with sleep disabled to expose creep,
   tracking the top course against its settled position. Report drift in mm and degrees.
2. From the same start, fire through the foot of the tower on a fixed tick. Measure idle,
   first contact, the next 120 steps, and the return to rest separately. Record the first
   and worst step and the median and 95th percentile of each run of steps. Include any
   backlog against **16.67 ms**. Count newly awake stones, contacts and the largest group's
   share. Time pairs, contacts including waking, solver and sleep as in
   [parts.velt](../../packages/physics/bench/parts.velt). Check the tower actually falls.
3. Repeat natively and in WebAssembly at 1, 2, 4 and 8 participating threads including
   the caller. Report requested, available and actually working counts separately.
   The default is four. `helperThreads` reserves threads and `lanes` counts parts, so eight
   requested is no evidence of eight at work. Mark unavailable rows and use a suitable
   host for them. Compare the bits of positions, rotations, speeds, spins, sleep and ordered
   events each tick against one thread on the same target. Repeat with varied worker
   completion order. Locate the first differing tick and stone. Compare native with wasm
   separately so a difference there cannot hide a thread-order fault.

The likely cliff is the first wake. [Contacts.wake](../../packages/physics/src/contacts.velt)
walks touching dynamic neighbours. [Rest](../../packages/physics/src/rest.velt) waits until
the whole group has been quiet for half a second. One rocking stone can keep the whole wall
awake. [Lanes.split](../../packages/physics/src/lanes.velt) declines to split when less
than an eighth of the work is outside the largest group. More workers alone cannot fix that.

If contacts dominate, try parallel box-pair tests with results written by pair number and
waking still in order. If the solver dominates, try a fixed greedy colouring of contact
patches in stable pair order. Give a colour only disjoint dynamic bodies, with a barrier
between colours for each pass. Use the same colours on **one** thread too. This changes
the old order, so keep it experimental and compare stability, energy, cost and sleep with
the ordinary solver. Never quietly change the order for other games. Give each experiment
one day and keep only a measured win. A faster fall that changes with thread count fails.

Try two further controls separately. First, wake only the stones that take a significant
push. Test the accumulated change in speed against a threshold, and wake dependants on
loss of support even with no blow. Compare with full waking. A glancing shot should
leave the far wall asleep. Repeated small taps must still add up, removing a course
must drop everything unsupported, and the wall must neither creep nor float.
Second, try four independent constraints at once with `f32x4`. Compare with scalar
`f32` for exact replay across lane counts and with the current precision for stability
and penetration. Charge gathering, scattering and partially filled groups to the trial.

As soon as a ball knocks the wall down in a browser, share a playable link, even if
it runs slowly. Show the real stone count on the page even for the first smaller wall.

### B. Can two rays per lighting texel show a moving breach?

Use the browser's WebGPU compute path. Run the same Velt `@gpu` maths on the processor
for small cases. Begin at 960 × 540 lighting texels for a 1920 × 1080 picture, at most
1,036,800 shadow rays. Rasterise visible stone numbers, depth and normals. Keep **93**
torch positions attached to numbered stones. Each texel samples two local lamps, weighted
by their unshadowed contribution, allowing every contributing lamp a chance. Divide each
visible contribution by its selection probability and average. Compare with all lamps
on small patches. Record candidates, actual rays and the cost of making the lists.

Build a flat bounding volume hierarchy over 10,000 boxes. Update leaves from the **drawn**
poses, then parents from the bottom up, one level per dispatch. Trace only the segment to
the chosen flame, stopping at the first blocker. Transform into the stone's axes at a leaf.
Check parallel rays, rays starting inside, grazing edges, and a blocker behind the lamp
against an independent exhaustive test. Compare hit masks at rest and during collapse.
Record upload, refit, traversal, total frame time and nodes visited per ray. Compare a
fresh tree on the worst frame. Include the cost of rebuilding it. Use card timestamps
where available, otherwise time completed batches with and without the pass.

The test picture has a narrow slit and a torch behind it. Knock out its edge. Measure how
soon the light reaches the floor and how long a closed slit stays bright. Reproject light
by stone identity and pose, reject wrong depth or normal, and shorten history where a
lamp or occluder moved even when the floor did not. Filter along the surface before
upsampling. Save the raw, filtered and all-lamps crops and compare flicker, leaks and lag.

### C. How much does a player actually fetch?

Build the same playable wall, view, shot and controls twice. Publish **two complete totals**
for a cold visit, each with a breakdown by module, host and workers, shaders, HTML, fonts
and other files. Include all requests through the first shot and report any later fetches.
Give raw and gzip bytes per file with identical settings, sum the compressed files once,
then verify transferred bytes with the cache empty. Repeat for the finished scene.

| Page | What it includes |
|---|---|
| Usual | The window in a canvas, input, text and kit controls, physics and drawing. |
| Small | HTML buttons and canvas, the same physics and a direct `velvet/gpu` drawing path. Include the host bindings and all code needed to draw. |

Use the direct drawing path in both trials to isolate the price of the window and controls.
If the finished app uses more of scene3d, account for it in the final totals.
Report both totals together. Use the small page for comparisons with small demos and
the usual one to answer what a Velvet app downloads.

**Can the page start the workers itself?** The numerical loop can be separated. The present
`World` cannot be exported that way unchanged. [Lane.tryRun](../../packages/physics/src/lane.velt)
can run rows synchronously and the no-joints path goes straight to `Rows.run`. But a lane
owns objects and lists. [Helpers](../../packages/physics/src/helpers.velt) moves it through
channels, starts tasks with `spawn`, awaits calls and uses backoff. [Thread selection](../../packages/threads/src/lib.velt)
asks the task runtime about workers. Setting `threads: 1` avoids launching helpers at run
time. Only a link and size check can tell whether it drops their code.

**Choose page-started workers without Velt tasks for the small path.** Calling the
program's own exports in a browser needs a coming Velt. Keep the existing solver as
the reference. Start with one synchronous box job, check its bits and measure it before
moving more of the loop. The numerical part uses plain typed arrays, numbers and structs.
No `any`, strings, formatted errors or virtual calls. Return numeric fault and stone
numbers. The host supplies the words. Keep solver precision. Share the numerical functions
with the native app so there is only one set of contact rules.

1. The page starts a lead worker and helpers with one shared WebAssembly memory. Give
   each its own stack and scratch range. Initialise the world once. Only the lead calls
   `rebuild(seed)`, `throw(…)` and `step()`. The latter prepares a tick and returns control
   to the host. It cannot run a blocking solver around a call to a helper.
2. The lead publishes a phase number, disjoint ranges and a new generation. Workers call
   `work(phase, lane)` once and return. **Every lane can finish by itself.** Only between
   phases do the workers wait and signal in JavaScript, with `Atomics.wait` and
   `Atomics.notify` on shared counters. The page's UI thread never waits. Check the
   generation on waking. The last completion lets the lead advance. No task, channel
   or wait inside Velt. Keep a one-lane run of exactly the same phases.
3. For example, test pairs in parallel, collect them on the lead in pair order, then
   solve and publish poses. An export alone cannot divide a single heap. If A needs
   colours, each colour of each pass is a separate phase. Count the cost of those
   barriers. If serial work wins, keep it serial.

Publish one `f32` **drawing array** in stone order, eight numbers per stone (centre,
quaternion and a flag), 320,000 bytes. Keep sizes by stone number. The solver retains
its own state. The drawing worker must finish reading before the next write. The page
sends input, size and clock messages and receives readiness, frame counts and errors.
The isolated physics trial needs shared memory and the exported calls. Worker startup,
signalling and timing belong to the host. Inspect what else the module imports.
The real page also needs WebGPU device and surface, uploads, pipelines, dispatch and
drawing, including any async setup. Count them. Keep one-worker operation without
[cross-origin isolation](https://developer.mozilla.org/en-US/docs/Web/API/Window/crossOriginIsolated)
and label it in the result. Test with and without the isolation headers. If the single
worker needs a separate binary, count what each visitor downloads.

To find where the bytes go, measure the empty host, a box step, the direct worker
trial, then GPU and controls. Compare with the existing task path separately. Check the linked imports
and retained functions for allocation, errors, joints, unused shapes, async loading and
scheduling. These differences explain the totals. A stripped kernel is never a page size.

## What the player sees, in order

1. **A link to the standing gate.** Plain light, one steel ball, a real collapse and
   rebuild in a browser. Show the same shot in a window. Include the count, slow motion
   and a clear message if the browser lacks a suitable device.
2. **The breach at dusk.** The stair and beacon, the 93 torches and their moving shadows.
   Show the slit test and a moving camera beside the full picture. Give a fallen torch
   its stone's motion. Use the same interpolated pose for stone, light and occlusion.
3. **Dust in the shaft of light.** Impacts feed density and velocity into a small bounded
   3D grid around the breach. Advect both, solve pressure, let dust settle and fade.
   Integrate scattered torchlight and transmittance up to the nearest surface. Check
   darkness behind a wall, decay after the last blow and an empty volume after rebuild.
   Time simulation and lighting apart. Dust never pushes stones.
4. **Fire and the shore.** Add sparks, moving flames, grass, bloom and temporal smoothing.
   Clear both histories on rebuild. Keep Auto aiming at 60 pictures/s through lighting
   resolution and effects, with High and Low fixed for comparison. If physics alone
   misses the budget, show it. Quality never removes stones or skips simulation ticks.

## The proof

One script feeds the same tick-stamped input to each build and records the seed, revision,
device, browser, display and internal sizes, settings, threads and stone count. On each
machine alternate runs of the two pages, then the native build where available. Start
cold five times. Report best and median navigation to the first presented castle and
first accepted shot, checking the picture and input response. Separate download, startup
and settling. For a window start at launch. Report the first visible frame by capture
where possible and label a submission time separately where presentation cannot be seen.

Play a minute at fixed settings, then Auto. Give step and picture times by phase, actual
presented frames per second, frames over 33 ms, longest frame, peak memory and simulated
seconds per real second. Record heat and repeat after cooling if clocks fall. Keep the
same view, shots and resolution for each comparison on the same device. Require the Mac
and iPad results on real hardware. A desktop browser answering to touch cannot stand in
for the tablet. Keep a film of the fall, a still before and after, and the first differing
tick if any. Break the checks deliberately with a missing stone, a skipped step, a stale
box bound and a missing download entry.
