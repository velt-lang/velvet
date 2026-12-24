# E7: An app's settings, kept until its next start

**Status:** a proposal; no code yet. **Folder:** `packages/core`, one function in `packages/platform`. **First user:** the
player, for its look, its volume and where its window was.

## How an app writes it

```tsx
import { persist } from "velvet";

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
- `app` names the folder. It is a name and no path: letters, digits, `-`, `_`, `.` and spaces, not a dot at its beginning;
  anything else throws. A second `persist` of the same app throws, too: two would write over each other.
- The name is SignalX's: there a function that is handed what it works with has no `define` (`signal`, `computed`, `persist`).
  Its core has nothing that keeps state; its store is a package of its own, and is no model for this.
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

## The file

`<the system's folder>/<app>/settings.json`: readable, two spaces deep, the fields in the order of the defaults.

| When | What happens |
|---|---|
| there is no file, or no folder | the defaults; nothing is written until something changes |
| it can't be read as JSON (broken, half written, empty) | the defaults; before the first write it is put aside as `settings.broken.json` |
| a field is missing | its default |
| a field doesn't fit its type | its default; the file keeps the old value until the app sets that field |
| the app doesn't know a field | it stays in the file, unread: a newer version finds it again |
| it can't be written (full disk, no right) | the app goes on; one line on the error output, and another try with the next change |

**A write** reads the file again, puts in the fields that changed here, writes `settings.<process>.tmp` beside it, has the system
put that on the disk, and renames it over the first. So a crash or a power cut leaves the old file or the new one, never half of
one, and of two programs of the same app each keeps what the
other changed (a lock, which `velt/fs` has, lets one of them write at a time).

**When.** Half a second after the last change, and at the latest two seconds after the first, so that a slider that is dragged
writes a few times and not sixty a second. And when `run` is over, before it gives back. A value set to what it was, or changed
and changed back, writes nothing: what would be written is compared with what is there.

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
// The folder in which this user's programs keep their settings, in UTF-8 and without a slash at its end. It may not be there yet.
// NULL: the system names none. It belongs to the platform, until the next call.
const char *vui_settings_folder(void);
```

In `velvet-platform`: `settingsFolder(): string | null`. All three systems get it at once; Linux' and the other two's few lines can
come from here, tried only on Linux.

## Tests, and runs that nobody should notice

The folder is, in this order: `persist(app, defaults, { folder })`; the variable `VELVET_SETTINGS`; the system's.

- `VELVET_SETTINGS=none` keeps everything in memory. `scripts/env.sh` sets it, so that no test, picture or benchmark of ours reads or
  writes a person's settings, or looks otherwise because of them.
- Under `velt test` without either of the two, `persist` throws and says so: an app's own tests can't touch the folder by mistake.

## What is not in it

- **The window's place.** `run` takes `x` and `y`, but `useWindow()` doesn't say where the window is, nor whether a place from last
  time is still on a screen. The player needs both: a small task of its own, in platform and core.
- Renaming a field, or making another of it: the app reads an old name as one more field.
- Large things, or many: this is one small file that is read whole at the start. A document or a database is something else.

## The work

1. The C function on all systems, and `settingsFolder()`.
2. `packages/core/src/persist.velt` (the state and when to write) and `packages/core/src/settings-file.velt` (reading, joining,
   writing), with nothing of core's but signals.
3. The hook at the end of `run`.
4. Tests in a folder of their own, with a clock of their own: every row of the table above; two programs at once; no write without a
   change; a write that is stopped before the rename. Each with a break.

## To decide

1. **The disk.** Having the system put a file on the disk takes from under one to some tens of milliseconds: too long for a picture.
   Proposed: the write runs on another worker, except the last one, and I measure it. If the pinned Velt can't, it is written
   without that, which still leaves the old or the new file after a crash of the app, but not surely after a power cut.
2. **The throw under `velt test`** goes by a variable that `velt test` sets for itself (`VELT_TEST_FILE`). If that is too close to
   Velt's inside, only `scripts/env.sh` guards us, and an app outside of this repository isn't guarded.
3. **One name or two?** The folder is the app's name as given. Whether an app's name should come once, from `run`'s options or its
   package, is a question for later: `persist` is called before `run`.
