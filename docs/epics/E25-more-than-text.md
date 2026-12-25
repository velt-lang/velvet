# E25: what in the workbench thinks of text files only

**Status:** a list, read from the code of `packages/workbench`. Nothing of it is built, and the steps at the end are a proposal.

The frame of the code editor is to carry an editor for apps and games one day: a scene with its tree, an inspector, a picture of the
running app. This says what stands in the way, by weight.

## What doesn't mind already

Plugins and what they add (`PluginHost`, `Registry`), commands and their keys, the palette's lists, the status bar, panels, themes, the
one question that the app asks (`Asked`), the locks and folders under the copies of unsaved work, and what a file on the disk was when
it was read (its sum goes by bytes).

## What thinks of text

| Where | What it takes for granted | What that prevents |
|---|---|---|
| **`OpenFiles`** | Every open thing is a `CodeDocument`: what is unsaved, saving, copies, a file that others changed, all go by it | A scene that can be changed. It would need its own saving, its own question and its own copies |
| **`Viewer`** | It gets a path and gives an element, and that is all. A file that a viewer shows is never put into `OpenFiles` | It can show, but never have anything unsaved. Closing its tab doesn't ask |
| **`Viewer`, again** | Only the tab in sight is there. Going to another tab ends the view, and coming back makes it anew | A scene loses its camera, what is chosen, and all that was loaded. For text `CodeEditor` keeps the documents of a group (`keeps`) |
| **Tabs** | A tab is the path of a file, and its name is the last part of it | A tab without a file: two texts side by side, settings, the running app, a new file without a name |
| **`Group.editor`, `Bench.editor`** | What is in sight is a text editor or nothing. Commands, the status bar, the palette and the keyboard ask it | A viewer has no commands, no keys and no words in the status bar of its own, and doesn't get the keyboard |
| **Undo** | It lives in the text's document, and the text takes its keys. The bench has no "Undo" | Undo in a scene, and one undo for a change in two files at once (a scene and its code) |
| **Panels** | A panel is told nothing about what is in sight or chosen | An inspector and an outline: each would have to ask the bench for its text editor. There is no word for "what is chosen" |
| **A place in a file** | Line, column and length (`openAt`, `Stretch`) | "Show this" for a thing in a scene, from the search or from an error |
| **Which viewer** | The first that fits takes the file | A scene file shown as a scene or as text, as the user likes |
| **The frame** | One panel at each of three sides, and groups beside each other in one row | A game editor's window: tree and inspector at once on one side, a view above another. Nothing goes into a window of its own |

Looking for a text in all files, and the palette's lines, are about text by their nature. They may stay so.

No viewer exists yet, so its interface can change without anybody noticing.

## A proposal

1. **`OpenDocument`, an interface**: what the bench asks of anything that is open. Saving, copies, questions and changed files then work for
   all. `CodeDocument` is the first.
2. **A tab is a name with a kind**, as `file:…` or `diff:…`, and whoever adds a kind says how it is called and what it opens. The path
   stays what files are found by.
3. **A view belongs to a tab, a document to its name.** Views are made by plugins (`Viewer`), and the text editor is one of them.
4. **`bench.chosen`**: what is chosen in whatever is in sight, as plain data (a kind, a name, a place). Outline and inspector read it, and
   live editing needs the same.
5. **The frame last**: panels in stacks, groups above each other, a view in a window of its own. This is the most work and hinders
   nothing before it.

**When.** 1 to 3 before two texts side by side, the first tab that is no file. 4 with live editing. 5 with the editor for apps and games.

### What has to hold

- **One document, several views.** A level shown as a scene and as text side by side is one document: a change in one is in the other in
  the same picture, and says what changed, so that nobody reads all for one letter. So where a file is text, its document stays the
  `CodeDocument`, and a scene is a view that reads the text and makes ordinary edits in it, as the plan for live editing does with
  values. Only files that are no text have documents of another kind.
- **One undo for a change in several documents.** Each document holds its own steps. The bench holds which steps of several belong
  together (`Bench.together`), and nobody else does. Undo in any of them then takes back all, if in each it is the last step; if not, it
  takes back the one here and says so. The name is taken now, the thing is built when something needs it.
- **What isn't in sight costs nothing**: no picture, no timer, no work on another thread. It is told of changes when it comes back, once.
  A view that holds much may be let go while it is hidden: it gives a small state (a camera, what is chosen, where it was scrolled to), and
  is made again from that and the document. The bench decides when, by what the views say they hold.
- **Saving never stops a picture.** The document gives its bytes by a promise, for the state it had when it was asked, and makes them on
  another thread as far as it can.
- **Another tab is there in the next picture, for all kinds.** For text it takes 0.8 to 1.0 ms now. Measured before and after, also with a
  view that was let go: that one may show its frame first and its content later, but the tab changes at once.

### The contract, a draft

```ts
/** What a file would have in it, and the state of the document that it was made from: `markSaved` takes that one, no other. */
type Written = { readonly state: i64; readonly bytes: u8[] };

/** What became another, as far as it is known. Nothing is given: all of it may be. */
type Change = {
  /** In a text: where, how much went, and how much came. */
  readonly stretch?: { readonly from: i64; readonly gone: i64; readonly came: i64 };
  /** In anything else: the names of the things that changed, came or went. */
  readonly ids?: readonly string[];
};

/** Anything that is open and can be saved. One for each name, however many tabs show it. */
interface OpenDocument {
  /** With its kind: "file:/a/b.ts". */
  readonly name: string;
  /** Another number for each state, and the old one again after an undo. */
  readonly state: i64;
  /** It isn't what was saved last. */
  readonly dirty: bool;
  /** Its file has what was here at `state`. */
  markSaved(state: i64): void;
  /** What its file would have in it now, whatever is changed until it comes. */
  bytes(): Promise<Written>;
  /** Another program has written the file: that is taken as one step, which undo takes back. Gives why it can't be; "": it is. */
  take(bytes: u8[]): Promise<string>;
  undo(): bool;
  redo(): bool;
  /** Says what changed where it can: a view of ten thousand things mustn't read them all for one. Gives what ends it. */
  onChange(fn: (change: Change) => void): () => void;
}

/** Whoever knows a kind of file or tab. */
type Viewer = {
  readonly id: string;
  /** In "Open With". */
  readonly title: string;
  /** How well it fits a name: 0, it doesn't. The highest is taken, unless the user chose another. */
  readonly fits: (name: string) => i64;
  /** "text": a `CodeDocument`. "none": there is no file, so nothing is ever unsaved. Else what makes a document of its own kind. */
  readonly document: "text" | "none" | ((name: string, bytes: u8[]) => Promise<OpenDocument>);
  /**
   * Once for each tab. `document`: null where there is no file. `state`: what `View.state` gave when an earlier one was let go; ""
   * for a new one.
   */
  readonly view: (name: string, document: OpenDocument | null, state: string) => View;
};

/** What a tab shows. */
type View = {
  readonly element: () => Element;
  /** While it is in sight. */
  readonly commands: readonly BenchCommand[];
  readonly status: readonly StatusItem[];
  /** It has the keyboard now. */
  readonly focus: () => void;
  /** In sight or not. Hidden it does nothing until it is shown again. */
  readonly shown: (now: bool) => void;
  /** Shows a place in it, as the search and an error know it. False: it has no such place. */
  readonly reveal: (place: Place) => bool;
  /** Some letters to make it again from. */
  readonly state: () => string;
  /** How much it holds, in bytes, roughly: the bench lets the largest hidden ones go first. */
  readonly holds: () => i64;
  readonly end: () => void;
};
```

**Decided.** A tab without a file (a comparison, the running app) has no document at all: whoever saves or asks then never meets one that
only pretends to be saved.

**Open.** Whether functions in such a type are copied or refused where a component is given them (`docs/velt-gaps.md`), and how a type
with "text", "none" or a function in it is written: a small trial comes before the names are fixed.

**What it costs.** 1 to 3 change what is inside the workbench, and the plugins of today's app hardly at all: none has a viewer.
