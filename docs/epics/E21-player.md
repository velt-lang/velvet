# E21: Hearth, a music player with a fire on it

**Folder:** `apps/player`. **Goal:** a small, dense player that stands on the desktop without a window round it, with a real
fire on its upper edge that follows the music. It shows what a window of its own shape, an element with a shader of its own,
sound and the kit's parts do together. **Done when:** it plays a folder of songs dropped on it, looks right over any desktop,
costs nothing while it is paused, and somebody who sees it wants to have it.

![The player with its list out, and paused with the list folded in](../images/hearth.png)

## How it looks

A piece of dark iron, as if cast: a large disc on the left, a long low bar, a smaller disc on the right. The joints are round,
so it is one outline and no box. Its edge is bevelled. The fire burns along all of the upper edge, goes round the discs as air
would, and lights the iron: with each flare the rim glows, and the metal below it a little.

- **Left disc:** the time in large thin figures, which song it is of how many, what is left. A ring round it is the place in
  the song; one drags it.
- **Bar:** a dark glass with the running title and the 24 bars of the spectrum; below it five keys: previous, play or pause,
  stop, next, and the list.
- **Right disc:** the volume, a knob with a mark, and a ring that shows how far it is up. The wheel turns it, too.
- **List:** a plate that hangs from two hinges under the bar. It is part of the same outline. Closed it lies inside the bar, so
  deep that nothing of it shows: it goes in and comes out like a drawer, its hinges and songs with it, evenly to the end.
  ![The list on its way in: three quarters, half, a quarter, a tenth and a fiftieth out, and closed](../images/hearth-closing.png)
- **Colours:** iron, black glass, and one colour of light, the fire's. Nothing else is coloured.

Its name and all its colours, the fire's too, are in `apps/player/src/look.velt`: another look is some twenty colours there.
There are three. It begins with iron, as above (or `main.velt --look brass`); a small button beside the one that closes it, and
the key K, go to the next one while it plays. The colours glide there in a third of a second, and nothing is made anew: only
numbers change. Brass and steel:

![Of brass, with the same fire](../images/hearth-brass.png)
![Of pale steel, with a gas flame](../images/hearth-steel.png)

## What it does

| | How |
|---|---|
| Play, pause, stop, previous, next | keys, and the keyboard: Space, Page Up and Down |
| Place in the song | drag the ring, arrows left and right |
| Volume | drag the knob, wheel, arrows up and down |
| Songs | dropped on it, files and folders: WAV, FLAC, MP3, M4A. A few are opened before each picture, so a large folder holds up nothing. An own small album is to be there at first |
| List | L, or its key; a press plays, a drag moves, the cross or Delete takes out |
| Window | moved by its iron; small buttons put it away and close it. Always on top if one wants: to come |

## As it was left

It opens where it stood, in the look and with the volume it had, the list out or in, with the songs that were in it, at the one it was
at. It starts silent, at that song's beginning, and never plays by itself (`src/kept.velt`, with `persist` and `run`'s `place`).

- **The songs come by and by,** four for each picture as dropped folders do: no file is opened before the first one. Whoever drops
  something meanwhile hears that at once, and the rest of the old list comes after it.
- **A file that is gone** is left out without a word; if it was the current one, the next that is there is. It stays among what is
  kept until the list is changed: a disk that isn't there at one start doesn't empty the list for ever.
- **A change of the list is kept at once,** together with the files of last time that still wait: a player that is closed again after a
  second, or put away where it has no pictures, loses none. Of a dropped folder that isn't looked through yet it keeps what was found.
- **Songs on the command line** are for that run only, and so is `--look`.
- **The size is the program's.** Only the corner is kept.
- **20,000 songs** cost a picture no more than ten do (`bench/long`: 6.2 ms on a machine without a graphics card). Before, it was 31: a
  signal of a list of objects is looked through at each turn. `Songs` is only ever replaced whole, and says so by a counter; the
  settings have the paths as one text.

## The fire

**A simulation, not noise.** Pictures of real flames show thin folded sheets one can see through, bright along the folds, drawn
long upwards, with tips that curl and tear off. Noise that is pushed upwards gives none of that; moving air gives all.

A step (60 a second, whatever the display does) runs on the graphics card in one compute pass:

1. The air (cells of 3 points) carries itself on, and is lifted where it is hot. The air beside a flame rises with it.
2. Its small swirls are kept up, then ten rounds even out the pressure, so that it flows round things.
3. The body is an obstacle: the distance to its outline, worked out once for each outline, is also what draws it. So the fire
   goes round any shape made of round boxes, also while the list folds out.
4. Heat (cells of 1 point) is carried by the air and cools. New gas comes out of the upper edge, in tongues that come and go,
   and is known as fresh for a moment. It is spread along the way it goes within the step: put in at one place it leaves a
   faint stripe for each step.
5. Light spreads from the heat through the air's cells: the glow around the flames and on the iron.

**The picture:** the colour follows from the heat, from dark red to nearly white. Where the heat changes fast a sheet is seen
from its side and brighter. Fresh gas is bluish and nearly clear, so a flame is brightest a little above its foot; small flames
have less of it, or they would float. Alpha is the flame's own, so it can be seen over white too, where light alone would be
nothing.

**The music:** low notes let the heat last longer and rise faster, so the flames are higher; loudness makes them brighter; a
beat gives a push. Each goes up at once and down slowly. **Paused** the fire burns down in two seconds to a low bed of embers,
closed all along the edge, with a few small tongues (music with few low notes burns on the same bed, and higher); then its time goes slower and slower, and after four and a half it stands
still. From then on no step and no picture is made.

**What it costs:** 0.12 ms of the graphics card for a step and 0.2 to 0.3 for a picture, so 0.3 to 0.4 ms for each frame at 60
a second (Apple M4, two pixels to a point, the machine otherwise quiet).

**Why 60 steps:** with 30 the flames get a stripe across for each step, as what burns goes some five points in one. On battery
or a slow card the way to save is 60 steps and every second picture, as a picture costs more than a step. That is an option,
not how it starts.

**Checked by** a tool that draws it at a fixed time and fixed music (quiet, a drum, loud, paused) over black, white and a
landscape. The same steps give the same fire, so there are golden pictures.

## What it needs of each system

Nothing new in C. The window that is seen through, its solid parts (the rest lets a click pass), `dragsWindow`, `onDrop`, and
tracks with their spectrum are all in the headers now. What differs is what a system allows:

- **macOS, Windows:** all of it. To be looked at on a real desktop: a click beside the metal, and one through the fire.
- **Linux, X11:** all of it with a compositor; without one the window has its background round the player.
- **Linux, Wayland:** no program may stay on top or say where its window is; all else is there.

Its window is larger than the player, as the flames need room above it and the list below. A window that grew with the list would
need less, but would have to grow and be drawn in the same picture, which no system promises.

## In this order

| Task | Test |
|---|---|
| 1 This page and a picture of the whole | the owner likes it |
| 2 The fire | Goldens of the four moods; steps and pictures counted when paused: 0; its time on the graphics card |
| 3 The player: sound, keys, ring, knob, list | Its parts through core's `Stage`, a silent mixer; no window |
| 4 The album: songs of our own, made by code | Heard as files; their loudness measured |
| 5 A window of its own shape, dropped files (needs `core/own-window`) | The parts that take the pointer; a drop sent by a test |

## What an element with a shader of its own needs (for `<view shader={…}>`)

Found while making this; it grows with the work.

- **A pass of its own, or none.** A plain shader (colour from place, time and numbers) could be drawn straight into the page.
  This one computes first and wants a texture. Both should look the same from outside.
- **Numbers that change without a render,** as a `Signal` or an object that is read before each picture.
- **Size, scale and time** without asking; time that stands still when nobody sees the element.
- **To say when it is at rest.** Today `ticks()` true means a picture for every frame; for a simulation at 60 steps on a
  display of 120 every second one is for nothing, which `changed()` can prevent, but not the frame.
- **Room outside its box,** as shadows have: the fire is above what it belongs to, and layout shouldn't have to know.
- **Its shape for the pointer:** where it is clear a press should go through. A function in the program, as the box is too much.
- **What is behind it,** as a texture: heat makes the air shimmer.
- **Steps before the picture,** as a list: a shader's entry, over how many cells, how often. Between them buffers that change
  places (what one step wrote the next one reads): by hand that is a set of bindings for each entry and each place.
- **Buffers and numbers by name.** WebGPU's bindings belong to one pipeline, so every entry here has to pretend to use all
  buffers. Of what the shader declares the element could find out itself which entry uses what.
- **Something worked out once** and again only when a number changes: here the body's outline.
- **A step of its own length,** independent of the display, and a pace: slower and slower to a standstill.
- **What it costs,** counted: steps and pictures so far, so that a test can say that it rests.
