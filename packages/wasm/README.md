# velvet/wasm

The page in which an app of `velvet/native` runs in a browser. There is nothing to import: Velt builds an app for it.

**Runs on:** browsers with WebGPU, at an https address or on the machine itself. New: [which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md).

```sh
velt add velvet/wasm
velt build --release --host velvet/wasm
```

That makes a folder `target/velt/<app>-web` with the page and its program. `index.html` is written once: change it as you like.
