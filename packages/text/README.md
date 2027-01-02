# velvet/text

Text as glyphs with places, by each system's own text system, and glyphs as pixels. `velvet/scene` draws them and `velvet/native` measures with them; by itself
it is for whoever draws something of their own.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)). (Core Text, DirectWrite, HarfBuzz with FreeType.)

```sh
velt add velvet/text
```

In `package.velt`: `allowNative: ["velvet/text"]`, as Velt asks before it uses a package's C.

```ts
import { font, layoutSpans } from "velvet/text";

function main() {
  const words = layoutSpans([{ text: "one two three", font: font({ size: 16.0 }) }], { width: 1000.0 });
  console.log(words.lines, words.glyphs.length);
}
```

```text
1 13
```
