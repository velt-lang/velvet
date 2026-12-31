# Temporary: a small whole implementation

A page (`web/`, TypeScript) and a server (`server/`, Velt) in the form that the framework's types give, small and complete enough to have every
common app green, `fresh`, `takeover` and `early`. It is here for two reasons: it proves the common apps and their steps, and whoever writes
`packages/web`, `packages/web-ssr` or `packages/core` may take from it. Nobody uses it otherwise, and **it is deleted as soon as the packages are
green by themselves** (`common/targets.txt` has none of its lines left).

What it lacks: `watch` with what it was, `expose` on a server, portals, SVG on a server, text inputs' `debounce`, several `select`s, a head, sleep and
wake, and all care for speed. On a server its JSX makes objects and writes them, where the package's is to write straight to its output.
