Not to be merged: tools and small programs for finding what makes an array a possible view and a class a possible proxy (velt #7696, #7708).

- apps/bench/src/zzworld.velt: World.update with 10,000 moving objects in a page of components with a canvas3d. Build in apps/bench with
  `velt build --release --backend cranelift src/zzworld.velt -o <out>`, put libwgpu_native beside it, run `VELVET_GPU=none <out> 300`.
- apps/gallery/src/zzframes.velt: a frame of the gallery at 40 widths.
- callers.py <out>.o <pattern>: who calls a function. `nm <out>.o | grep arrayViewSyncAt_T` lists the arrays that may be views.
- alone.py <worktree> <package folder>: rows of a mutations.txt, each alone (ROWS=<file> for some). locks.py <out>.o '<name>$poll': the
  functions a task reaches that read a constant under Velt's lock.
- velt-print.patch: for a copy of Velt at ffc41e7eea; with TRY_PROXY=1 the check names each written null or undefined that is cast.
- q9a, field1, p_both: the smallest programs of the three findings.
