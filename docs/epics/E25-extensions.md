# E25: where extensions plug in

**Status:** agreed on in its decisions (at the end); steps 1 and 2 are built (the host; places in the text). What it says of today is read from the code, not measured.

**In eight lines.**
1. An app's plugin (`Plugin`) adds things to the app; its editor extension (`Extension`) adds things to each text editor.
2. Each is given a host. All that it adds goes through that, and goes away with it.
3. An extension says what there is, as plain data. The editor paints it, moves it with the text, and hears the pointer.
4. Whoever is asked for something answers later, in parts, or never. The question names the version of the text.
5. No extension is called between a letter and its picture, but by a command or a drag that the user does with it.
   What draws over the text runs in the picture, while it moves.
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
the host (a timer, a process: `onEnd`). Nothing of a host may be kept after that: it would keep the document. In tabs that aren't shown
extensions go on, and end there too when they are switched off. A test puts in one of each kind, takes the extension out, and compares: the same picture, and as
many listeners, marks, places, commands and asked ones as before.

**Can one that is slow or throws hold up a letter or a tab?**

| It | What happens |
|---|---|
| throws | Caught at each call. After three times in a row at the same thing, whatever else of it works meanwhile, it is switched off, and the status bar says so. A command starts it again, here as below |
| edits, or selects, each time it hears of something | What it does itself isn't told to it, in no editor of the document. Two that answer each other, at once or late: after ten turns with nothing done by the user both are switched off. One alone may go on: something outside may want that |
| leaves a promise to itself, and that fails | **The app ends.** Nothing can catch it. So `host.start(async () => …)` is there for all that takes its time: what fails in it counts as a throw |
| waits (a server, a disk, another thread) | Nobody waits for it. The others' answers are shown meanwhile |
| never answers | Its question is called off after 10 s, or as soon as another one takes its place |
| calculates for long on the window's thread | The letter's picture is out already. The one after it is late. The host measures. **More than 8 ms, three times in ten seconds: it is named** in the status bar, with a command to switch it off, until a minute went without. **100 ms or more, three times in ten seconds of use: it is switched off**, and said so. Never in a debug build (a program can't see that it is one, so `VELVET_PATIENT=1` says it, or `extensionLimits`), and a call during which the computer slept or the app was behind others doesn't count |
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

/** What an extension is given of one editor: an object of functions, as Velt refuses `host.follow(() => host.edit(…))` for a method. */
type EditorHost = {
  /** To read only: `version`, `uri`, `language`, `length`, `lineCount`, `line`, `slice`, `startOf`, `lineAt`, `positionAt`. */
  readonly text: ReadText;
  /** The main caret and its selection. */
  readonly chosen: () => Selected;
  /** False, and nothing is done: the text is another than at `version`, or can't be written in. A step of its own for undo. */
  readonly edit: (edits: readonly Edit[], version: i64) => bool;
  readonly select: (from: i64, to: i64) => void;

  /** Holds these letters, to put others there again and again, as a colour's field does. All of it is one step for undo. */
  readonly grip: (from: i64, to: i64) => Grip;

  /**
   * After the picture that shows it, once however much happened: the text is another, or the carets are elsewhere. Not for its own
   * edits alone.
   */
  readonly follow: (told: (what: Followed) => void) => void;
  /** What the pointer would drag with its next press, or has taken; null: nothing. For who has to make ready for that. */
  readonly pointed: (told: (what: Pointed | null) => void) => void;
  /** What is dragged isn't seen yet where it is shown: the line under it is paler until then. */
  readonly waits: (is: bool) => void;
  /** Draws over the text. */
  readonly layer: (layer: Layer) => void;
  readonly commands: (all: readonly EditorCommand[]) => void;
  /** Asked for the lines in sight and some beside them. */
  readonly places: (from: Asks<InText>) => void;
  readonly problems: (from: Asks<Problem>) => void;
  readonly cards: (from: Asks<Card>) => void;
  readonly offers: (from: AsksOffers, options?: OfferOptions) => void;
  /** Ask again: what the answers hang on is another, though the text isn't. */
  readonly again: () => void;

  /** Begins something that takes its time; what it throws is caught. */
  readonly start: (work: () => Promise<void>) => void;
  readonly onEnd: (undo: () => void) => void;
  readonly over: () => bool;
};
```

```ts
type Followed = {
  /** The version it was told of last, and that of now. The same: only the carets are elsewhere. */
  readonly from: i64;
  readonly version: i64;
  /** All between the two, in order, its own edits too. Null: more than the document keeps. Read all of it again. */
  readonly changes: readonly Change[] | null;
  /** What was typed at the carets, letter by letter; "": it came in another way. */
  readonly typed: string;
  readonly carets: bool;
};
// (Each `Change` says by `author` which extension made it; "": the user.)

interface Grip {
  /** At once, in the call, and what the extension's places about them show then. False: somebody else changed these letters, or it is over. */
  put(text: string, shows?: { color?: Color; words?: string }): bool;
  /** As it is now. Also when the card goes, or the extension. */
  done(): void;
  /** As it was before: Escape. */
  leave(): void;
}
```

The name `settings` is kept free on both hosts. `PluginHost.editor(extension)` stays the one way from a plugin to the editors. `velvet/code` alone, without the workbench, has all of this.

### Documents, for a plugin of the app

An editor's host knows one editor. Who has to know each file once, however many tabs show it or none, asks the app:

```ts
/** `PluginHost.documents((reading) => told)`. Those that are open already are told of in the call. */
type Documents = {
  readonly opened?: (document: ReadText) => void;
  /** As `follow`: `what.changes` is null where more was changed than is kept. `typed` and `carets` say nothing here. */
  readonly changed?: (document: ReadText, what: Followed) => void;
  /** The file has the text of `version` now; the document may be further on. */
  readonly saved?: (document: ReadText, version: i64) => void;
  readonly closed?: (uri: string) => void;
};

type Reading = {
  /** Tells what wasn't told yet of that document, at once, and only to who calls. Gives the version that is told then; -1: it isn't open. */
  readonly catchUp: (uri: string) => i64;
  readonly all: () => readonly ReadText[];
};
```

- **The order** for one document: `opened`, then `changed` as often as it changes, then `saved` or `closed`. What isn't told yet comes before
  these two. Each plugin has a mark of its own up to where it was told, which moves on before the call: whoever catches up, writes in the
  document or throws within `changed` isn't told twice.
- **`changed` comes 50 ms after the first change that isn't told**, for all documents at once, and never between a letter and its picture; if that
  picture doesn't come, as in a covered window, after 200 ms. It doesn't hang on the pictures of editors, as a document may be in none.
- **Who asks a server** calls `catchUp` first, so that the server knows the text that is asked about, and takes the answer for the version that this
  gives, which may be past the one it was asked about.
- **Who gives the whole text to somebody who hears of the changes too**, as to a server that starts, calls `catchUp` before it reads the text: that is
  always the newest, and what wasn't told yet would come once more as a change. `packages/lsp` asks for the text itself when it opens a document,
  so the function that gives it has to do that; and it has to ask before it empties the changes that wait.
- **Switched off**, by hand or as it failed, or at the end of the app, a plugin hears `closed` for each, before its own `onEnd`; switched on again
  `opened` for each. So a server never has a document open twice.
- **Who throws in `changed`** has another text from then on: the next one comes with `changes: null`, so it reads all again.
- **What another program wrote** is `changed`, or `saved` where it is just what stands here. A copy that is brought back after a crash is `opened` with what is on the disk, then `changed`.
- **Not there:** another name for a file that is open. When the app can do that it is `closed` and `opened`, as its `uri` is its name.

Saving waits for none of them.

### Over the text

For what moves while one types. Built when the first such effect comes.

```ts
type Layer = {
  /** Something moves: another picture is wanted. False: it isn't painted, and asks for none. */
  readonly moves: () => bool;
  readonly paint: (on: Painting, sight: Sight) => void;
};

/** Where a letter is now, from the corner of the text; null: it isn't in sight. */
interface Sight {
  placeOf(at: i64): LinePlace | null;
  readonly lineHeight: f64;
}
```

It takes no pointer. It is the one call that is inside of a picture, so it is measured there, and it runs only while `moves` says so. What
was typed, and where, comes by `follow`: an effect begins in the picture after the letter's.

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

Errors also come unasked, and for files that nobody has open: `PluginHost.problems()` gives a set to put them in, by file (Problems, below).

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
  /** What it is, for who can't see it, without its value: that is said after it. */
  readonly label: string;
  /** It was pressed, or the command for it. (With step 3 it can give a card to open.) */
  readonly press?: () => void;
  /**
   * Dragged so far from where the button went down, in widths of a letter and in lines: what its letters are to be. All of one drag is
   * one step for undo, with what other extensions make of it. `was`: its letters when it was taken hold of; they may be others than when
   * this was answered, so count from those. With `color` or `words` it shows those from then on, until the next answer.
   */
  readonly drag?: (across: f64, down: f64, was: string) => string | { text: string; color?: Color; words?: string } | null;
  /** What `drag` gave stays: it was let go, or after the commands something else begins. */
  readonly dropped?: () => void;
};
```

- **As wide as whole letters**: a swatch takes two cells. So a line in a font of one width stays arithmetic, and is as cheap as now.
- **It isn't in the text**: the caret steps over it, copying leaves it out, and columns are the document's.
- **Lines in sight don't move by themselves.** The lines beside the sight are asked for before they come, so while one scrolls slowly none
  changes in view; and a row that comes above the sight leaves what is in it where it is. Both are tested.
- One that isn't within one line is left out, and counts as a fault. One whose own letters are changed goes, until the next answer.
- `host.kindAt(at)` says what a letter is in: "comment", "string" or "other", which it always is without a grammar, and null while nobody knows: colours come
  after the text, and only for lines in sight. No line is read for it. Who was asked for places and got null is asked again, 0.3 s after such lines
  have their colours.
- **Who can't see it** hears "Can be opened" once for a line, when the caret is at something that can; and with "Open", "One More" and "One
  Less" what it is and its letters as they are now. A line in which something is shown has its rows and letters for a screen reader, without
  what isn't in the text.
- **Nor this:** words at the end of a line don't count for how wide the text is, so they may be cut off at the edge.
- What lies outside of the lines that were asked for is left out. More than 5,000 for one question, and words with a newline or a control
  letter, are a fault.
- While letters are held, by a drag or a `grip`, all that extensions change is one step. So a grip has to be ended; and letters that are put
  back as they were take with them what others changed meanwhile.
- **Escape** gives back what was there, with all that others made of it, and what the place showed. That counts as the user's, so the
  extension hears of it by the change.
- `dropped` comes when what was dragged stays: let go, or, after the commands, once the caret is elsewhere or the text has the keyboard no
  more. Not after Escape, nor when nothing was put there, somebody else wrote there, or nobody may write any more. So who sends each value on
  knows the last one. It is told after the picture; but in the call before the text is saved (`Editor.settle()`, which the workbench calls),
  and before its editor is hidden or ends.
- A drag goes on when the text loses the keyboard: another window came in front, or a panel took it.
- A drag isn't begun where nobody may write, and is over when somebody else writes there, or nobody may any more.
- What a place shows (`color`, `words`) is seen with the letters it goes with, not with the next answer: by what `drag` gives, or
  `grip.put(text, { color })`. It stays until the next answer, and only what the place has is changed: a number gets no swatch.
- A number in a link that is pressed and not dragged opens the link.
- It is kept by its place in the document and not by line and column, so that it moves with a letter typed before it. `Lines` asks for
  those of a line when it lays that out; what an input method composes goes among them.
- **`over` takes the pointer only with the main key held**, as links do: a number stays text that can be selected. A pointer over one shows a
  line under it while the key is held.
- **By the keyboard too**: "One More" and "One Less" at the caret (VS Code's keys for the next and the last value, `mod+shift+.` and
  `mod+shift+,`) call the same `drag`, with the width of a letter for each press, and "Open" calls `press`. Presses
  after each other are one step.
- While one drags, the editor makes the edits, through a `Grip`, and the place grows and shrinks with its letters. Answers for places that come meanwhile wait
  for the end of the drag. So they do while an input method composes: nothing moves under what is being written.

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

A wave under the letters, for errors and warnings a mark at the right edge, the message in a card, the count in the status bar, and commands
for the next one and the one before.

`EditorHost.problems(asks)`, for what one text tells:

- Asked for all of it, when it has rested for 0.3 s, once after the setup, and by `again`. A tab that isn't shown asks nobody; one that is
  shown again asks at once if its text is another than at the last question. The last answer goes with the text until the next one, and a
  problem whose letters were all taken out goes at once.
- One may go over several lines. One of no letters (`from` = `to`) is seen as wide as one. One that isn't in the text is left out, and is a fault.
- Of more than 5,000 the first ones are shown. That is no fault, and all are counted.
- `unused` has paler letters only: no wave, nothing at the edge, not counted, not gone to.
- Several may say something of the same letters: all is kept, and the worst is on top.

`PluginHost.problems()`, for what is found in files, open or not:

```ts
/** One plugin's, from one source: a compiler, or a linter. It goes with the plugin. */
type FileProblems = {
  readonly put: (uri: string, version: i64 | null, all: readonly FileProblem[]) => void;
};

/** As `Problem`, but by `start` and `end`, lines and columns from 0, in place of `from` and `to`: nobody can count in a text that isn't open. */
type FileProblem = { readonly start: Position; readonly end: Position; /* kind, message, source, code, unused */ };
```

- A column counts UTF-16 units, as a language server does if nothing else was agreed. Whoever has others turns them round first.
- `put` takes the place of what the same set had for the file; an empty list takes it away.
- **`version` is a number**: that text of the open document. It is moved along by what was changed since. More than 200 changes ago, or ahead of
  the text: nothing is shown until the next one. A document that is opened again goes on with its numbers, so a late answer never fits another
  text by chance. A server that leaves the number out gets the one it was sent last, from its client.
- **`null`**: the text on the disk. That is the version that was saved last, as it was when the writing began, or the one that was read last; and it is
  moved along from there. So who types on after a save sees what the compiler said of it. Nothing is shown where the disk has none of ours: the
  file is gone, or others wrote it and nobody has decided yet.
- The `uri` is compared as it is: "file://" and the path, not encoded. Whoever has it otherwise turns it round first.
- A place beyond a line's end, or the text's, is at that end and is no fault: the file may be another by now.
- What a change took away, or made shorter, is as it was when an undo brings back the text before that, without waiting for who said it.
- Others write an open file: a list of the text on the disk that came after the file was last looked at is of the new text already, and is placed
  in that. An older one moves along.
- They hang on the document and not on an editor. So a file in two editors has them once, one in a hidden tab keeps its places, and one that is
  closed has them still, where they are by then; but not when its changes were thrown away.

The commands are VS Code's: `editor.action.marker.next` (`alt+f8`) and `.prev`, in this text, and round. `f8` does the same until there is one
for all files, as it is there. Where it goes the message is said to a screen reader too.

In the status bar: "2 errors, 1 warning" of all files, each file once. Pressed it goes to the next one here, or if there is none to the first one of
another file. Beside it the worst message at the caret, in one line: so who works by keys reads it without a card. **Not there yet:** a list of all.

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

/** Words, a newline between paragraphs; or code of a language, by its id, in the theme's colours. No Markdown. */
type CardPart = { readonly text: string; readonly language?: string };
```

- `host.cards(asks)` is asked about **one place**: `from` = `to`, the letter that the pointer has rested on for 0.4 s, or the caret by a key
  (`mod+k mod+i`, VS Code's `editor.action.showHover`). Behind a line's end there is no letter. Each answers a list, mostly of one.
- It opens with the first who has something to say. The problems there come first, the smallest one's letters are what it stands beside. What others
  say later goes in by the order of the extensions; the card stays in its place.
- It stays while the pointer is on its letters, on the card, or for 0.3 s between them; one that a key opened doesn't mind the pointer. It goes with any change of
  the text, scrolling, a press elsewhere, another tab, and Escape, which does nothing else then. An answer after that is dropped.
- While nobody has answered yet, scrolling calls the question off too. What a key asked is also called off when the caret goes elsewhere, and by
  Escape, which then still does what it otherwise does: nothing is seen yet that it could close.
- Opened by a key its words are said to a screen reader, not its code; and Tab goes into it when somebody draws in it, or
  when it has more than one sees. In there the arrows and the page keys scroll it; Tab goes on to code that is wider than it, to scroll that.
- `view` stands in a guard of its own: when it throws, one line is in its place, and that is a fault. While that extension, and no other, puts letters through a
  `grip` the card stays where it is, though its letters may move under it.
- `InText.card` opens one at once when the place is pressed, or by "Open", without anybody being asked. With `press` too, the card counts, and that is
  a fault.
- Whoever has Markdown, as a language server, breaks it into such parts. Links and headings come when somebody needs them.

A field in a card changes the text while one drags in it: its extension takes a `grip` at the first move, calls `put` at each, and `done` when
it is let go. In the same call it sends the value on, as `drag` does, so the app has it without waiting for a picture of the editor.

One card at a time, with the parts of all who answered.

### Offers (completion)

```ts
type Offer = {
  readonly label: string;
  readonly kind?: OfferKind; // "function", "field", "keyword", … : a sign beside it
  readonly detail?: string;
  /** What is put in; `label` without it. `snippet`: it has stops for Tab. */
  readonly text?: string;
  readonly snippet?: bool;
  /** What it takes the place of; the word before the caret without them. The caret is in it. */
  readonly from?: i64;
  readonly to?: i64;
  /** What the letters are compared with, and where it stands among those that fit as well. */
  readonly filter?: string;
  readonly order?: string;
  /** To be the chosen one when the list opens. */
  readonly first?: bool;
  /** Made with it in the same step: an import. */
  readonly also?: readonly Edit[];
  /** More about it, that takes its time to find out: asked when it was the chosen one for 0.1 s, and when it is taken before that. */
  readonly later?: (answer: (more: OfferMore) => void) => (() => void) | null;
  /** It was taken, and the step is closed. `again`: then all are asked once more. */
  readonly taken?: () => void;
  readonly again?: bool;
};

type OfferMore = { readonly about?: readonly CardPart[]; readonly detail?: string; readonly also?: readonly Edit[] };

type OfferAnswer = (all: readonly Offer[], more: bool, passing?: bool) => void;
type OfferOptions = { readonly signs?: string; readonly strings?: bool };
// EditorHost
readonly offers: (asks: (asked: Asked, answer: OfferAnswer) => (() => void) | null, options?: OfferOptions) => void;
```

**Who is asked, and when.** Each extension for itself: nobody waits for another. `asked.from` is where the word at the caret begins, `to` the
caret. Always after the letter's picture.

- With the first letter of a word: all. In a string only who says `strings`, in a comment nobody. A word that begins with a digit asks nobody.
- After a sign: who named it in `signs`, wherever it stands but in a comment. With the first letter of the word after it all others, too; the
  rows that are there stay.
- By the key (`ctrl+space`, and `mod+i`, on a Mac also `alt+escape`, as the first one mostly changes the keyboard's language there): all.
- Never by what is deleted, pasted or undone, by somebody else's change, in a text that is read only, at several carets that don't all have
  the same letters before them, or at more than 20. While an input method composes the list is closed: it has one of its own there.

**While one types on**, what was given is only filtered, in the letter's own picture as long as that is cheap, else in the next. So two words
say how an answer stands. `more`: I go on, and call again; nobody asks me meanwhile, and what I say is moved along with the text. `passing`: that
was all, but only for the letters that are there; then I am asked again at the next letter, and what I said stays until my new answer. Neither
of them shows a sign of waiting.

- What is deleted filters back. Past the place where the word began the list closes; so it does with the caret elsewhere, out of sight, or
  without the keyboard, and by Escape. What is still asked is called off then.
- By how well they fit, then in the order of the extensions, then by `order`, then as given. More than 5,000 of one answer are left out;
  that is no fault.
- What comes later never moves the row that is chosen, neither to another offer nor to another place on the screen. In a list that was made
  anew it is the one of the same extension with the same label, detail and text.
- Escape before anything is shown calls it off, and still does what it otherwise does.
- An offer whose place isn't at the caret is left out; one with an edit in its own place, or right behind it, is taken
  without that edit (one may end where the place begins, and goes before it: an import in a file that is empty yet). Both are faults. Who
  throws, or is switched off, takes its rows along, and the others' stay.

**Taking one**: Enter and Tab, before a snippet's stops. What is taken is always one that fits the text as it is, however fast the key
came. Where it would change nothing the list closes, and the key does what it does without one: Enter is a new line. All that goes in is one
step for undo, the user's own, and at each caret; letters of its place that aren't of the word go
only where they are the same as at the first caret. What a
listener of the document changes in that moment is of the same step; what extensions make of it comes after the picture, in steps of their own. `taken` runs when that is closed: an edit of its own is a step of its own.

**What a row says later** stands beside the list, drawn by a card's own parts. Nobody is asked twice for a row, and who is only passed by isn't
asked. Taking one never waits: its text goes in at once, and an `also` that comes later is moved along with the text and joins that step. If a
letter was typed since it is a step of its own. It is dropped after 5 s, when something was undone since, when somebody wrote in what it would
replace, and when its extension is gone. Where nothing is known yet that would go with a word that is written
already, Enter is a new line.

**The list** has 12 rows, below the word or, without room, above it, where it stays for as long as it is open. It goes along when the text is
scrolled, and the wheel goes through its rows. A row that is pressed is taken; the text keeps the keyboard all the while. A snippet's own choices (`${1|a,b|}`) are shown in it at the
stop where they are, until something else is typed; there Enter keeps what is selected, and is no new line.

**A screen reader** hears how many there are and the chosen one, with its kind and detail; then each row that one goes to. While one types only
what that comes to, after half a second. **Not there yet:** that something more is known of a row, and that the list has more rows than the twelve
that are seen.

### Keys that hold in some place

`Command.where`, words that all have to be true, beside `when`, which stays for the app's own:
`{ id: …, keys: …, where: ["text", "offers"] }`. The words are said by whoever has the keyboard: `text`, `offers`, `snippet`, `find`,
`readOnly`, `language:typescript`, `panel:velvet.files`, `view:<viewer>`. An extension may say words of its own, as `vim:normal`. Whether
one may take a letter before it is typed is open; modal editing would need that. From the inside out: the list at the caret, the snippet, the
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

## Not now, and where each will go

| What | The same `Asks`? |
|---|---|
| Definition, references | Yes: asked by a key or a press, answers are places in files. Dropped when the text is another |
| Another name for a thing in all files | Two questions: may it be, and the edits. These are in many files: `Bench.together` |
| A fix for a problem | Yes: asked for the problem at the caret, answers are a title and edits. Shown in its card |
| Format on save | A question that saving waits for, with a limit of a second; then it is saved as it is. One that fails there never hinders saving |
| Colours by meaning | Yes: for what is in sight, moved along. They go over the grammar's in `Paints` |
| Folds | Yes: for the whole text, moved along. `FoldSource` is there and has one owner |
| Signs beside the line numbers: a breakpoint, a test to run, changed lines | Yes, moved along by line. **Of many owners**: each has a column of its own, or lies on a shared one in a set order. The gutter has the folds' arrows only today |
| A row between lines: who calls this, a change's old text | Yes, moved along. **Of many owners**: `heights.gaps` becomes the sum of a list for each, in the order of the extensions; `Gap.id` says whose it is |

The last two need nothing now but that no step takes a place for one owner again.

## After the picture

`After`, one for each editor, holds what extensions are to hear. Painting starts it; it runs before the next frame is begun. If a letter came
in between that has no picture yet, it waits for that one, at most four times. All in it has a quarter of a picture's time, 4 ms
at 60 pictures a second and 2 at 120, by the shortest distance between the last ones; what doesn't fit goes on in the next one. So a letter is painted with what was known before it: places and marks move with the text at once, by arithmetic of the
editor, without the extension.

Three things aren't: a layer, which is in the picture, and two calls that are made at once, as the user does them with the extension: a
command's `run`, and `drag` and `press` of a place. They are measured like the others.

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

Each a pull request of its own, measured before and after.

1. The host, `After` and what catches; the app's one extension moved over; the troubled ones in the status bar. Measured.
2. `Round`, and places in the text, with a swatch and a number to drag as test extensions. Measured.
3. Problems with their marks, the count and the commands; cards.
4. Offers and the list, with a provider in the tests that answers late.
5. `where`, `bench.chosen`, `bench.edit`, and documents for the app's plugins.
6. Tabs with a kind, `OpenDocument`, `View`: a piece of its own.

Language servers come after these, as a plugin.

## Decided

1. `setup` gets a host in place of the `Editor`, now, as there is one extension.
2. A number is dragged with the main key held, and by the keyboard. A handle before each number would move the text.
3. What is slow is named, and switched off only at a length that no busy computer explains, as the table at the top says.
4. Settings for extensions aren't in here. They have no file yet that they could stand in.
