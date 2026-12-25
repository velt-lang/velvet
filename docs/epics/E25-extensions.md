# E25: where extensions plug in

**Status:** a contract to be agreed on. Nothing of it is built. What it says of today is read from the code, not measured.

**In eight lines.**
1. An app's plugin (`Plugin`) adds things to the app; its editor extension (`Extension`) adds things to each text editor.
2. Each is given a host. All that it adds goes through that, and goes away with it.
3. An extension says what there is, as plain data. The editor paints it, moves it with the text, and hears the pointer.
4. Whoever is asked for something answers later, in parts, or never. The question names the version of the text.
5. No extension is called between a letter and its picture, but by a command or a drag that the user does with it.
6. What throws is caught where it is called. What is late isn't waited for.
7. All changes are ordinary edits of the document, so there is one undo.
8. It isn't a wall: code in the app's own process can hang the app. Only a process of its own can't, and this leaves room for that.

## The four questions

**What may an extension touch?** What its host has, and nothing else is promised: read the text, make edits, select and show a place, add
what the table under "New" lists. It is no longer given the `Editor` with its view, search and folds. That is a promise of the types and
not a lock: the app's own code is trusted.

**How does it go without a trace?** `EditorHost` and `PluginHost` write down each thing that is added, and take all of it away, the last
one first, each caught for itself. A question that is open is called off, an answer that still comes is dropped, a drag ends where it is.
Three things stay, and are meant to: edits in the text (undo takes them back), files it wrote, and what it began by itself without telling
the host (a timer, a process: `onEnd`). A test puts in one of each kind, takes the extension out, and compares: the same picture, and as
many listeners, marks, places, commands and asked ones as before.

**Can one that is slow or throws hold up a letter or a tab?**

| It | What happens |
|---|---|
| throws | Caught at each call, said once. After three times in a row it is switched off for this editor, and the status bar says so |
| waits (a server, a disk, another thread) | Nobody waits for it. The others' answers are shown meanwhile |
| never answers | Its question is called off after 10 s, or as soon as another one takes its place |
| calculates for long on the window's thread | The letter's picture is out already. The one after it is late. The host measures: more than 8 ms three times in ten calls, and it is switched off and named |
| never comes back from a call | **The window hangs.** Nothing in the same process can end it. That is what a process of its own is for |

A tab is shown before any extension is set up for a new editor: that happens after its first picture. A tab that was open keeps its
extensions, as now, so changing back to it calls nothing.

**Do live editing's previews fit in without a way of their own?** Yes; see "Live editing, walked through".

## What can plug in today

| What | How | What it lacks |
|---|---|---|
| Commands, keys | `PluginHost.commands`, `editor.commands.add` | A key that holds only in some place has to find that out in `when`, a function; a throw in an editor's `when` or `run` isn't caught |
| Panel | `Panel` | It is told nothing of what is in sight or chosen |
| Palette's list | `Picker` | Nothing: it answers late and in parts already. It is the model for the rest |
| Status bar | `StatusItem` | `text()` runs in each render, so at each letter. One that throws takes the whole bar with it |
| Viewer | `Viewer` | Everything but showing: `E25-more-than-text.md` |
| Languages, themes | packs, plain data | Nothing |
| Each editor | `Extension`, given the `Editor` | It can reach all, so nothing can be promised. What it adds goes only if it takes it back by itself |
| Marks | `view.addMarks` | No words to them, no pointer, nothing in the status bar |
| Room between lines | `heights.gaps`, one list | One owner: a second one overwrites the first |
| Words in a line | `lines.put(line, …)`, one list for each line | One owner, the input method. They don't move with letters typed before them in their line |
| The caret, changes, layouts | `onCursors`, `onChange`, `onArranged` | Called between a letter and its picture, and not caught: **a listener that throws leaves the edit made, the carets where they were, and later listeners untold** |

The last row is the reason for the host: today one careless extension can spoil typing. Only one extension exists (the app's palette in
place of the editor's), so changing what `setup` is given costs little now.

## New

```ts
type Extension = {
  readonly id: string;
  /** For which languages, by their ids; all without it. */
  readonly languages?: readonly string[];
  /** Once for each editor, after its first picture. */
  readonly setup: (host: EditorHost) => void;
};

/** What an extension is given of one editor. */
interface EditorHost {
  /** To read only: `version`, `uri`, `language`, `length`, `lineCount`, `line`, `slice`, `startOf`, `lineAt`, `positionAt`. */
  readonly text: ReadText;
  /** The main caret and its selection. */
  readonly chosen: Stretch;
  /** False, and nothing is done: the text is another than at `version`, or can't be written in. `joined`: more of the step before. */
  edit(edits: readonly Edit[], version: i64, joined?: bool): bool;
  select(from: i64, to: i64): void;

  /** After the picture that shows it, once however much happened: the text is another, or the carets are elsewhere. */
  follow(told: (what: Followed) => void): void;
  commands(all: readonly EditorCommand[]): void;
  /** Asked for the lines in sight and some beside them. */
  places(from: Asks<InText>): void;
  problems(from: Asks<Problem>): void;
  cards(from: Asks<Card>): void;
  offers(from: Asks<Offer>, options?: OfferOptions): void;
  /** Ask again: what the answers hang on is another, though the text isn't. */
  again(): void;

  onEnd(undo: () => void): void;
  readonly over: bool;
}
```

`PluginHost.editor(extension)` stays the one way from a plugin to the editors. `velvet-code` alone, without the workbench, has all of this.

### Asking somebody

```ts
type Asked = {
  /** The text that it is about. Places count from its start, in the text as it was then. */
  readonly uri: string;
  readonly language: string;
  readonly version: i64;
  readonly from: i64;
  readonly to: i64;
};

/** All there is by then. `more`: it goes on, and calls again. */
type Answer<T> = (all: readonly T[], more: bool) => void;

/** Gives what calls it off, or null. */
type Asks<T> = (asked: Asked, answer: Answer<T>) => (() => void) | null;
```

The same shape for all four, so it is written once (`Round`), with its tests: who was asked, for which version, what came.

| What | Asked when | An answer for an older text |
|---|---|---|
| Problems | the text rests 0.3 s | **Moved along** by the changes since, shown, and replaced by the next one |
| Places in the text | the same, and when other lines come in sight | **Moved along**; those whose own letters changed go |
| Offers at the caret | a letter of a word, a sign the provider names, or the key | **Moved along** while the caret is still in the word it was asked in, and filtered by what was typed since; else **dropped** |
| Card | the pointer rests 0.4 s, or the key | **Dropped** at any change, and when the pointer left |

- To move an answer along, the document keeps its last 200 changes as long as somebody is asked. An answer older than that is dropped.
- **Several answer.** Each has a slot of its own: a new answer takes the place of its own last one only. Lists are put together by how well
  they fit, then by the order of the extensions. What comes later never moves the row that is chosen.
- An answer is one only while nobody has asked for something newer, but for problems and places, where the last one stays till then.
- A place outside of the text is left out, and counts as a fault of who gave it.

Errors also come unasked, and for files that nobody has open: `PluginHost.problems` gives a set to put them in,
`put(uri, version, all)`, by file. The editors show those of their text, moved along as above, and the status bar counts all.

### Something in the text

```ts
type InText = {
  /** The extension's own word for it, the same one at each answer. */
  readonly id: string;
  /** The letters that it is about: a colour, a number. */
  readonly from: i64;
  readonly to: i64;
  /** Before the letters, after them, or the letters themselves. */
  readonly side: "before" | "after" | "over";
  /** A swatch. */
  readonly color?: Color;
  /** Words: a hint. */
  readonly words?: string;
  /** For who can't see it, and beside the pointer. */
  readonly label: string;
  /** It was pressed, or the key for it. A card is what it can open. */
  readonly press?: () => Card | null;
  /** Dragged so many points from where the button went down: what its letters are to be. All of one drag is one step for undo. */
  readonly drag?: (across: f64, down: f64) => string | null;
};
```

- **As wide as whole letters**: a swatch takes two cells. So a line in a font of one width stays arithmetic, and is as cheap as now.
- **It isn't in the text**: the caret steps over it, copying leaves it out, and columns are the document's.
- It is kept by its place in the document and not by line and column, so that it moves with a letter typed before it. `Lines` asks for
  those of a line when it lays that out; what an input method composes goes among them.
- **`over` takes the pointer only with the main key held**, as links do: a number stays text that can be selected. A pointer over one shows a
  line under it while the key is held.
- While one drags, the editor makes the edits, and the place grows and shrinks with its letters. Answers for places that come meanwhile wait
  for the end of the drag.

### Problems

```ts
type Problem = {
  readonly from: i64;
  readonly to: i64;
  readonly kind: "error" | "warning" | "note";
  readonly message: string;
  /** Who says so, and its number there. */
  readonly source?: string;
  readonly code?: string;
  /** Not needed: its letters are paler and have no line under them. */
  readonly unused?: bool;
};
```

A wave under the letters and a mark at the right edge (`Marks` paints both already), the message in a card, the count in the status bar, and
commands for the next one and the one before.

### Cards

```ts
type Card = {
  /** The letters it is about: it stands above or below them. */
  readonly from: i64;
  readonly to: i64;
  readonly parts: readonly CardPart[];
  /** Drawn by the extension itself, as a colour's field. Not for one in a process of its own. */
  readonly view?: () => Element;
};

type CardPart = { readonly text: string; /** Code of this language. */ readonly language?: string };
```

One card at a time, with the parts of all who answered. It is in a guard of its own, as each panel is.

### Completion

```ts
type Offer = {
  readonly label: string;
  readonly kind?: OfferKind; // "function", "field", "keyword", … : a sign beside it
  readonly detail?: string;
  /** What is put in; `label` without it. `snippet`: it has stops for Tab. */
  readonly text?: string;
  readonly snippet?: bool;
  /** What it takes the place of; the word at the caret without it. */
  readonly from?: i64;
  readonly to?: i64;
  /** What is typed to find it, and where it stands among those that fit as well. */
  readonly filter?: string;
  readonly order?: string;
  /** Made with it in the same step: an import. */
  readonly also?: readonly Edit[];
  /** More about it, asked when it is the chosen one. */
  readonly about?: (answer: Answer<CardPart>) => (() => void) | null;
};

/** `signs`: letters after which it is asked, as ".". `partial`: ask again at each letter, as not all were given. */
type OfferOptions = { readonly signs?: string; readonly partial?: bool };
```

The list opens with the first answer that has something. Typing goes on in the text all the while. No letter waits for the list: it is
filtered after the letter's picture, and shown in the next one.

### Keys that hold in some place

`Command.where`, words that all have to be true, beside `when`, which stays for the app's own:
`{ id: …, keys: …, where: ["text", "offers"] }`. The words are said by whoever has the keyboard: `text`, `offers`, `snippet`, `find`,
`readOnly`, `language:typescript`, `panel:velvet.files`, `view:<viewer>`. From the inside out: the list at the caret, the snippet, the
editor, the tab's view, the app. A command that throws is caught in the editor as it is in the app.

### What is chosen

```ts
type Chosen = {
  /** The tab's name. */
  readonly name: string;
  /** "text", or a word of the view's: "node". */
  readonly kind: string;
  /** In a text "": the place says it. */
  readonly id: string;
  readonly title: string;
  readonly place?: Stretch;
};
```

`bench.chosen`, null when nothing is. Set after the picture, once for each. A panel that reads it in its render follows it; one that
doesn't, pays nothing. `bench.reveal(chosen)` goes there.

## After the picture

`After`, one for each editor, holds what extensions are to hear. Painting starts it; it runs before the next frame is begun. If a letter came
in between that has no picture yet, it waits for that one, at most four times. All in it has 4 ms for each picture; what doesn't fit goes on
in the next one. So a letter is painted with what was known before it: places and marks move with the text at once, by arithmetic of the
editor, without the extension.

Two calls are made at once, as the user does them with the extension: a command's `run`, and `drag` and `press` of a place. They are
measured like the others.

## What it costs

| | While nobody uses it | With it |
|---|---|---|
| A letter | One look whether a list is empty, for each kind | Places and problems after the letter are moved: an addition for each |
| A picture | The same | Those in sight, found by halving |
| A line laid out | The same | Its places are cells of it |
| Out of sight | nothing | Nothing is asked. Problems are kept, as numbers |
| Another tab | nothing | Nothing: what was asked of the hidden one is called off, and asked again when it is back |

**Measured before and after**, release by Cranelift, best, median, 99 % and worst: a letter in 10,000 lines and a scrolled picture, with no
extension, and with 1,000 places of which some 50 are in sight. Aim: without one nothing dearer than now; with them at most 0.2 ms more at
the median. Changing tabs stays at 0.8 to 1.0 ms.

## Live editing, walked through

| It needs | It has |
|---|---|
| Swatches, numbers to drag | `places`, asked for what is in sight |
| The value goes to the app while one drags | `drag` is the extension's own function: it sends the value there and then, and gives the letters. No picture is waited for |
| A value typed, or brought back by undo, goes to the app | `follow`, after the letter's picture: it compares the values with those it sent last |
| A panel for what is at the caret | `bench.chosen` |
| Something chosen in the app shows its line | `bench.openAt`, which is there |
| A value in a file that no tab shows | **New:** `bench.edit(name, edits, version)`: opens the document without a tab, unsaved like any other |
| One undo | All are edits; a drag is one step. Two files at once: `Bench.together`, when something needs it |
| The app's picture in a tab | A `Viewer` whose document is "none" |
| Its process and its connection end with it | `onEnd` |

So a preview is nothing of its own here: the text has the value, and the app is one more reader of the text.

## A process of its own, one day

All that goes to an extension and comes back is plain data, but for these, each of which has a way without it: `press` and `drag` (messages
with the place's `id`; a drag then is a picture later), `Card.view`, `Panel.view` and `Viewer.view` (not for such a one), `when` (`where`
does it). The version in each question and answer is what makes it possible at all.

## The trial of the types

`OpenDocument`, `Viewer` and `View` as `E25-more-than-text.md` drafts them, and `Asks`, `Card` and `Offer` from here, were given to a
component: a document of another kind that makes its bytes on another thread, a view with a timer, an answer that comes from another
thread, a viewer with `"none"` and one with a function for its document. Built and run in debug on Linux with the pinned compiler:

| | |
|---|---|
| By themselves, `View` as an object of functions | taken, and works |
| The same, `View` as an interface and the class itself with the timer in it | taken, and works |
| In the test program of the whole app, with all its plugins and the workbench in sight | taken, and works |

So the names can be fixed as drafted, and `"text" | "none" | ((name, bytes) => …)` is asked by `===` first and called after that. The two
faults in `docs/velt-gaps.md` didn't show. They hang on what else is in a program, so each step builds the app too. Not tried: a release
build, and an `Editor` or a document inside a `signal`, which is known to fail: `Held` stays for those.


## Order

1. The host, `After`, `Round`, and what catches; the app's one extension moved over. Measured.
2. Places in the text, with a swatch and a number to drag as test extensions. Measured.
3. Problems with their marks, the count and the commands; cards.
4. Offers and the list, with a provider in the tests that answers late.
5. `where`, `bench.chosen`, `bench.edit`.
6. Tabs with a kind, `OpenDocument`, `View`: a piece of its own.

Language servers come after these, as a plugin.

## To be decided

1. **`setup` gets a host in place of the `Editor`.** Proposed: yes, now, as there is one extension. Else nothing of the four answers holds.
2. **A number is dragged with the main key held.** Proposed: yes. The other way is a small handle before each number, which moves the text.
3. **Switching off what is slow** (8 ms, three times in ten). Proposed: yes, and said in the status bar, with a command to start it again.
4. **Settings for extensions**, what a user can choose for each: not in here. It has no file yet that it could stand in.
