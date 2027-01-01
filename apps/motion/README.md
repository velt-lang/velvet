# Motion

A demo that moves much while a finger drags, and says itself how evenly its pictures come. The plan: `docs/epics/E24-motion-demo.md`.

What stands so far is the first screen: **the wall**, ten thousand cards in as many columns as the width takes (two upright on a
phone, six at most), each made of its number alone, and **the strip of figures** in the lower right corner: pictures a second, the longest
of the last ten seconds, and how many of those came late.

```sh
velt run src/main.velt                 # the window
velt run tools/picture.velt wall       # wall-upright.png and wall-wide.png, drawn without a window
velt test                              # tests/window.test.velt opens a window that nobody sees: it needs a display
```

- `src/cards.velt`: a card's colours, light, title and lines from its number. No file is behind a picture.
- `src/card.velt`, `src/wall.velt`: the card and the wall. Only the rows near those seen exist.
- `src/motes.velt`, `src/controls.velt`: the small things that rise over the wall, 0, 200 or 2000 of them, each by a spring of its own:
  none costs a render or a layout, and none takes a press.
- `src/figures.velt`, `src/strip.velt`: the measure. It listens to the window's pictures (`meter`) and writes four times a second, so
  that its own cost is one short text and not a render for each picture. A stage without a window tells nobody of its pictures: there
  the strip says "no pictures yet".

What the three figures say, exactly:
- **a second**: the pictures that were shown in the second before the newest one. A turn of the display in which nothing was shown
  is no picture. While the program hangs nothing is written; the hang shows in the next two figures as soon as a picture comes again.
- **longest gap**: the longest a picture of the last ten seconds was waited for, from when it was asked for, or from the one before
  when it was asked for while that one was made. A rest is no gap: a window in which nothing moves draws nothing.
- **late**: how many of those pictures came more than a turn and a half of the display after they were asked for.
- The longest *work* for one picture (between its beginning and its end; not a handler before it, nor what the graphics card does
  after) is kept too, for the run that plays itself, and is not in the strip.
- The strip is frosted glass over a wall that moves, so the figures include the strip's own picture.
- `tests/first.test.velt`, `tests/window.test.velt`: what the demo stands on in Velvet, shown before it was built.

A figure of a run counts only from a release build on a real screen.
