# Which package is for what

Each is installed with `velt add <its name>`. What a package needs comes along by itself, so an app names only what it uses. Each name leads to the package's page, with a
first example.

## An app in a window

| Package | For |
|---|---|
| [`velvet/native`](../packages/native/README.md) | the window, its tags (`<view>`, `<text>`), styles, fields, lists, keys and presses |
| [`velvet/kit`](../packages/kit/README.md) | components with a look: buttons, fields, tables, trees, dates, colours, toasts, light and dark |
| [`velvet/router`](../packages/router/README.md) and [`velvet/native/router`](../packages/native-router/README.md) | pages, and the way back |
| [`velvet/pictures`](../packages/pictures/README.md) | pictures from files |
| [`velvet/canvas3d`](../packages/canvas3d/README.md) | 3D in a page of the app |
| [`velvet/wasm`](../packages/wasm/README.md) | the same app in a browser |
| [`velvet/app`](../packages/app/README.md) | the app's name and icon, and packing it |

## A page in a browser, and its server

| Package | For |
|---|---|
| [`velvet/web`](../packages/web/README.md) | components with HTML's tags, for the page and the server |
| [`velvet/web/ssr`](../packages/web-ssr/README.md) | the server's answer, written from them |
| [`velvet/router`](../packages/router/README.md) and [`velvet/web/router`](../packages/web-router/README.md) | pages by their address, and links |

## For both of them

| Package | For |
|---|---|
| [`velvet/rpc`](../packages/rpc/README.md) | functions on the server that are called with their types, and forms that are sent to them |
| [`velvet/session`](../packages/session/README.md) | who is signed in, and who may do what |
| [`velvet/use`](../packages/use/README.md) | a form: its fields, its rules, sending it once |
| [`velvet/headless`](../packages/headless/README.md) | lists, tabs, dialogs, menus and tooltips without a look, for a look of your own |
| [`velvet/core`](../packages/core/README.md) | components of your own that stand in a window and in a page |

## A window or a game

(In a browser too, where the app runs there by `velvet/wasm`. They aren't for the script of a page of `velvet/web`.)

| Package | For |
|---|---|
| [`velvet/files`](../packages/files/README.md) | the files that go along with the app |
| [`velvet/sound`](../packages/sound/README.md) | sounds, and a mixer |

## A game

| Package | For |
|---|---|
| [`velvet/3d/game`](../packages/game/README.md) | the game's turns, its actions by keys, mouse, gamepad and fingers, its cameras |
| [`velvet/3d`](../packages/3d/README.md) | the world one sees: models, materials, lights, shadows, sky |
| [`velvet/3d/physics`](../packages/physics/README.md) | what falls, collides, walks and drives |
| [`velvet/3d/levels`](../packages/levels/README.md) | levels as data files, seen in the running game when they are saved |
| [`velvet/3d/characters`](../packages/characters/README.md) | which movement an animated character shows |
| [`velvet/3d/figure`](../packages/figure/README.md), [`velvet/3d/ragdoll`](../packages/ragdoll/README.md) | people who stumble, fall and get up; bodies that go limp |
| [`velvet/3d/ways`](../packages/ways/README.md), [`velvet/3d/crowd`](../packages/crowd/README.md) | finding a way; many who walk at once |
| [`velvet/3d/particles`](../packages/particles/README.md), [`velvet/3d/water`](../packages/water/README.md) | rain, sparks, steam; water in which things float |
| [`velvet/3d/plants`](../packages/plants/README.md), [`velvet/3d/materials`](../packages/materials/README.md) | trees, grass and ferns; wood, bark, rock and moss, both made by rules |
| [`velvet/3d/sequences`](../packages/sequences/README.md) | flights of the camera along a timeline |
| [`velvet/3d/fine`](../packages/fine/README.md) | models of millions of triangles |
| [`velvet/3d/game/thumbs`](../packages/thumbs/README.md) | a stick and buttons on a touch screen |
| [`velvet/3d/level-view`](../packages/level-view/README.md) | showing a level in a tool of your own |

## Tests, and looking inside

| Package | For |
|---|---|
| [`velvet/testkit`](../packages/testkit/README.md), [`velvet/golden`](../packages/golden/README.md) | drawing a window's page in a test, pressing in it, comparing it with a picture that was kept |
| [`velvet/heapcount`](../packages/heapcount/README.md) | counting what a program allocates |
| [`velvet/devtools`](../packages/devtools/README.md) | what each picture costs, shown over the app |

## Underneath

They come along with those above. Name one where you build something of your own on it.

| Package | For |
|---|---|
| [`velvet/gpu`](../packages/gpu/README.md), [`velvet/scene`](../packages/scene/README.md), [`velvet/text`](../packages/text/README.md) | the graphics card; drawing boxes, pictures and text on it; letters |
| [`velvet/platform`](../packages/platform/README.md) | windows, input, the clipboard, gamepads |
| [`velvet/layout`](../packages/layout/README.md), [`velvet/a11y`](../packages/a11y/README.md) | where boxes go; what a screen reader hears |
| [`velvet/media`](../packages/media/README.md), [`velvet/math`](../packages/math/README.md), [`velvet/threads`](../packages/threads/README.md) | PNG and JPEG as pixels; vectors and turns; work on other threads |
| [`velvet/reactive`](../packages/reactive/README.md), [`velvet/web/html`](../packages/web-html/README.md) | signals; HTML's tags as types |
