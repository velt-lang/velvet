# M0: what the spikes showed

Measured 2026-12-22 on an Apple M4 with a 60 Hz display, Velt main at `3187572aa8`. The machine was busy
with other work (load 45 to 118), so times are upper bounds, and those of one table compare only roughly.

## S1 Window: go

- One AppKit loop hosts everything: timers, async handlers, work from other threads, nested loops.
- `velt dev` works inside it. An edited handler is swapped in while the app runs, state kept (1.4 to 2 s,
  busy machine). An edited text in a component's setup is swapped but not shown, because setup runs once;
  one such edit restarted the app instead. E11 mounts changed components again.
- Found and fixed: a wake that came during a turn was lost, so the app could hang on closing, and a size
  set by a handler waited for the next unrelated event.
- Not tried: dragging the window's edge by hand, a real input method (E1).

## S2 GPU: go with wgpu

10,000 rectangles (`docs/spikes/s2`), two frames in flight:

| | wgpu | Metal directly |
|---|---|---|
| CPU to fill, encode, submit (median) | 0.58 to 0.65 ms | 0.20 ms |
| Tick to screen | 49.5 ms | 49.5 and 66.1 ms |

- 0.4 ms a frame buys one shader language for three systems. Both miss the goal of two frames (33 ms), so
  the time is lost in our pacing, not in wgpu: E2 task 3.
- A new size set from code is laid out and drawn in 17 ms (median of 120), one display frame.

## S3 TSX: go

`apps/bench`, release with LLVM:

| | 1,000 rows, 4,003 elements | 5,000 rows, 20,003 elements |
|---|---|---|
| Mount | 5.0 ms | 25 ms |
| One signal changes one text | 0.004 ms | 0.007 ms |
| Layout and paint of everything after it | 2.0 ms | 12.9 ms |
| Drop | 2.0 ms | 15.5 ms |

- 1,000 rows mounted, halved and dropped five times leave no element and no reactive node.
- The runtime's shape stands. Union types can't tell functions apart, so all functions in JSX share one type.
- Layout and paint do everything again on each change: E5 task 4 makes them follow the change.

## S4 Build time: go, with a rule

Generated components of about 25 lines (`docs/spikes/s4/gen.py`), seconds, with CPU seconds in brackets:

| Lines | Debug | Release, Cranelift | Release, LLVM |
|---|---|---|---|
| `hello` | about 2 | | 4.6 (17) |
| 1,040 | | | 8.3 (36) |
| about 2,000 | 4.2 (4.6) | 4.1 (7) | 14.4 (59) |
| 4,136 | 3.2 (4.3), mostly cached | 4.4 (8) | 13.2 (74) |
| 10,088, all 400 in one function | 10.2 | | stopped after 7 minutes |

- LLVM time grows with the code, not faster, as long as no function uses hundreds of components.
- `--release --backend cranelift` builds as fast as debug and runs about half as fast as LLVM. Rule: debug
  for work, Cranelift for speed checks, LLVM for shipping.

## The whole

`apps/hello`: a TSX counter with buttons, a clock, a list, shadows, Latin, Japanese, Arabic and emoji. Its
test opens the real window, presses, waits for the clock, resizes and closes it. Idle but for the clock:
0.02 CPU s in 5 s. Debug build in memory: 97 MB. From opening the window to the first layout: 118 to 370 ms run
alone (goal 200), up to 950 ms with three started at once.
