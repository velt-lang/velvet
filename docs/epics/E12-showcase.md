# E12: showcase

**Folder:** `apps/showcase`. **Goal:** the first thing anyone sees of the framework: it must look like a finished
product of a good design team, and prove the speed while it is used. Made only with public packages, written
the SignalX way. **Done when:** every part below works by mouse and by keyboard and none misses a frame.

| Part | What it shows | Needs |
|---|---|---|
| Shell | Side bar, tabs, command palette, light and dark theme switched with a glide, a meter with real frame times | E7 1, 2, 5, 7 |
| Gallery | Every component of the kit, its states, and the TSX that makes it | E9 |
| Motion | Springs beside curves, a list that reorders, a card that grows into a page, dialogs and menus coming and going, a number that rolls; each with its TSX, a slider for its spring, and slow motion | E7 8, E9 |
| Studio | `<canvas3d>` with a lit model beside a tree, sliders and colour pickers that change it live | E8 1 to 6, 10 |
| Board | 5,000 cards on an endless canvas: zoom, pan, drag | E7 3, 8 |
| Trading | Charts and a table with 1,000 changes a second | E7 6 |
| Text | A long document in several languages, with selection and editing | E4, E9 |
| Game | A window on `apps/game` | E17 |

Tests drive it from inside, as `apps/hello`'s do, and take pictures of each part. A design rule for all: one type
scale, one spacing scale, theme roles only, motion under 200 ms, nothing decorative that says nothing.
