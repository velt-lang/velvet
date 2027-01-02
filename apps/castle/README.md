# The tide gate

A castle of 10,000 loose stones on the edge of a salt marsh, in the light of 93 torches. Throw a ball of steel at it: what is near the blow comes down and
takes its torches along, what it held up follows, the rest stands. No stone is glued, no model or picture is loaded: where each one lies, how worn it looks,
the land, the water and the fire are made by code. The plan and what came of it: [E43](../../docs/epics/E43-castle.md).

![The castle from above](../../docs/images/castle/above.jpg)
![At the gate](../../docs/images/castle/gate.jpg)
![A ball has struck the tall tower](../../docs/images/castle/falling.jpg)

**A press** throws a ball from the sky onto that place. **A drag** goes around the castle and over it, the wheel or two fingers come nearer to what they
point at, two fingers shift it. On a page there are buttons: build it up again (in a window: the key R), slow motion, and how fine the picture is (Auto, Best,
High, Low). The line in the corner says how long a picture and a step of the stones take.

## Three projects

| | |
|---|---|
| `apps/castle` | What one sees and does: the light, the stones' look, the surroundings (`src/around`), the page. |
| [`apps/castle-fall`](../castle-fall) | The stones as bodies of `velvet/3d/physics`. On a page a program of its own beside it, in a window a library. |
| [`apps/castle-layout`](../castle-layout) | Where each stone lies, and each torch. |

They are outside of the packages' workspace, as an app of yours would be: they name each other by path and Velvet's packages by version.

## In a browser

It needs WebGPU. In the repository's root:

```sh
source scripts/env.sh
apps/castle/tools/page.sh                                    # says the page's folder last
node scripts/web/serve.mjs <that folder> 8080 --threads      # then http://localhost:8080/
```

`--threads` sends the two headers that a browser asks for before its workers may share memory (`Cross-Origin-Opener-Policy: same-origin` and
`Cross-Origin-Embedder-Policy: require-corp`). Then up to four threads share the work of a step. A server without them serves the same page: the stones fall
on one thread, and the corner says so.

## In a window

```sh
cd apps/castle && velt install && velt run --release --backend cranelift
```

There the steps are done between the pictures, one for each at most: where a great many stones fall both go slower. The page does them in a program of its own.

## Tests

`velt test` in each of the three; castle-fall's take some minutes, as they let all the stones fall, and `node --test tests/fall.test.mjs` there holds the way
between the page and its program. The walks through the page, in Chromium:

```sh
VELVET_WEB_THREADS=1 LIMIT=300 node scripts/web/app-test.mjs <the page's folder> apps/castle/tools/page-steps.mjs
```

and so `real-steps.mjs` (the fall), `fingers-steps.mjs`, `lost-steps.mjs` (a graphics card that goes) and `made-steps.mjs` (nothing is made later on).
`velt run tools/pictures.velt <folder>` makes pictures without a window, `bench/light.velt` says what each pass costs the card, and castle-fall's
`bench/whole.velt` what a step costs.
