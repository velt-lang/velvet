# E25: live editing

What the editor shows in a running app before it is saved, and how. The code: `apps/code/src/live`, `packages/tune/src/live`.

## What is there

- A value of a tag (a size, a colour, a word) is put over the app's own while it is changed. No code is built for that.
- A save brings new code into the app that runs, and what its components keep stays.

## A touched number

`const WIDE = 60.0;` at the top of a file is no value of a tag: a build writes it into every function that reads it.

1. The copy that a live app is built from can ask the editor for a number: `heldByTheEditor(0, 60.0)` where the code reads `WIDE`. The app's
   own files never have that, and neither has an app that is run or given to people (`scripts/no-editor.sh`).
2. Only the number that somebody touches is made so: the pointer takes it, the pointer or the caret rested on it for 0.3 s, or it was changed.
   Moving through a file builds nothing.
3. One at a time. A newer wish takes the place of one that isn't begun.
4. It stays so when it is left, and goes back when something is built anyway. One that is changed and not saved stays until it is.
   Until then work on other threads that reads it is slower: what is held stands under the one lock that all of a module's state has.
5. Whoever pulls before it is ready sees the letters change, and the app follows once it is. Until then the line under the number is paler.
6. Only a number with a point, written out, not exported, and read by functions, classes and components alone. What another constant was
   made from, or `main` read, is seen after a save, as before.
7. The app renders all of itself anew for each new value, as nobody knows who reads it. What was made from it once stays as it was.
8. If the app can't be built so, or had to be started anew for it, that number is left alone from then on.

Not yet: colours and texts, whole numbers, exported ones.
