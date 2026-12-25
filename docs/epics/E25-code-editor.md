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
