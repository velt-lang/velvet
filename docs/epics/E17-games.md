# E17: games

**Folders:** `packages/game`, `packages/sound`, `packages/physics`, `apps/game`; for input from the OS, `packages/platform` (E1 is merged, so
it is this epic's while task 2 runs). **Goal:** what a 3D game needs beyond drawing, usable with or without
TSX. **Done when:** a small, good-looking 3D game is playable with keyboard, mouse and gamepad, with sound and
a TSX menu and score over it, at the display's rate.

| Task | What | Test |
|---|---|---|
| 1 (a) Loop | Steps of a fixed length with drawing in between, pause, slow machines never spiral. | A clock of the test's own |
| 2 (a) Input | Keys held, pressed, let go; mouse movement with the pointer locked; gamepads. Actions with names, mapped to any of them. | Events sent for tests |
| 3 (b) Collisions, physics (`packages/physics`) | Boxes, spheres, capsules, meshes that stand still; broad phase; a character that walks slopes and steps; stiff bodies that stack. | Energy and overlap bounds; the same steps give the same result |
| 4 (c) Sound | Mixing many sounds, loops, volume, place in 3D, streaming music. Package `packages/sound`, OS part in its `native/mac`. | Mixed samples compared, nothing played in tests |
| 5 (d) The game | `apps/game`, made only with public packages; models and sounds made by our own code. | Plays itself for a minute: no leak, no missed frame |

What the game finds missing or awkward in the packages is reported, not worked round.

Steering by fingers, for a touch screen, is planned in [E17-fingers.md](E17-fingers.md).
