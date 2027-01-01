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
- `src/figures.velt`, `src/strip.velt`: the measure. It listens to the window's pictures (`meter`) and writes four times a second, so
  that its own cost is one short text and not a render for each picture. A stage without a window tells nobody of its pictures: there
  the strip says "no pictures yet".
- `tests/first.test.velt`, `tests/window.test.velt`: what the demo stands on in Velvet, shown before it was built.

A figure of a run counts only from a release build on a real screen.
