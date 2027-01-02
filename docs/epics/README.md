# Epics

How the work is split. Contracts: `docs/contracts/README.md`. Rules for agents: `CLAUDE.md`.

| # | Epic | Folder | Needs | Wave |
|---|---|---|---|---|
| E1 | Platform macOS | `packages/platform` | M0 | 1 |
| E2 | GPU API | `packages/gpu` | M0 | 1 |
| E3 | 2D renderer | `packages/scene` | M0 | 1 |
| E4 | Text | `packages/text` | M0 | 1 |
| E5 | Layout | `packages/layout` | M0 | 1 |
| E6 | Reactive and JSX | `packages/reactive`, core's `jsx-runtime`, `component` | M0 | 1 |
| E7 | Core | `packages/native` (the rest) | E5, E6 | 2 |
| E8 | 3D | `packages/3d` | E2, E6 | 2 |
| E12 | Showcase app | `apps/showcase` | E3 | 2 |
| E16 | Media | `packages/media` | E2, E3 | 2 |
| E17 | Games | `packages/game`, `apps/game` | E1, E8 | 2 |
| E19 | Engine | `packages/game`, `packages/physics`, `packages/3d` | E17 | 3 |
| E9 | Component kit | `packages/kit` | E4, E7 | 3 |
| E10 | Accessibility | `packages/a11y`, platform's `heard` files on each system | E7 | 3 |
| E11 | Dev tools | `packages/devtools` | E6, E7 | 3 |
| E13 | Windows | `native/win` folders | E3, a Windows machine | 4 |
| E14 | Linux | `native/linux` folders, `parked/linux` | E3, a Linux machine | 4 |
| E15 | Packaging | `scripts/package`, `apps/*/app.txt` | E12 | 4 |
| E15 | [Packages that extend Velvet](E15-packages-by-others.md) (a plan) | `packages/core`, `packages/native`, `packages/web`, `packages/files` | E15, E16, the framework | later |
| E15 | [The day of publishing](E15-publish-day.md) | `scripts/publish-rehearsal.sh`, `scripts/publish` | Velt 0.7.0 | with 0.7.0 |
| E20 | Tools to look into a running scene | `packages/devtools` | E8, E17, E19's `Part` | 4 |
| E24 | iPhone, iPad and Android, side by side (a plan) | `native/ios` and `native/android` folders | steps 0 and 1: E1; then Velt's targets for them | later |
| E25 | Code editor | `packages/code`, `packages/textmate`, `packages/lsp`, `apps/code` | E7, E9 | 4 |
| E26 | Levels as data files (a plan) | `packages/levels` | E17, E19 | later |
| E27 | Fine models: millions of triangles at the cost of the picture's pixels | `packages/fine`, `packages/3d` | E8 | 4 |
| E29 | Graphics settings for every game: levels, the picture's size by itself, smoothing over time (a plan) | `packages/3d` | E8, E17 | 4 |
| E33 | Browser platform (a plan) | `packages/gpu`, `packages/platform`, `apps/*` | E2, E3, E7 | later |
| E34 | Looks: what keeps the valley from looking like a modern game, and five steps (a plan) | `packages/plants`, `packages/3d`, `packages/water`, `apps/valley` | E28, E29 | later |
| [E35](E35-disc-golf.md) | Disc golf in the valley (a plan) | `apps/golf`, `apps/valley` | E17, E26, E28 | later |
| [E38](E38-router.md) | Pages by their address: routes, layouts, links (types and a plan) | `packages/router` | E7 | 4 |
| [E39](E39-server-functions.md) | Functions of a server, called with their types from a page, a window or a phone; who is signed in | `packages/rpc`, `packages/session` | the framework's core | later |
| [E40](E40-one-signal.md) | One class Signal, and one Computed, for a window, a page and a server (a plan) | `packages/reactive` | the framework's core | 4 |
| [E41](E41-one-form.md) | One form of velvet/reactive: the old names as thin functions over the framework's (a plan) | `packages/reactive` | E40 | 4 |
| [E42](E42-screens.md) | Screens: how one page follows another, the swipe that leads back, a bar, tabs, a list beside its detail (a plan) | `packages/native-router`, `packages/native`, `packages/kit` | E38, E9 | 4 |
| [E43](E43-castle.md) | The tide gate, a torchlit castle of 10,000 loose stones | `apps/castle`, `apps/castle-fall`, `apps/castle-layout` | E19, E33 | 4 |
| [E44](E44-several-windows.md) | Several windows of one app, opened by the address of a page; on a phone and in a browser it goes there (a plan) | `packages/native`, `packages/platform` | E38 | later |

The goal (2026-12-22): the best GUI framework for Velt, for UIs and 3D games, with best-class
performance; waves follow each other without a stop until there are powerful demos of both.

Milestones: **M1** (wave 1) real text, layout and input in one window. **M2** (wave 2) the showcase with a
live 3D view beside normal UI, and a playable 3D game. **M3** (wave 3) the full kit, inspector, VoiceOver. **M4** (wave 4) Windows,
Linux, installable builds.

## A task's life

1. The integrator makes the worktree: `scripts/worktree.sh <task>` (from `main`).
2. The agent gets the epic's brief and one task of it. It writes the test first, sees it fail, then builds.
3. Done means: `scripts/check.sh` passes, the new mutations are in the package's `mutations.txt` and noticed,
   new goldens were looked at, the diff touches the epic's folder only.
4. Another agent reviews the diff without having seen the reasoning. The author fixes what is right.
5. The integrator merges one task at a time, runs `scripts/check.sh --full`, and removes the worktree.

Tasks of one epic marked with the same letter touch the same files: do them one after another.
