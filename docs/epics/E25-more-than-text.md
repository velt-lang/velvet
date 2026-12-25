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

1. **`OpenDocument`, an interface.** What the bench asks of anything that is open: is it changed, what would be saved (bytes), take what
   was saved as the state now, undo, redo, tell me when you change. `CodeDocument` is the first, in a thin wrapper. Saving, copies,
   questions and changed files then work for all.
2. **A tab is a name with a kind**, as `file:…` or `diff:…`, and whoever adds a kind says how it is called and what it opens. The path
   stays what files are found by.
3. **`Viewer` gets a document and gives a view with a life of its own**: made once for each tab, hidden while another is in sight, ended
   with the tab. It says which commands and words it adds while it is in sight, and takes the keyboard. The text editor is one of them.
4. **`bench.chosen`**: what is chosen in whatever is in sight, as plain data (a kind, a name, a place). Outline and inspector read it, and
   live editing needs the same.
5. **The frame last**: panels in stacks, groups above each other, a view in a window of its own. This is the most work and hinders
   nothing before it.

**When.** Two texts side by side is the first thing here that is no file, so 2 and 3 belong before it, and 1 with them. 4 comes with live
editing. 5 waits for the editor for apps and games.

**What it costs.** 1 to 3 change what is inside the workbench, and the plugins of today's app hardly at all: none has a viewer. The risk is
the change of tabs: 0.8 to 1.0 ms now, and it has to stay so, measured before and after.
