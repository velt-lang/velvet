# Motion

A demo that moves much while a finger drags, and says itself how evenly its pictures come. The plan: `docs/epics/E24-motion-demo.md`.

What stands so far: **the wall**, ten thousand cards in as many columns as the width takes (two upright on a phone, six at most), each
made of its number alone, its picture drawn on another thread as it comes into view; **small things** that rise over it; a switch for
**heavy work beside it**; **the strip of figures** in the lower right corner (pictures a second, the longest gap of the last ten
seconds, how many came late); **a run that plays itself**; and, on the one class that follows a finger (`Pull` of `velvet/native`,
E42), **a card that grows into a page** and **the sheet from below**.

```sh
velt run src/main.velt                 # the window
velt run src/main.velt -- --run        # the same, playing its run by itself; its line of figures is written at the end
                                       # (on a phone, and anywhere: "play the run" in the strip of glass below)
velt run tools/picture.velt wall       # wall-upright.png and wall-wide.png, drawn without a window
velt test                              # tests/window.test.velt opens a window that nobody sees: it needs a display
```

- `src/cards.velt`: a card's colours, light, title and lines from its number. No file is behind a picture.
- `src/card.velt`, `src/wall.velt`: the card and the wall. Only the rows near those seen exist.
- `src/landscape.velt`, `src/painted.velt`: a card's picture, a sky, a light and three ridges, drawn pixel by pixel on one of two
  other threads; 240 are kept. What draws reads nothing of a module but functions, so the window never waits for it.
- `src/busy.velt`: heavy work beside it. One half adds up three million numbers on another thread, again and again; the other gives
  500 cards a new number for each picture, on the app's own thread, of which only the cards that show render.
- `src/played.velt`, `src/measure.velt`, `src/result.velt`: the run that plays itself, about forty seconds: the same fingers at the
  same moments (the wall thrown, caught, thrown back, then with 2000 small things and with each half of the switch, then the sheet
  and a card), each part
  measured from its beginning to its end, written as one line and shown on a sheet of glass.
- `src/motes.velt`, `src/controls.velt`: the small things that rise over the wall, 0, 200 or 2000 of them, each by a spring of its own:
  none costs a render or a layout, and none takes a press.
- `src/figures.velt`, `src/strip.velt`: the measure. It listens to the window's pictures (`meter`) and writes four times a second, so
  that its own cost is one short text and not a render for each picture. A stage without a window tells nobody of its pictures: there
  the strip says "no pictures yet".
- `src/sheet.velt`: the sheet from below, frosted glass over the moving wall. It follows a finger or the mouse, goes on to one of three
  heights as fast as it was let go, and is caught on its way. One `Pull` of `velvet/native` moves it and the shade over the wall.
- `src/page.velt`, `src/opened.velt`: a pressed card grows into a page, from where its picture was on the wall. Dragged down the page
  shrinks under the finger, and let go it goes on as a page or as a card. It is moved and scaled as a whole by one `Pull`, and shows
  its own content from a third of its way; at its end it stands at 1, so it is sharp.
- `src/edges.velt`: where the two strips of glass stand. They keep clear of what a phone covers at its edges (`AppWindow.covered`),
  as the title does above, and stand one over the other where the window is narrower than 620 points.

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
