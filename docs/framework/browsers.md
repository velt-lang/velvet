# Browsers

Which browsers a page of Velvet runs in, what was tried, and what is missing where. Two things are called a page here: **a web page** (`velvet/web`: HTML from a server, made alive by a script) and
**a window in a page** (`velvet/native` and games, as WebAssembly that draws with WebGPU).

## In short

| | Chrome, Edge | Firefox | Safari |
|---|---|---|---|
| A web page | yes | yes | its engine, yes; Safari itself wasn't tried |
| A window in a page | yes, where it has WebGPU | where it has WebGPU: Windows, and a Mac with Apple silicon; not tried there | from 26, which has WebGPU; not tried |

**From which version.** What was tried is the newest of January 2027: Chromium 159, Firefox 162 and WebKitGTK 2.52.6, all on Linux. Older ones weren't. The scripts are written in ES2022, which is, by
[MDN's tables](https://github.com/mdn/browser-compat-data), there from Chrome 94, Firefox 93 and Safari 16.4 on; a page that calls its server's functions needs `AbortSignal.any` and `timeout`, from Chrome 124, Firefox 124
and Safari 17.4. A page without its script is HTML and forms, and works in older ones too.

**WebKitGTK is not Safari.** It has the same engine for HTML, CSS and JavaScript. Apple's own parts aren't in it: the keyboard of an iPhone, fingers, VoiceOver, the graphics card. So Safari on a Mac, an iPhone and an iPad are
not tried, and neither is any browser on Android.

## What was tried

"Works": the tests of it are green in that engine. "Left out": the robot that drives the engine can't do it, so nothing is known.

| A web page | Chromium | Firefox | WebKitGTK |
|---|---|---|---|
| Showing, lists, fields, dialogs, portals, `html={trustedHtml(…)}` (251 tests) | works | works | works |
| A server's page that its script takes over, content that comes late, forms with and without the script, links, back and forward (119 runs of the common apps) | works | works | works; one left out: it presses nothing while a page still comes |
| What somebody does before the script is there | works | works | works |
| `velvet/headless` by keys and mouse | works | works | works |
| The same by finger | works | works | left out |
| Signing in by a cookie, lending and finding (`apps/shelf`), without scripts and with one | works | works | works, by https and by http |
| The shop, without scripts (`apps/shop`) | works | works | works; the narrow screen left out |
| Stillwater, a full site (`apps/cabins`): filters, a calendar, booking, trips, joining, without scripts and with one | works | works | works; the phone at 480 pixels and not at 390 |
| A hostile text in every place of a server's page; a policy with a nonce | works | works | works |

| A window in a page | Chromium | Firefox | WebKitGTK |
|---|---|---|---|
| Without WebGPU the page says so in a sentence | works | works | works |
| Drawing | works | `hello` and the kit's gallery draw with Firefox's own switch for WebGPU on Linux, which isn't finished and is off: 13 of its pages looked at, and its button, field and wheel | has no WebGPU |
| Text: its width, its lines, a font that comes late | works | works | works |
| An app's files | works | works | works |
| The router's page: links, back and forward | works | works | works |
| Mouse, keys, focus, typing (`velvet/platform`'s 91 tests, with the lines below but for sound) | works | works; 31 left out | works; 33 left out |
| Scrolling by a wheel's steps, a pinch, a phone's keys without a place | works | left out; the wheel by hand with a real mouse: works | left out; the wheel by hand with a real mouse: works |
| Holding the pointer, and a button meanwhile | works | works; how far the mouse goes, by hand with a real mouse | works; how far the mouse goes and a button let go, by hand with a real mouse |
| Pictures | works | open, see below | open, see below |
| Composing by an input method, what a screen reader hears | works | left out | left out |
| Sound: silent until the first press, then to the sample, the app's FLAC and MP3, a minute without drift or gap (13 tests) | works | works | works |
| Gamepads, made up in the page: no real one was there | works | works | works |

## What is different

- **A `Secure` cookie at `http://localhost`.** Chromium and Firefox keep one, WebKit doesn't, and Safari doesn't by all that is known. So `velvet/session` makes its cookie without `Secure` there, when it is told
  the server's address (`at`): only for http on one's own machine, and never by what a request says.
- **A row that moves** keeps all it has in Chromium (133) and Firefox (144), which have `moveBefore`. In WebKit it is taken out and put in again: the page gives the focus back, but a modal `<dialog>` in it
  falls out of the top layer, and its scrolling and frames begin anew.
- **The address may change only so often**: WebKit throws at the 101st change in ten seconds. The router goes on without it.
- **A damaged PNG** is refused in Chromium and WebKit, and shown as far as it goes in Firefox. In one with 16 bits a colour, Firefox's numbers are off by one of 255 here and there.
- **A mouse that is held** says "no button is down" with each movement in WebKitGTK, whatever is down. `velvet/platform` goes by the release alone then; whoever listens to `pointermove` by themselves must not read `buttons` there.
- **A slider that gets the focus** in the same turn in which it came into the page is scrolled to in WebKitGTK, `preventScroll` or not. Once its place was asked for (`offsetWidth`) it isn't.
- **A large picture** is read beside the page in Chromium and Firefox. WebKit holds the page meanwhile: 6 million pixels took it a tenth of a second.
- **Firefox on Linux has no WebGPU**, and neither has Firefox on a Mac with an Intel processor or on Android ([MDN](https://developer.mozilla.org/en-US/docs/Web/API/GPU#browser_compatibility)). Chrome has it from 113 on Windows, Mac and
  ChromeOS, from 121 on Android and from 144 on Linux with newer Intel cards; Safari from 26.

- **Threads.** The castle's page is the only one of ours that has some: its stones fall in a second program, on several threads where the server sends `Cross-Origin-Opener-Policy` and `Cross-Origin-Embedder-Policy`. Tried by hand:
  in Firefox (with its switch for WebGPU) they fall on three threads with the headers, and on one without, which the page says. In WebKitGTK, without WebGPU, only that second program was tried: on one thread without the headers.
  With them it never starts and nothing says so, as WebKitGTK calls the page isolated and has no `SharedArrayBuffer`: so ask for that, and not for `crossOriginIsolated`. Nothing is known of Safari by this.
- **A worker that a worker starts** sometimes never runs in Firefox: 1 to 8 times in 120, with a script of one line. Started by the page it always did (150 times). Start workers from the page.

## Trying it yourself

`scripts/web/engines.sh firefox webkit` runs the first table but for the hostile texts (`ATTACK=1` adds them), and `velvet/platform`'s tests of the second. `BROWSER=firefox` or `BROWSER=webkit` works for each test alone. `scripts/web/no-webgpu.mjs` and `scripts/web/gallery-short-steps.mjs` are
what was done without WebGPU and with the gallery; how to start them stands in each. It takes Mozilla's own
[Firefox](https://www.mozilla.org/firefox/linux/) (`$FIREFOX` says where it is), and for WebKit Ubuntu's package `webkit2gtk-driver` and a screen (`xvfb-run -a`).
Firefox starts sound only on a machine that has some, and without it the app goes on unheard: PulseAudio with `module-null-sink` is enough. The other two have a stand-in of their own.

## How others do it

- [Flutter](https://docs.flutter.dev/reference/supported-platforms) has three columns: supported, tested with each change, unsupported, with a version for each browser. We take that what is tested is named with its version.
- [Vite](https://vite.dev/guide/build#browser-compatibility) names the least version of each browser, and goes by [Baseline](https://web.dev/baseline): what all of Chrome, Edge, Firefox and Safari have. We name versions too, and say that they come
  from tables and not from a trial.
- [React](https://react.dev/reference/react-dom/client) says "all popular browsers". We don't: what wasn't tried is said.
