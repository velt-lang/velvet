# E25: live editing in the code editor

**Status:** a plan. Nothing is built, and no figure below is measured yet. Decided: live editing moves from the gallery into the
code editor, as extensions.

**In eight lines.**
1. The app that is edited stays a program of its own, started by the editor through `velt dev`. It can crash without the editor.
2. **The open document is the only truth.** Panel, handles and undo all make ordinary edits in it.
3. After each edit the editor compares the document's plain values with those that the app was built from, and sends what differs.
4. So a value typed in the code, dragged in the panel, or brought back by undo is seen the same way, saved or not.
5. The app puts it over its own value, as `packages/tune` does today: in its next picture, without a build.
6. The app's window stands beside the editor first. Its picture in a tab comes second: that is the part that may be too slow.
7. The connection knows places, names and values, no pages: a scene and a level are other kinds of the same.
8. An app that is given to people has none of it.

## Who does what

| In the app (`packages/tune`, its runtime for development) | In the editor (extensions of the workbench) |
|---|---|
| Says which tag is at a point, where its element is, what is around it | Shows the panel, the list of components, the preview's tab |
| Puts values over its own and takes them away; puts a component in | Finds values in the text (`scan`), and writes them there as edits |
| Draws a frame around what is chosen; sends its picture when asked | One undo for all: the document's |

`Sources`, which writes files today, becomes one of two: files as now for the gallery, open documents for the editor. `Tuner`'s own
history isn't used in the editor.

## The connection

- **By loopback, with a secret.** The editor listens on 127.0.0.1 at a free port and gives the app port and secret when it starts
  it; `velt dev` hands them on, also to the program after a restart. Each side proves that it knows the secret before anything else
  is read. One app at a time. It is the only way that Velt's library has on all three systems without native code of ours.
- **Messages** are lines of JSON with a version: `hello`, `at` (a point) and `chosen`, `put` and `take` (place, name, kind, text),
  `insert`, `built` (which texts this program was built from), `picture`. Another version is refused, with a word on why.
- **A value goes as it is written in the source**, with its kind: `{"at": "buttons.velt#Buttons:7", "name": "style.gap", "kind":
  "number", "text": "12.0"}`. A level's thing is the same with its id as the place.
- **While one drags** only the newest value counts: what the app hasn't taken yet is replaced, so nothing piles up.
- **It isn't in a shipped app**: it is in the development runtime, which an app has to be built with. The test that E23 asks for, that
  no name of it is in a shipped program, isn't written yet: it comes with step 2.

## The picture in a tab: three ways, to be measured

| | How | What speaks against it |
|---|---|---|
| A | The app keeps its window; the editor only sends values | It isn't a tab. It is what one falls back on, and the first step in any case |
| B | The app draws off the screen, reads the picture back, and the editor uploads it | 1200 × 900 points at 2× are 17 MB for each picture |
| C | A texture that both share | `wgpu-native` doesn't offer it; native code for three systems. Only if B is too slow, and the owner decides |

For B only what changed is sent, and nothing while the app stands still.

## The trial, before anything is built

Two small programs without a window, the real runtime of `tune` in one of them, on the gallery's button page. 300 moves, 16 ms apart.
Measured for each: from the edit in the document to (1) the message in the app, (2) the app's picture drawn, (3) that picture on the
editor's GPU. Best, median, 95 %, and in how many of the moves it was the next picture, or the one after.

- **Good enough:** (2) within the next picture in 95 % of the moves, (3) within two: 33 ms at 60 pictures a second.
- **If B fails** at the full size: half the size while one drags, the full picture when one lets go. If that fails too: A, and C
  as a question.

## Order

1. The trial. 2. The panel with values and colours, the app's window beside the editor. 3. Choosing by a press in the app, and the
line in the code; the caret in the code chooses in the app. 4. The preview's tab, by whichever way won. 5. The list of components.
Each is a plugin with no other way in than any plugin has. What the interface lacks for them, by reading: a panel that follows the
caret, a mark in the text with a colour or a number to drag, and a tab that shows no file.

## Risks

- The marks that say which tag is which come from a copy of the sources today (`scripts/tune.sh`). For any app the compiler has to
  give the place of a tag (E23, wish 1). Until then the editor makes the marked copy, and a change in it means a build.
- `velt dev` takes long for our apps, and a crash of it restarts the app. Values don't need it; new code does.
- Text that doesn't parse while one types: the last good reading stays, and nothing is sent.

## Added after a first reading

- The secret goes to the app by its environment or its input, never as an argument, which others can list.
- The editor listens only while a preview runs.
- Nothing that the app says is ever run, or used as a path, by the editor.
- The trial measures B also with the picture made smaller by the app's card, when the tab is smaller than the window; and (1) to (3)
  also while the editor highlights a large file.
