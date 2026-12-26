# E25: live editing in the code editor

**Status:** a plan. Nothing is built; Velt's reload and the way of a value and a picture between two programs have been measured. Decided: live editing moves from the gallery into the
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

- **The goal, as measured below:** from the edit to the picture drawn in the app, 16 to 17 ms in the median while values stream in step with 60 pictures
  a second, and always within 33 ms; (3) within 33 ms too. A value that comes when the app has been still is to be drawn at once, not at the
  next beat: 7.5 ms in the median. (Before the trial it said "(2) within the next picture in 95 % of the moves", which the wait for the beat rules out.)
- **If B fails** at the full size: half the size while one drags, the full picture when one lets go. If that fails too: A, and C
  as a question.

### What came out

An Apple M4, release build (Cranelift), 300 moves, each way twice; both runs are given. In ms from the edit. A browser and a system
service took between two and three cores right before it, so a quiet machine may do better. "At once": the app draws when a value comes. "In step": it
draws at a beat of 60 a second, as a window does, so a value waits for up to 16.7 ms first.

| | Way | Best | Median | 95 % | Within 16.7 ms | Within 33.3 ms |
|---|---|---|---|---|---|---|
| (2) drawn in the app, at once | values only | 3.2, 3.2 | 7.5, 7.6 | 9.2, 8.1 | 100, 100 % | 100, 100 % |
| | half size | 2.4, 3.4 | 9.3, 9.1 | 10.9, 10.4 | 100, 100 % | 100, 100 % |
| | whole size | 13.0, 12.3 | 28.5, 27.4 | 39.3, 37.2 | 0, 1 % | 70, 75 % |
| (2) drawn in the app, in step | values only | 3.4, 4.6 | 16.2, 16.8 | 22.1, 22.9 | 55, 49 % | 100, 100 % |
| | half size | 2.1, 2.2 | 17.0, 16.9 | 23.9, 24.0 | 46, 47 % | 100, 100 % |
| | whole size | 7.2, 16.1 | 34.4, 34.3 | 49.4, 49.8 | 2, 1 % | 45, 44 % |
| (3) on the editor's GPU, at once | half size | 8.3, 8.3 | 11.9, 11.8 | 13.7, 13.2 | 99, 100 % | 100, 100 % |
| | whole size | 25.1, 24.3 | 35.5, 34.2 | 46.0, 44.3 | 0, 0 % | 42, 46 % |
| (3) on the editor's GPU, in step | half size | 9.3, 8.5 | 19.6, 19.5 | 26.6, 26.9 | 29, 29 % | 100, 100 % |
| | whole size | 22.8, 21.8 | 41.1, 41.8 | 55.8, 56.6 | 0, 0 % | 23, 22 % |

(1), the message there and an answer back, takes 0.1 to 0.2 ms where only values are sent at once. A big picture on the same connection holds it up:
5 to 8 ms in the median, 19 ms at 95 %.

- **A, values only, is good enough.** The work takes 8 to 9 ms in 95 % of the moves. In step it is 22 to 23 ms from the edit, because of the wait for the
  beat: so 16.7 ms counted from the edit isn't reached there, and can't be by any way.
- **B at half the size is good enough:** always within 33.3 ms. **B at the whole size is not:** less than half of the moves, and in step the app draws
  only 144 pictures for 300 moves.
- So: half the size while one drags, the whole picture when one lets go. C isn't needed for this.

What the figures don't say: (3) ends when the picture is on the editor's GPU. Until it is seen, the editor's own next picture is still to come, up to
16.7 ms more. The app draws off the screen in all of them. Half is 1200 × 900 pixels, whole 2400 × 1800. Not measured yet: a picture made
smaller by the app's card, the editor busy with the colours of a large file, Windows and Linux. **Decided:** those come before the tab (step 4
below). The panel (step 2) needs only A, and begins after the cards of `E25-extensions.md`. No shared texture.

## How a value in the text finds its place in the running app

**By a name that we give, not by a slot of Velt's.** By its design, Velt's reload has a slot for each function and none for a
literal: a changed colour is compiled into its function anew. So nothing there can be written to from outside, and a slot for each
literal would be a new thing in the compiler. The name is there: the mark on a tag, `buttons.velt#Buttons:7`, and in it
`style.gap`. `packages/tune` puts values over it today, in the next picture.

**Measured of the reload** (a trial version of Velt, Linux, 4 cores, medians): a saved colour shows after 0.46 s in a small app and
0.88 s in the gallery. Two saves 60 to 95 ms apart cost 11 to 35 s. So no drag may save as it goes.

| The value stands | While it is dragged | After the save |
|---|---|---|
| In a tag: an attribute, a field of its `style`, its text | Put over that place | The reload |
| In a `const` of the same file, and a tag has that name alone (`gap={GAP}`) | Put over every such place, by the editor's reading of the file | The reload |
| In a sum, a call, a condition, another file's `const`, or in code that isn't a tag | **Not seen**; the number in the text moves, and a word beside it says "seen when saved", with the key that saves | The reload |

The last row is a limit that is told, never a guess: a wrong value on the screen is worse than a late one.

**One drag, step by step**

1. *Held.* The editor looks the place up in its reading of the text, once.
2. *Each move.* An ordinary edit in the document, and in the same event the value to the app. Only the newest waits, if the app is
   behind. No file is touched.
3. *Let go.* One step for undo. **Nothing is saved**: the value stays put over the app's until the user saves, as in any editor.
   With the setting "save when a drag ends", off without it, the file is saved once then, if it had no other changes that weren't
   saved when the drag began: those are the user's to save. "One More" and "One Less" by the keyboard never save, as they don't end at
   a moment. The setting needs two things of the editor: that an extension is told when a drag ends (step 3 of `E25-extensions.md`),
   and that it can see whether a document is saved (step 5 there). Until both are there, there is no such setting.
4. *Escape.* The old letters are back, `take` goes to the app, and nothing is saved.
5. *The user saves, and the reload comes.* The program now gives the value itself, and what was put over it goes. That may not be seen: no picture in
   between has the old value.

**When what was put over it goes.** Not at the save, and not at the first reload after it, which may be of an earlier text. It goes
when the app runs the text that has the value. Two things have to be right for that:

- *Marks count the tags of a declaration.* New code with one tag more calls the seventh the eighth. So a value belongs to a text,
  and the app keeps with each the number of the reload it is for. At a reload all are dropped in one go, and the editor sends those
  that still differ from the text which is now built, before the next picture.
- *Which text is built.* Velt tells the program that there was a swap, and not of what. **The user's save is
  never held back.** Until Velt says more, the editor waits after a save that overtakes a reload for the quiet that follows, and then
  sends everything anew. With the setting on, a drag that ends while a reload is under way waits for it before it saves.

If the text has an error, no reload comes: what was put over stays, and the panel says so.

**What we need of Velt,** most important first. Without 1 it works for a marked copy, as now; without 2 by the waiting above.

1. The place of a tag, told to the TSX runtime in `velt dev` only (velt #6652, already asked).
2. With a swap: which files it was built from, by a number made of their text, so that the program can tell its editor.
3. Two saves in quick succession no slower than one: the second loses what was kept.
4. A text between tags taken as a literal, like one in quotes: 3.5 to 7.6 s today against 0.5 to 0.9 s.

**Tests that can fail**, each without a window: 300 moves and letting go write no file, and with the setting on one, once; Escape
writes nothing; with the setting on, a drag in a file with other unsaved changes writes nothing; a tag put in above while a value is over the seventh doesn't leave it on the wrong tag; a reload of
the text before last takes nothing away; no picture between the last move and the reload has the old value.

**Decided:** letting go doesn't save by itself. A value is seen the same way saved or not, so nothing needs the save, and a file that
saves itself surprises. If trying it shows otherwise, the setting's default is turned round.

## Order

1. The trial. 2. The panel with values and colours, the app's window beside the editor. 3. Choosing by a press in the app, and the
line in the code; the caret in the code chooses in the app. 4. The preview's tab, by whichever way won. 5. The list of components.
Each is a plugin with no other way in than any plugin has. What the interface lacks for them, by reading: a panel that follows the
caret, a mark in the text with a colour or a number to drag, and a tab that shows no file.

## Step 2, the panel with values: its contract, before the code

**What it is.** A panel at the right that shows the values of the tag at the caret: numbers to drag, colours with the kit's field, switches,
words to choose from. What is changed there is changed in the open document, and seen in the running app.

**Three pieces, each of use by itself**

| | What | What one can try |
|---|---|---|
| 2a | The panel and the document, with no app | The caret in a tag shows its values; a number dragged in the panel changes in the code, and the other way round |
| 2b | The connection, and the part in the app's development runtime | Nothing by itself: two ends in one test |
| 2c | The editor starts the app, and values go there | All of it: a value dragged is seen in the app's window |

**2a, how it uses what there is.** Nothing new is asked of the interface of extensions:

- An extension for Velt in each editor: `follow` tells that the caret or the text is elsewhere, `chosen` where. It reads the file with
  `scan` of `packages/tune` when the text rests, not at each letter; until then the places move along with the text. The plugin's panel shows
  what the extension of the editor in front says.
- A value is held by `grip` as long as it is dragged or its field is open: one step for undo, Escape gives the old letters back.
- A text that `scan` isn't sure of: the values last read stay, pale and not to be changed, and a line says why.
- A value that can't be shown before a save ("The value stands", above) is shown with "seen when saved". In 2a no app runs, so nothing is said of it.
- A value that is worked out (`width={size * 2.0}`) is there too, as its text, and says why it can't be dragged.
- The caret in no tag: one calm line says that a tag's values are shown here. The panel is never empty.
- By the keyboard: every field is reached by Tab, numbers go by the arrows, and a reader hears the value's name, its value and its tag.

**The measure: how soon a changed value is answered.** It is written first, before the panel looks good, and each piece has its figures in
its pull request. 300 moves of the pointer, one for each picture at 60 a second, release build, twice; best, median, 95 % and worst.

| | From | To | The goal |
|---|---|---|---|
| M1 | The pointer's move | The editor's own picture that has the new letters and the new value in the panel | The next picture, in every move: 300 of 300 |
| M2 | The pointer's move | The first picture of the app that has the value | The first picture that the app begins after the value came, in 300 of 300; within 33.3 ms always, 16 to 17 ms in the median |
| M3 | The pointer's move, the app standing still before | The same | Drawn at once: 7.5 ms in the median |
| M4 | Undo, and redo, of a whole drag | The editor's next picture, and the app's first one after it | As M1 and M2 |

- The goal is counted in pictures; the ms are those of a screen with 60 a second. With 120 it is the same number of pictures, so half the time.
- How it is counted: each picture says which move's value it has, and a move whose value isn't in
  the next one counts as a miss. A value that a newer one replaced before the picture is none.
- M1 is a test, too, that runs each time: move, draw one picture, and the letters and the panel have it. It can fail: an answer that comes by
  way of "when the text rests" is a miss at once.
- M1 and M2 are taken also with a file of 10,000 lines, and while its colours are still being read: that is one of the three things that were left to measure.
- What it doesn't count: the time that the screen takes to show a picture. Two programs draw at beats of their own, so between the editor's picture and the
  app's up to one more beat may lie. Nobody promises that both change in the same instant.

**Not in step 2:** choosing in the app by a press (step 3), the tab (4), a file saved by itself, putting in a new value or a component.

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
