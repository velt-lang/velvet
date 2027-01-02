# E17: a game steered by fingers (a plan)

Part of [E17](E17-games.md). **Folders:** `packages/game`, `apps/game`. **Goal:** Lamplight is played on a touch screen with the same input
map that it is played with by keys, mouse and gamepad, and so is every other game: fingers are more sources of an action, beside `stick("left")`
and `mouseMove`. **Done when:** Lamplight is played from its first step to its last light by fingers alone, in a browser and as an app on a
tablet and a phone, and nothing in `apps/game` asks what it runs on.

## What is there

`Input` (`velvet/scene3d/game`) makes actions with names of a window's events. A `Binding` is plain data; `keys`, `dpad` and `stick` give a
direction, `mouseMove` a way to go in this step, the others are pressed or not. The platform already tells of each finger (`touch`: its number,
"begin", "move", "end" or "cancel", its place in points), of the window's size (`resize`) and of what covers its edges (`covered`). `Input`
reads none of the three today, and Lamplight has no picture over the game but its tools.

## How others do it

Read in their documentation; none of their code was looked at.

- **Unity** (Input System) has an on-screen button and an on-screen stick that write into a control of a made-up device, say a gamepad's left
  stick, so the game's actions need not know of them. The stick goes within a range around where the pointer came down. It names a fault of that
  way itself: the made-up gamepad and the finger take turns as "the device in use", and the movement trembles, unless the stick is set apart.
  It draws nothing by itself. ([On-screen controls](https://docs.unity3d.com/Packages/com.unity.inputsystem@1.11/manual/OnScreen.html))
- **Godot** has a button for touch screens that is made for games: several are pressed at once, each presses an action of the input map, and it
  can be shown on touch screens only. A finger that slides onto one presses it only when asked for. Its joystick has three ways: fixed, appearing
  where the finger lands, and following a finger that leaves its range; a dead zone of its own; shown always or only while touched.
  ([TouchScreenButton](https://docs.godotengine.org/en/stable/classes/class_touchscreenbutton.html),
  [VirtualJoystick](https://docs.godotengine.org/en/latest/classes/class_virtualjoystick.html))
- **Apple** advises: moving on the left and the camera on the right, each with as much room as there is; a stick shown where the thumb lands and
  not at a fixed place; the camera by dragging, not by a second stick; buttons near the thumb but outside the two rounds where thumbs move, and
  clear of the system's own places; what is used often at least 44 by 44 points, a menu's button at least 28; a pressed look that is seen beside
  the finger; a picture of what the button does, never a letter of a gamepad; menus at the top; little on screen while nothing is touched.
  Its system has a made-up gamepad too, read as a real one. ([Game controls](https://developer.apple.com/design/human-interface-guidelines/game-controls),
  [GCVirtualController](https://developer.apple.com/documentation/gamecontroller/gcvirtualcontroller))
- **Google** asks of a game on tablets and folding phones: controls near the outer edges and clear of cutouts and of the fold, of a size that
  goes with the screen and covers no play; gone while a gamepad is in use, and back without a restart when it is put away; nothing that needs a
  finger while a mouse or a gamepad is there. Its least size for a finger is 48.
  ([large screens, tier 2](https://developer.android.com/games/large-screen/tier-2),
  [foldables](https://developer.android.com/games/large-screen/foldables))

**What we take.** The left and the right half, the stick where the thumb lands, looking by dragging, the sizes, the top for pause, controls
that go when another device is used. From Godot the rule that a finger belongs to what it began on, and the stick that follows.

**What we do otherwise.** No made-up gamepad: fingers are bindings of their own in the same list, so `Input.listen`, a player of several
gamepads (`pad`) and a page of settings never mistake a thumb for a pad, and there is no device to take turns with. And the input half draws
nothing and needs no picture to work: it is tested with events alone, and a game may draw its own.

## The bindings

    input.map("move", [wasd(), arrows(), stick("left"), dpad(), touchStick("left")]);
    input.map("look", [mouseMove(0.002), stick("right", { perSecond: 2.4 }), touchDrag("right", 0.006)], "picture");
    input.map("jump", [key(Key.Space), padButton(PadButton.South), touchButton("bottomRight", 84.0, 96.0, { drags: true })]);
    input.map("pause", [key(Key.Escape), padButton(PadButton.Start), touchButton("topRight", 38.0, 38.0, { radius: 22.0 })], "menu");
    input.map("resume", [mouseButton(0), touchArea("all")], "menu");

| Binding | What it gives |
|---|---|
| `touchStick(side, { reach, deadZone })` | A direction, as `stick`: from where the first finger landed in that half to where it is, `reach` points (56) being all the way. A finger that goes further pulls the middle along. |
| `touchDrag(side, scale)` | A way to go in this step, as `mouseMove`: how far the fingers of that half went, times `scale`. |
| `touchButton(corner, x, y, { radius, drags })` | Pressed while a finger is down that began on it: a round of `radius` points (36) whose middle is `x`, `y` from the free edges of that corner. With `drags`, what its finger goes outside the round counts for the `touchDrag` of its half: one thumb jumps and looks. |
| `touchArea(side)` | Pressed while a finger is down that began in that half and on no button: a tap anywhere. |

`side` is "left", "right" or "all". All four are plain data as the others, so a player's choice is still kept as JSON.

- **A finger belongs to what it began on**, until it is lifted: first a button, else its half. Sliding onto a button presses nothing, and a
  thumb that jumps doesn't turn the camera.
- **A "cancel" is no release.** A finger that the system takes ends what it held, and nothing counts as `released` by it: what acts when
  it is let go (a shot that was charged) doesn't. A window that loses the input lets fingers go as it lets keys go.
- **The window comes first: one finger, one owner.** A game inside a window of `velvet/native` gets its fingers from its picture's element
  (`Custom.touched`), not from the window's events: each finger that came down on the picture, from begin to end or cancel, in the picture's
  points. A finger that came down on an element over it (a button, a drawer, a sheet) never reaches the input map, and the stage sends
  "cancel" when it takes a finger for itself or the picture ends. A game without elements feeds the window's events as before.
- **Free of covered edges.** `Input` reads `resize` and `covered`: a corner is the corner of what is free. Before the first of them a game says
  it once, `input.fit(width, height, covered)`.
- **`input.touch`**: whether the last press was a finger's, by the same rule as the window's `touch` of the plan for looks that adapt (E9): a key, a
  mouse button, a gamepad's button or a stick pushed out turns it off, a finger on. A mouse that only moves doesn't. No system's name is asked.
- **`input.thumbs()`**: what there is to show, for whoever draws: each button's round with its action's name and whether it is down, and each
  stick's middle and knob while a finger holds it. Empty while `touch` doesn't hold. Structs in an array that is kept.
- `Input.listen` hears no finger: a place on the screen is laid out, not pressed to be chosen.

## The picture

`velvet/scene3d/game` stays without a GPU: it gives the places. A small class draws them over a picture, as `Notice` does
(`thumbs.draw(target, scale, input.thumbs())`): rounds of a shader of its own, a stick that is only seen while it is held, a button that is
lighter while down and fades when nothing was touched for a while. Its symbols are given by the game, by the action's name.
It is a package of its own (point 1 below).

## Lamplight

The five lines above, and the drawing after the tools'. The pause at the top right, a tap to go on. While `touch` holds the pointer is not
locked (today each event asks for the lock again where there is none to have). The garden and the feel stay as they are; the three numbers of the
fingers (reach, how fast a drag turns, the button's place) go into `Feel`.

## Steps

| # | What | Seen by |
|---|---|---|
| 1 | The four bindings, `fit`, `touch`, `thumbs()` in `packages/game` | played tests of events alone: a thumb lands, pulls, is followed, lets go; two thumbs at once; a button under a sliding finger; a button whose thumb drags on; cancel; a key turns `touch` off; covered edges move the corners. Each with its break in `mutations.txt` |
| 2 | The picture of the controls | golden pictures: at rest, a stick held, a button down, nothing while `touch` doesn't hold |
| 3 | Lamplight mapped and drawn; the lock | a played run in `apps/game/tests`: the robot walks, turns and jumps by `sendTouchForTest` alone, then a key is pressed and the controls are gone |
| 4 | In a browser ([E33](E33-web.md)): on a computer, then by fingers on a tablet | the page; what the browser's own gestures take (zoom by two fingers, the edge's "back") is found here |
| 5 | As an app on a tablet and two phones ([E24](E24-phones.md)): sound, behind and back, quality by the settings ([E29](E29-graphics-settings.md)), heat after ten minutes | pictures a second, best and median, for each device; and with the controls in a pass of their own (`draw`) against in the game's last pass (`drawIn`): a phone's card brings the whole picture in again for each further pass |

Steps 1 to 3 need no device. 4 and 5 are asked for before they begin.

## Open points

1. **Where the picture lives** (decided): a package of its own beside the game's (`packages/thumbs`, `velvet/scene3d/game/thumbs`, standing on
   `game` and `gpu`), so that `game` keeps needing only `math` and `platform`, and a shipped game doesn't need the tools.
2. **Left-handed players** and places the player moves: the bindings are data, so a page of settings can write others; none is built here.
3. **Haptics** on a press (Apple advises it): the platform has none yet. Not in this plan.
4. **Two fingers in the looking half** both turn the camera (their ways add up). A pinch there means nothing in Lamplight.
