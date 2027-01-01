# The common apps in a window

What a window needs to run them, off the screen. **`src/jsx-runtime.velt` is a test's:** it gives a few of HTML's tags a meaning in a window, so that one
source runs everywhere. No tag in it is promised to anybody.

`src/lib.velt` gives the framework's form of a context to today's `velvet/native`. It becomes shorter with every name that `velvet/native` hands on from
`velvet/core`, and is one line at the end: `export * from "velvet/native"`.

`common/targets.txt` has `native`; `scripts/quick.sh native` runs it, with the server of the apps' functions beside it (`common/run/beside.mjs`): an app that calls one
(`calls`) asks over the network, as an app on somebody's machine does. A step of it is over when its tree is shown, or wrong after ten seconds.
