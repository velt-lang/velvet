# E20: tools to look into a running scene

**Goal:** while a game runs, see what its engine sees: bodies, contacts, joints and their limits, bones. Stop it, go on by
one step, change a number and watch. Anybody's part can show itself in the same way as ours. A game that doesn't look pays
nothing.

**Status:** a proposal. The names are fixed when a task is merged.

## What is there, and what is missing

| There | Missing |
|---|---|
| `velvet/devtools`: `StatsOverlay`, what frames cost, over any game's picture | Nothing shows the world itself |
| `velvet/scene3d/physics`: bodies, shapes, joints, contacts, `raycast`, and calls that change nearly all of them | No public way to go through bodies, joints and contacts, or to ask for a collider's shape and place |
| `velvet/scene3d`: `Camera.ray`, `World.matrix`, skins whose bones are objects | The renderer drops its depth after each picture: nothing drawn later can tell what is behind something |
| `velvet/scene3d/game`: `Loop` with `paused`, `speed`, `redraw`; `Part` | A part says nothing of itself |

## How a game gets them

```ts
import { SceneTools } from "velvet/devtools/scene";

const tools = new SceneTools({ scene, camera, bodies });
const game = new Game({
  physics: (dt) => bodies.step(dt),
  picture: () => {
    renderer.render(scene, camera, target);
    tools.paint(target, win.scale);                 // over the picture, in a pass of its own
    return true;
  },
});
game.use(tools);
tools.steer(game.loop);                             // to stop it, step by step, slower
```

F4 shows and hides them, or `tools.shown = true`. Four lines instead of the one we wanted, each for a reason:

- **`paint`:** a part's `draw` comes before the picture, as it must, and `velvet/scene3d/game` knows no textures.
- **`steer`:** the loop holds the game's parts, so a part that held the loop would close a circle, which is never freed. `steer`
  keeps it weakly (`WeakRef`), so nobody has to know that.
- **Keys** need no line: a `Part` gets `event(e)`, also while the game is paused (#100).

**An entry of its own.** `velvet/devtools/scene` is the file `src/scene.velt` (tried: a path counts from a package's `src`). An
app that only wants its frame figures imports `velvet/devtools`, and compiles neither the 3D engine nor the physics.

## What is seen

| What | How |
|---|---|
| Body | The edges of its shapes; round ones as three circles. Awake green, asleep grey, moved by hand (`kinematic`) blue, fixed white and thin, a trigger dashed. |
| Mesh, height field | Its box; its triangles only near the camera |
| Contact | A cross where it touches and a line along the normal, as long as it pushed |
| Joint | A line from each body's middle to its anchor, and one between the anchors when they are apart |
| `ball` limit | The cone around `a`'s axis, and `b`'s axis as a ray in it |
| `hinge` limit, twist | The arc from `min` to `max`, and a ray where it is now |
| Past its limit | Cone or arc and ray are red, with by how many degrees beside them |
| `slider`, `spring` | Its way with both ends; its length now against the one it wants |
| Bone | A line from the bone it hangs on, and a small cross for its axes |

- **Lines are quads,** as wide as told in pixels: WebGPU's own are always one pixel wide. One buffer, one draw call. Tables
  of numbers are filled anew for each picture, and keep their size: nothing is allocated once it has settled.
- **Where things are drawn** is `between(body, t)`, so that lines lie on the picture and not on the last step.
- **Behind something** they are fainter. That needs the picture's depth, so here the 3D engine does have to change a little:
  see below. Until then all lines are as strong as each other, which for a doll is what one wants anyway.
- **How far:** `reach`, 50 m around the camera. In a city nobody can read more.
- **"Past" starts at one degree** (`tolerance`), as joints give a little under load.

## Stop, step, slow

All by the `Loop` that is there, and nothing in it changes:

- **Stop:** `loop.paused`. Pictures go on when something changed (`loop.redraw()`), so one can look around.
- **One step:** the loop goes on, and the tools pause it again in their `after`. A step that pauses the loop is its last one:
  the `Loop` promises that already.
- **Slow:** `loop.speed`, in quarters.

## The panel

Made of Velvet's own components on a stage of its own, as `StatsOverlay` is. A click on something in the picture chooses it:
`camera.ray`, then `bodies.raycast` for bodies, and the nearest line for joints and bones. It then shows what that is, and
its numbers.

**Changing a number uses the call that a game would use:** `setMass`, `setFriction`, `setLimits`, `setMotor`, `setVelocity`. No
back door, so what works in the panel works in the program, and what the physics refuses it refuses here too: the panel says
why and keeps the old number. Events never arrive in the middle of a step, so a change counts at once. From the first change on
the panel says "changed by hand": this run is no longer what its input alone would give.

## A part shows itself

In `velvet/scene3d/game`, as only a `Part` and its game know what is worth seeing:

```ts
export class Part {
  …
  /** Somebody begins to look at it: say what there is to see. Called once, not for each picture. */
  inspect(by: Inspector): void {}
}

/** Takes what a part shows. It does nothing: the tools bring one that does. */
export class Inspector {
  /** A number, read whenever it is shown. With `set` it can be changed there. */
  number(label: string, get: () => f64, set?: (to: f64) => void): void {}
  flag(label: string, get: () => bool, set?: (to: bool) => void): void {}
  text(label: string, get: () => string): void {}
  /** Lines over the picture: `draw` runs for each one. */
  lines(draw: (into: Lines) => void): void {}
}

export class Lines {
  /** From one place in the world to another. `color`: 0xRRGGBB. */
  line(from: Vec3, to: Vec3, color: i32): void {}
}

class Wind extends Part {
  override inspect(by: Inspector): void {
    by.number("speed", () => this.#speed, (to) => { this.#speed = to; });
    by.lines((into) => into.line(this.#at, this.#at + this.#way * this.#speed, 0x40a0ff));
  }
}

tools.look(wind);                                    // and tools.leave(wind)
```

- **Neither knows the other.** A part's package needs `velvet/scene3d/game` only, and the tools see functions. Labels are for reading:
  nothing is looked up by them.
- **What it costs when nobody looks: nothing.** `inspect` isn't called, so not even a label is built. While somebody looks it
  was called once, and only its functions run. That is why it takes functions and no values: with values each picture would build
  labels and closures anew. Lines are asked for each picture and allocate nothing; numbers, flags and texts are asked for only
  while the panel shows them, four times a second, as a `text` builds a string each time.
- **No circle:** the tools hold a part's functions, and no part holds the tools. Who takes a part out of the game calls
  `tools.leave` for it first.

**How a joint's limits become lines.** Not through `velvet/scene3d/game`, which knows no physics. The tools are ours and know our engine:
one viewer for `velvet/scene3d/physics`, one for the bones of `velvet/scene3d`. Each only reads its world and writes into the same `Lines`
that a foreign part gets. A ragdoll does nothing for it: its joints are in the `bodies` that the tools were given. What it adds
in `inspect` is what only it knows, such as how strong its muscles are.

## Over a 3D view in an app (task 5)

One line inside the view, in the same file as its other 3D tags:

```tsx
import { ViewTools } from "velvet/devtools/view";

<canvas3d world={world} onFrame={(_, passed) => bodies.step(passed)}>
  …
  <ViewTools bodies={bodies} />
</canvas3d>
```

F4 shows and hides it, or the app does: `model={() => state.tools}`, a signal that F4 changes too. `parts` are what it looks at
besides.

**What it needs of the view, and how it gets it.** It asks `useCanvas()`, as `<OrbitControls>` does: that gives `world` and
`camera`. Three things are new in `velvet/canvas3d`, all general, and none knows of tools:

| New | What for | Without anybody who uses it |
|---|---|---|
| `Over`, a class with `paint(target, scale)`; `canvas.addOver(over)`, `dropOver`: it draws after the world, into the same texture. `canvas.again()` has a picture made though the world is as it was | The lines | An empty list is looked at after each picture that is drawn |
| `canvas.speed`, as a `Loop` has it: 1 as a rule, 0 stands, 0.25 is slow; and `canvas.step(seconds)`: goes on by so much at once, then a picture | Stop, step, slow | A number is multiplied |
| `Controls.hears`: which events they want, now also `onPointerDown`, `onPointerMove`, `onPointerUp` | Clicks, and which view the pointer is over | Nothing: without controls the handlers are the app's own |

`speed` counts for `onFrame`, `useFrame`, the clips of models and all that is `Moving`, but not for controls: one can look around
while the game stands. What an app moves by something else (a timer) goes on.

**What it costs an app that doesn't use it: nothing.** `velvet/devtools/view` is an entry of its own, so nothing of it is
compiled; `velvet/canvas3d` doesn't depend on `velvet/devtools`. Mounted and hidden it has its key and hears where the pointer
is: no `addOver`, no buffer, no timer, and no part is asked for anything.

**The panel is a part of the page,** no stage of its own: an absolute `<view>` in the canvas, at its upper right, as high as the
canvas at most. So the page's own focus, keyboard, input method and clipboard work in its fields, and what is pressed on it
stops there and doesn't turn the camera. The same `Sheet` as in a game.

| To mind | How |
|---|---|
| Two views in a window | Each has its tools and its panel. A key is for the one that the pointer was over last; without any, the first. |
| Unmounted while it shows | `onUnmounted` drops the over, the key and the timer, frees the lines' buffer, and sets `speed` back to 1. When the canvas ends first it lets go of its overs. |
| F5 to F8 against the app | Taken only while tools show, before the app hears of them, also while a number is typed (`meter.onKey`, as F3 is). All other keys are the app's; those in a field are the field's. |
| A view that draws only when something changes | Showing, hiding, choosing and changing a number ask for a picture. Beyond that none is asked for: the lines are those of the last picture. The numbers are asked for four times a second while it shows, by a timer of the page; only when one is another is the panel rendered, and the view drawn once. |
| A click | On release, as in a game, and only when it was no drag. The canvas's own handlers hear of it too. |

**Tests:** one line shows and hides it, by key and by signal; no picture in a second when nothing changes; `step` is one call of
`onFrame`; two views, each its keys; unmounted while it shows, nothing left on the graphics card; an app without it doesn't have
it in its program (the names in it are looked at); and no memory taken by an empty list of overs.

## What other packages have to add

Nothing here is changed by this epic; each is a wish to its owner.

| Package | What | Until then |
|---|---|---|
| `velvet/scene3d/physics` | `eachBody`, `eachJoint`, `eachContact` with a function, so that nothing is allocated; `shape(collider)`, `place(collider, t)`; `joint(j)`, a struct with its kind, bodies, both frames and all limits, the new twist too; readers for what can only be set today: friction, restitution, damping, gravity scale, layers | One file of the tools reads the physics' tables, which can be reached but are its own; it writes nothing there, and a test fails plainly when they change. It goes when these are there. |
| `velvet/scene3d` | `RendererOptions.keepDepth`, and `renderer.depth`, the depth of the last picture. Off it costs nothing; on, the depth is kept for the pass after it. | Lines are never fainter |
| `velvet/scene3d/game` | `inspect`, `Inspector`, `Lines`; task 1 brings them | |

## Tasks

| Task | What | Test |
|---|---|---|
| 1 Lines | `inspect`, `Inspector`, `Lines` in `velvet/scene3d/game`. `SceneTools` with bodies, joints and their limits, bones; on, off, `paint`. | Pictures: a hinge and a ball joint inside and past their limits, a body asleep and awake, a skeleton in a clip. A foreign part's lines. Nothing allocated in a picture once settled. Off: no buffer, no pass, no call into the world. |
| 2 Contacts and depth (needs `keepDepth`) | Contacts; fainter behind something; `reach` | A picture of a line that goes behind a box |
| 3 Time | Stop, one step, slow, with keys | One step is one step at any rate of pictures; a picture still follows while it stands |
| 4 Panel | Choosing by a click, numbers, changing them, those of foreign parts | Each number goes through the public call; a refused one changes nothing |
| 5 In an app | `<ViewTools>` in a `<canvas3d>`: see above | The showcase has it |

Task 1 comes before task 5 of E19: who builds ragdolls needs to see joints past their limits.

**"Off costs nothing" is measured, not assumed:** a bench steps and draws the same world with and without the tools in the game,
best and median, and `heapcount` counts what they allocate. Budget when on: 500 bodies and 20 dolls in 1 ms a picture (release,
quiet Mac).

## Left out for now, and why

- **Saving what was changed.** The program is the truth. The panel shows the number to type in there.
- **Building scenes with the mouse.** That is an editor, another thing with another owner's decision.
- **Going back in time.** The same input gives the same game, so a recording of the input would do it. Worth an epic of its own
  once saving a game exists.
- **Views of the picture itself** (normals, overdraw, shadow maps): they belong into `velvet/scene3d`'s shaders.
- **From another machine.** Nothing here prevents it: a panel in another process would use the same functions.
- **Two who listen to `meter`.** It has one listener, and a second takes the first one's place: an app that measures itself
  (`apps/motion` shows its own figures) and the tools can't both hear the pictures. Wanted, not built: a list of listeners, with the
  cost of none while nobody listens kept as it is.

## Open question

`Part` is also the name of what a frame's time is split into (`velvet/native`, exported by `velvet/devtools`). The new entry doesn't
export it, so nobody gets both from one import; renaming the older one would be cleaner.
