# velvet/golden

Pictures in tests: compares what was drawn with the PNG file that was kept of it. `velvet/testkit` draws TSX for it.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add --dev velvet/golden
```

```ts
// tests/square.test.velt
import { expect, it } from "velt/test";
import { decodePng, encodePng, type Picture } from "velvet/golden";

it("keeps a picture as it was", () => {
  const red: Picture = { width: 1, height: 1, pixels: [255, 0, 0, 255] };
  expect(decodePng(encodePng(red)).pixels.join()).toBe("255,0,0,255");
});
```

`await golden("tests/golden/square.png", picture)` gives what is different, `""` for nothing. With `VELVET_GOLDEN=write` the files that are missing or differ are
written and the test fails: look at each, then run it again without.
