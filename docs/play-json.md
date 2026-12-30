# What the editor can play

F5 plays what a folder has, and Ctrl+F5 runs it. Nothing starts without a yes, and the question shows all that would run. A folder has it
from three places:

- **Velvet's apps** are found by themselves: the package in the folder itself, and those in `apps/`, that need Velvet and have a program
  (`src/main.velt`, or the manifest's `entry`).
- **`.velvet/play.json`**, for commands, for other apps, and to say more of those that are found.
- **`.vscode/tasks.json`**, as far as it can be played here.

**Live** takes in what you save while the app runs. **Run** is the app as people get it, built from what was saved when you started it. What you
save later is in it once you restart it.

While an app is live you see values of its tags as you change them. So you do with a number at the top of a file, if it is written with a point
and not exported: `const WIDE = 60.0;`, but not `const COUNT = 8;`, which is seen after a save.

## `.velvet/play.json`

```jsonc
{
  "play": [
    { "name": "Server", "program": "node", "args": ["server.js"], "folder": "web", "before": ["Install"] },
    { "name": "Install", "program": "npm", "args": ["ci"], "folder": "web" },
    // One that is found by itself, built to run fast:
    { "name": "gallery", "build": "release" }
  ]
}
```

| Field | |
|---|---|
| `name` | Needed, and each once. The name of an app that is found changes that one |
| `kind` | `"command"` or `"velvet"`. Left out: `"command"` where there is a `program`, else `"velvet"` |
| `folder` | Where it starts, seen from the opened folder and never outside of it |
| `program` | A path (with a `/`) from `folder`, or a name that is looked for in `PATH`. One outside of the opened folder is looked at only after your yes |
| `args` | A list of texts. No shell reads them |
| `env` | More for its environment |
| `before` | Names of commands that run first, one after the other. When one fails, nothing comes after it |
| `build` | Of a Velvet app, for Run: `"development"`, or `"release"`, which builds longer and runs faster |

- **Put no key and no password into `env`**: the file is shared with everybody who has the folder.
- A name is looked for in your `PATH` first, and then where such programs are put (`~/.velt/bin`, `/opt/homebrew/bin`, `/usr/local/bin`), as
  an app that was started from the desktop has a short `PATH`. If that finds another one than you mean, say the `PATH` in `env`: then only that
  counts.
- A `PATH` in `env` may name folders of your own `PATH` and those in the opened folder. Any other isn't looked into: a program there needs its
  whole path.
- A link counts as what it leads to. A `play.json`, `tasks.json` or `package.velt` that is a link out of its folder isn't read.
- A yes for an app of Velvet's is also to each `package.local.velt` that holds for it, beside the app and in every folder above, opened or
  not: it can take the app's packages from anywhere. The question names each. If one comes, changes or goes before the build, it is asked anew.
- The packages that such a file leads to belong to the app: a yes is to their manifests too, and Restart is offered when one of them is saved.
  Where they lie outside of the app's own checkout, the question says from where they are taken. If that folder isn't opened either, it is
  looked at only after your yes, so what changes there before the build isn't asked anew.
- On Windows a `.cmd` or `.bat` can't be played yet: it runs only through a shell.
- Stop ends the program that was started, and not yet what that started itself.

## `.vscode/tasks.json`

Tasks of the types `process` and `shell` can be played, with `label`, `command`, `args`, `options.cwd`, `options.env` and `windows`. A line for the
shell goes to `/bin/sh`, or to PowerShell on Windows. `dependsOn` runs what it names first; several need `"dependsOrder": "sequence"`.
`${workspaceFolder}`, `${workspaceFolderBasename}`, `${pathSeparator}` and `${/}` are known.

Any other task is in the list with the reason why it can't be played, and the file shows it at the task. Nothing starts because a folder is
opened, whatever `runOn` says. Where both files have a name, `.velvet/play.json` counts.
