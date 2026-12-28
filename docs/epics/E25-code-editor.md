# E25: a code editor

**Status:** being built, on `code/editor`. The list under 3 says what is there.

An editor for code of the class of Monaco, which VS Code has: `packages/code`, for any app.

```tsx
const file = new CodeDocument(text, { language: "typescript" });
<CodeEditor document={file} wordWrap label="main.ts" />
```

## 1. How it is made

| Part | Where | What it knows |
|---|---|---|
| Document | `packages/code/src/text` | Text, lines, edits, undo. Nothing of a window; any thread may have one |
| Session | `src/edit` | One editor's carets, and what typing does at each of them. Nothing of how it looks |
| View | `src/view` | Where a line is, what is at a point, painting. It lies in one of core's scrollers |
| `<CodeEditor>` | `src/code-editor.velt` | Focus, the pointer, the blinking caret |
| Grammars, themes | `packages/textmate` | VS Code's own grammars, with a regex engine for them |
| Language servers | `packages/lsp` | The protocol, for any program that wants one |
| What goes on | `packages/workbench/src/status` | Runs, builds, problems, output, messages: plain data (`Status`) and what can be done (`Does`). Nothing of a view |
| Play | `packages/workbench/src/play` | Asks before each start, starts, stops. What can be played is a plugin's: a `Runner`. What a folder says of it: [play-json.md](../play-json.md) |
| Its look | `packages/workbench/src/play-look`, `below.velt` | Reads a `Status`, calls `Does`. Another look needs nothing else changed |

- **"Live" and "Run" are two things.** Live takes in what is saved while it runs; Run is what was saved when it was started. They are
  never called by one word. Nothing is started without a yes, and only a yes ends what ran before.
- **A look is made on states that are made up**: `apps/code/src/states.velt` shows all of them in the editor's own parts.
- **Text is in blocks of about 2 KB**, not in one string and not in a piece tree: a line is found with SIMD in the one
  block that has it, and an edit writes that block anew. 59 million letters are opened in 11 ms; a letter typed costs the
  document 0.001 ms.
- **A line of ASCII in a font of one width isn't shaped.** Where its letters are is arithmetic, and their glyphs come from a table
  (`Typeface.signs`). All other lines have the system's layout, so any script works.
- **Heights cost nothing without wrapping**: folds and gaps between lines are kept, not lines. With wrapping a line counts as one row
  until it was seen, and what is in view stays where it is while the lines above it are found to be higher.
- **Nothing is rendered or laid out for a key**, unless the text grows: the view tells its elements their sizes itself.

## 2. Figures

A window of 1200 × 900 points, on an M-series Mac that others use too: `packages/code/bench`, Cranelift. CPU only, best and median in ms.

| | A letter typed and painted | Scrolled and painted |
|---|---|---|
| 1 million lines | 0.39, 0.51 | 0.76, 0.85 |
| The same, wrapped | 1.03, 1.17 | 0.95, 1.03 |
| One line of 5 million letters | 5.7, 7.0 before its scan was made faster; to be measured anew | 0.03 |

The aim is less than 1 ms for each. It isn't reached with wrapping, nor in the very long line, which is put together at each key.
Monaco's own figures aren't measured yet, so nothing here says that this one is faster.

## 3. Steps

1. ✅ Document, view, line numbers, carets, selections, wrapping.
2. In work: input. There are typing, input methods, the clipboard, the mouse, several carets and blocks. To come: VS Code's keys, commands,
   dragging text, fingers.
3. Highlighting with TextMate grammars, in the background.
4. Editing help: brackets, closing pairs, comments, folding, find and replace, minimap, snippets, sticky lines.
5. Completion, hover, errors, definitions, rename and the rest, for whoever provides them; JSON with schemas built in.
6. Language servers.
7. Two texts side by side.
8. Screen readers, high contrast, the demo `apps/code`, Monaco measured on the same files.

**Not in it:** type checkers of our own for TypeScript, CSS and HTML (language servers have them), VS Code's extensions, a debugger, a terminal, git.

**Where it ran:** macOS only so far. It has no code of one system, but Windows and Linux have other fonts and keys and need a run.

## 4. Later, not planned: plugins of others

What an app brings along itself is compiled in: an `Extension` gets the editor and adds commands, marks, widgets and effects. It is as
trusted as the app. A plugin that a user installs from somebody else is another matter, also when it is written in Velt: safe Velt keeps
a program from mistakes, but it is no wall against somebody who looks for a way through it. So:

- **Each plugin is a process of its own.** It can crash or hang without the app, and be stopped, updated and started again.
- **Typed messages with a version** go between the two. A plugin made for another version is refused, or still understood; never
  misread.
- **The app starts it and watches it**: one that doesn't answer in time, or takes too much memory, is ended, and the user is told.
- **A wall for each system** round the process: no files, no network and no other programs, but for what the user agreed to.
- **Data in, data out, and never a call within a picture.** The editor doesn't wait for a plugin: it draws what it was told last. An
  effect is described ("sparks here, in this colour") and drawn by the editor.

So that this stays possible, the `Extension` API is made of commands and plain data wherever it can be. Colours, languages and
snippets are only data, and may come from anybody now.
