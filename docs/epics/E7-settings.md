# E7: An app's settings, kept until its next start

**Status:** done in core, tried on Linux; the folder's function on macOS and Windows waits for a run there. **Folder:** `packages/native`
(`persist`, `keeper`, `settings-file`), one function in `packages/platform`. **First user:** the
player, for its look, its volume and where its window was.

## How an app writes it

```tsx
import { persist } from "velvet/native";

type Look = "ember" | "ice";

export const kept = persist("hearth", {
  look: "ember" as Look,
  volume: 0.7,
  at: null as { x: f64; y: f64 } | null,
});

const Volume = component(() => () => <Slider label="Volume" max={1.0} model={() => kept.volume} />);
kept.look = "ice"; // is written by itself, half a second later
```

- `persist(app, defaults)` gives what `signal(defaults)` gives, a `SignalOf<T>`: each field is read, followed, set and bound to a
  `model` as in any object signal. There is nothing else to learn, and nothing to call for it to be kept.
- `app` names the folder. It is a name and no path: letters, digits, `-`, `_`, `.` and spaces, no dot or space at an end, and none
  that Windows keeps for itself (`CON`, `NUL`, `COM1` …). Anything else throws, on every system. A second `persist` of the same
  app throws, too: two would write over each other.
- The name is SignalX's: there a function that is handed what it works with has no `define` (`signal`, `computed`, `persist`).
  Its core has nothing that keeps state; its store is a package of its own, and is no model for this.
- `await saved()` is for a program that ends by itself and not by `run`: all that was set is in the file then.
- Made in a component or a scope, it ends with that, and writes what is left. At the top of a module it lives as long as the
  program.

**Not for secrets.** The file is plain text that every program of the same user can read. The documentation of `persist` says so
first: no passwords, no keys, no tokens.

## What can be kept

What Velt's typed JSON can: numbers, booleans, strings, unions of names, `null`, arrays, records and objects of those. Anything
else is an error of the compiler, at the call.

Each field is read by itself and checked against its type, not only against the default. Tried with the pinned Velt, on

```json
{ "look": "lava", "volume": 0.25, "count": 1.5, "at": { "x": 3, "y": 4 }, "recent": ["a"], "later": { "z": 1 } }
```

`look` ("lava" is no `Look`) and `count` (an `i64`) were their defaults, and the others as in the file. `kept.recent.push("b")` is
seen as well, as in every signal. A field is read or not as a whole: one wrong number in a list makes it the default.

`NaN` and `Infinity` are nothing that JSON has. A field with one isn't written, which is said once on the error output, and the
file keeps what it had; defaults with one are refused by `persist`. In a field that may be `null` JSON makes them that.

## The file

`<the system's folder>/<app>/settings.json`: readable, two spaces deep, the fields in the order of the defaults. Only what the app
set is in it, so a default that a newer version changes is seen by all who never touched it.

| When | What happens |
|---|---|
| there is no file, or no folder | the defaults; nothing is written until something changes |
| it can't be read as JSON (broken, half written, empty) | the defaults; before the first write it is put aside as `settings.broken.json` |
| a field is missing | its default |
| a field doesn't fit its type | its default; the file keeps the old value until the app sets that field |
| the app doesn't know a field | it stays in the file, unread: a newer version finds it again |
| it is there and can't be read (no right, another program has it for itself) | tried for a tenth of a second, then the defaults and one line on the error output; nothing takes its place. Each later write looks again, and when it can be read what changed here goes into it |
| it can't be written (full disk, no right) | the app goes on; one line on the error output, and another try with the next change |

**A write** reads the file again, puts in the fields that changed here, writes `settings.json.new` beside it, has the system put that on the
disk, and gives it the first one's name. So a crash or a power cut leaves the old file or the new one, never half of
one, and of two programs of the same app each keeps what the
other changed (a lock on `settings.lock` lets one of them write at a time). `velt/fs` has file descriptors on Linux and
macOS only, so both are platform's: `replaceFile` and `whileLocked`, over four functions in `vui.h` that each system has.

**When.** Half a second after the last change, and at the latest two seconds after the first, so that a slider that is dragged
writes a few times and not sixty a second. And when `run` is over, before it gives back. A value set to what it was, or changed
and changed back, writes nothing: what would be written is compared with what is there.

All of a write is on another worker, also having the system put it on the disk, which takes from under one to some tens of
milliseconds. On the thread that draws, a change costs 0.03 ms (`bench/persist`, Linux); 100 ms of work over there didn't hold it up.

Each field is made JSON by itself, and only when it changed: a volume beside something long costs no more than one alone. A **long
list** is better kept as one text (`paths.join("\n")`), as what is in arrays is looked through at each turn. 20,000 paths, on the thread
that draws (`bench/persist-long`, Linux):

| | as a list | as one text |
|---|---|---|
| the volume is set | 3.3 ms | 0.03 ms |
| a turn in which nothing is set | 1.1 ms | 0.004 ms |
| all of them are set | 9.2 ms | 1.7 ms |

A program that is killed loses the last half second. So does one on Windows whose user logs off: platform doesn't hear of that yet.

## The folder: one function more in `vui.h`

| | |
|---|---|
| Windows | the known folder RoamingAppData |
| macOS | Application Support in the user's Library, or in the container of an app that has one |
| Linux | `XDG_CONFIG_HOME` where that is a whole path, else `.config` in the home folder |

Velt has no such function, and code in Velt can't find it by itself: the variables of the environment don't tell macOS from Linux,
and app code never asks which system it is on. So:

```c
const char *vui_settings_folder(void);
```

In `velvet/platform`: `settingsFolder(): string | null`. It may be asked before the app begins, without a window: `persist` stands at
the top of a module.

## In a browser

The same `persist`, and the same text: what is read, checked and merged is one code (`settings-file`), and only where the text lies has two
sides, `#kept`: `kept-file` and `web/kept-page`. There it is the page's `localStorage`, under the page's path and the app's name, as several
apps may stand at one address. (Not IndexedDB: that answers later, and `persist` reads while the program's modules load.)

- A write is whole or not at all, and takes no lock. **Two tabs** are as two programs on a desktop: each changes only the fields that were set in
  it, of the same field the last write stays, and neither hears of the other. Two writes in the very same moment may lose one of them, as the
  browser runs tabs beside each other and has no lock that a page being closed could wait for.
- What isn't written yet is written **when the page is hidden**, at once: a phone ends such a page and says nothing.
- **No room** (5 MiB for each address), or a browser that **refuses**: the app goes on, its settings live until the page is closed, and the
  console says so once.
- **A private window** forgets them when it is closed. **Safari** forgets them after seven days in which it was used and nobody pressed
  anything on that page. An app that must not lose something keeps it elsewhere.

## Tests, and runs that nobody should notice

The folder is, in this order: `persist(app, defaults, { folder })`; the variable `VELVET_SETTINGS`; the system's.

- `VELVET_SETTINGS=none` keeps everything in memory. `scripts/env.sh` sets it, so that no test, picture or benchmark of ours reads or
  writes a person's settings, or looks otherwise because of them.
- Under `velt test` without either of the two everything is kept in memory, too: an app's own tests load the module that `persist`
  is at the top of, and must neither fail for it nor touch the person's folder.

## What is not in it

- **The window's place.** `run` takes `x` and `y`, but `useWindow()` doesn't say where the window is, nor whether a place from last
  time is still on a screen. The player needs both: a small task of its own, in platform and core.
- Renaming a field, or making another of it: the app reads an old name as one more field.
- Large things, or many: this is one small file that is read whole at the start. A document or a database is something else.
