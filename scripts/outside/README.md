# Packages from outside

With the framework toolchain selected, use `bash scripts/outside-test.sh --packages`.
Give it a new folder as a last argument to keep the registry, projects and logs.
The ordinary checkout trial runs separately. This trial needs the tools for native
publishing on the current host, a graphics device for the off-screen picture and
Perl with JSON::PP. It starts no registry server, and has a home of
the compiler of its own in its folder: nothing it installs lies in the user's cache afterwards, which it checks.

**The blocks of code in the packages' pages** and in `docs/framework` are compiled in the checkout trial. A page's first one is a program of its own, which
`scripts/publish-rehearsal.sh` runs. Of the others each is a part of something: `parts/` has what it takes for granted, and a line `//= <page> <n>` where the page's
n-th block goes, word by word (`parts.pl`). A block that no file there has is a fault.

`scripts/outside/pack-web.sh <new folder>` tries `velt pack web` in the same way, with `web-app`, an
app of its own: a quarter of an hour, and Chromium.

`scripts/outside/asks.sh <new folder>` tries what a package may ask of an app: `microphones`, with C of its own, wishes for the
microphone, and the app `hears` is packed with its reason, with `false` and with no word. They are counted, none is opened. A minute
or two. `LAID=1`, on Linux, is for a Velt without its own linker: then the packed app is laid out from the plan's files, and the archive isn't tried.

`--packages` publishes copies of the Velvet dependencies to a fresh directory
registry, using the workspace version, leaving out development dependencies
and building native libraries just for this host. It then installs and publishes
the caption, root label and three icon packages by version alone. The shared
`icons` package has no target. Only `icons/native` needs the window's libraries.
No path into the checkout is available to the app.

* Check the page entry, then run it in a browser without a window (`page.mjs`): its script is made of the app's files and the
  packages as installed, the caption, the kite and the page's own label are read from it, and a press makes a second kite larger.
  `$BROWSER` names the browser where it isn't found by itself.
* Check the server's HTML and the window's pixels. Both marks use the same
  five by five drawing.
* Icons by their outlines, as a set of others' would come (`outlines`, `outlines/web`, `outlines/native`): five marks of our own
  drawing as SVG path data, which between them use every command in both cases. Without a target, the reader gives the same lines for
  both cases, and the pixels covered are each shape's area, the ring's hole left out (`outline.velt`). A server writes the path into
  a picture of the page (`outline-server.velt`). A window's renderer shows it with no pixel between ink and paper at one and at two
  pixels a point, holds one picture for two marks that are the same, draws none for another colour and holds none when the window
  is gone (`outline-window.velt`). Four thousand marks are one call to draw with a picture for each
  outline, and come back after other pictures took all of the card's room and after the card was lost, a large one too (`outline-many.velt`). In the browser's page the ring is a real element of SVG, filled in the colour of the text
  around it, and larger after the press. All of it by Velvet's public names.
* Icons that are letters of a font the package brings (`glyphs`, `glyphs/web`, `glyphs/font`, `glyphs/native`). The font is made from the same five
  marks by `marks-font.velt`; the trial asks first whether the file is what that makes. The window's half tests itself by pixels: empty and in its place
  before the font is there, then the mark, sharp at two scales. An app shows it in a window (`glyph-window.velt`), writes it on a server
  (`glyph-server.velt`) and gives the file (`glyph-font.velt`). In the browser's page the file is held back until the letter's box was seen to be 20 wide; it is so after it too, and what the
  browser draws by the package's name is the ring.
* Check each file in `app/wrong` separately. Its one `// refused:` line is
  a regular expression for the error message. Every error must match it
  and name that file. A successful check, timeout or unrelated failure is red.
* Install again with only web entries and no permission for native libraries.
  The web app takes `icons` and `icons/web`. Its lock must be free of the window
  packages even when both entries are available in the registry.

`scripts/outside-test.sh --window` does the same for `docs/window.md`, an app in a window. `steps.pl` holds, for this page and for
`docs/start.md` and `docs/full-stack.md`, that the page shows every line in which a step differs from the one before, or leads to the whole file. Each step of `window/` is installed by version, checked and tested. Step 4 is walked through with its server, and once more
where that is started only after the window has said that it isn't there. Step 6 is packed for Linux, unpacked elsewhere and started on a screen in memory,
until its window is seen (`pack-window.sh`, `shown.sh`; where there is no `xvfb-run`, the trial says that it didn't start it).

Packing asks for a Velt that links for older systems. A release does; the one of `scripts/framework-toolchain.sh` doesn't. So, once, from the checkout:

```sh
scripts/outside/link-kit.sh <new folder>                      # fetches Velt's source; says the name of the compiler it makes, which stays
VELVET_TOOLCHAIN=<that name> scripts/outside-test.sh --window
```

`scripts/outside-test.sh` sets up the rest by itself. Before anything is installed or published, `start.sh` stops when a package, or a file in a folder above
the trial, names another place for packages; the public registry is denied besides. `start-test.sh` shows that, and that no server outlives the trial.

The guide for authors, `docs/extending.md`, shows the code of these packages. `perl scripts/outside/guide.pl`,
which the trial runs first, fails when a block of code there is no longer in the file it names.
