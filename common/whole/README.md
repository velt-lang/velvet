# Temporary: a small whole server

`server/` (Velt) is small and complete enough to have every common app green, in the form that the framework's types give. It was here before
`packages/web-ssr`, whose pages are compared with its own, and whoever writes that package or `packages/core` may take from it. Nobody uses it otherwise,
and **it is deleted as soon as nobody compares with it any more.** The page that lay beside it is `packages/web/browser` now.

What it lacks: `expose`, SVG, a head, and all care for speed. Its JSX makes objects and writes them, where the package's writes straight to its output.
