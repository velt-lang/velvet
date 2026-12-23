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
- **List:** a plate that hangs from two hinges under the bar and folds in. It is part of the same outline.
- **Colours:** iron, black glass, and one colour of light, the fire's. Nothing else is coloured.

## What it does

| | How |
|---|---|
| Play, pause, stop, previous, next | keys, and the keyboard: Space, arrows, Home |
| Place in the song | drag the ring, arrows left and right |
| Volume | drag the knob, wheel, arrows up and down |
| Songs | dropped on it, files and folders: WAV, FLAC, MP3; an own small album is there at first |
| List | a press plays, a drag moves, Delete takes out |
| Window | moved by its iron, always on top if one wants, closed by the keyboard and a small key |

## The fire

**A simulation, not noise.** Pictures of real flames show thin folded sheets one can see through, bright along the folds, drawn
long upwards, with tips that curl and tear off. Noise that is pushed upwards gives none of that; moving air gives all.

A step (60 a second, whatever the display does) runs on the graphics card in one compute pass:

1. The air (cells of 3 points) carries itself on, and is lifted where it is hot. The air beside a flame rises with it.
2. Its small swirls are kept up, then ten rounds even out the pressure, so that it flows round things.
3. The body is an obstacle: a function gives the distance to its outline, the same that draws it. So the fire goes round
   any shape made of round boxes, also while the list folds out.
4. Heat (cells of 1 point) is carried by the air and cools. New heat comes out of the upper edge, in tongues that come and go.
5. Light spreads from the heat through a coarse grid: the glow around the flames and on the iron.

**The picture:** the colour follows from the heat, from dark red to nearly white. Where the heat changes fast a sheet is seen
from its side and brighter. Alpha is the flame's own, so it can be seen over white too, where light alone would be nothing.

**The music:** low notes let the heat last longer and rise faster, so the flames are higher; loudness makes them brighter; a
beat gives a push. Each goes up at once and down slowly. **Paused** the fire burns down to a few small flames, then stands
still, and no more steps or pictures are made.

**Checked by** a tool that draws it at a fixed time and fixed music (quiet, a drum, loud, paused) over black, white and a
landscape. The same steps give the same fire, so there are golden pictures.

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
