# Later waves

Briefs with task lists are written when a wave starts, from what the wave before taught.

- **E7 Core:** `E7-core.md`. **E12 Showcase:** `E12-showcase.md`.
- **E8 3D:** `E8-3d.md`. **E17 Games:** `E17-games.md`.
- **E9 Kit:** one agent per group: buttons and forms; text input and editor; menus and dialogs; tabs,
  docking and splits; tables and trees; charts. *Done when each has keyboard use, a role, goldens and a gallery page.*
- **E10 Accessibility:** roles and actions, and an adapter of our own on each system (E10-accessibility.md). *Done when the showcase can be used with VoiceOver.*
- **E11 Dev tools:** a changed component mounts again with its signals kept (hot swap works today, but setup
  doesn't run again), inspector, frame profiler, project template. *Done when an edit shows without losing state.*
- **E13 Windows, E14 Linux:** wait for a git remote and machines.
- **E15 Packaging:** `.app` with the GPU library inside, signing; later MSI and AppImage.
- **E16 Media:** image decoding, SVG, video as a texture.
- **E19 Engine:** `E19-engine.md`: parts that plug in, poses with layers, ragdolls, people.
- **E18 Effects and simulation:** packages of their own, so that only who uses one pays for it. In this order, as each
  stands on the one before: materials in WGSL and compute (E8, task 8); particles on the GPU (rain, smoke, sparks, with
  soft edges, hitting the ground); cloth (cloaks, flags, awnings) that meets the shapes of velvet-physics; hair as
  strands, moved like cloth and drawn with smooth edges; soft bodies and fluids last (smoke, water, liquid: `E18-fluids.md`). *Done when each has a scene in the
  neon city or a page in the showcase, a budget that is measured, and the same picture at 30 and at 120 a second.*
