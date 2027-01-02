# velvet/core

What a component is, for every target: setup, props, slots, models, stores, data. It knows no tag and no screen: `velvet/native` shows components in a
window, `velvet/web` in a page and in a server's HTML.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a page's script only from a checkout of Velvet's repository so far, tested in Chromium.

An app names its target instead. This package is for components without tags of their own, which then stand on every target. In `package.velt`:
`jsx: { importSource: "velvet/core" }`.

```sh
velt add velvet/core
```

```tsx
// src/caption.velt
import { component, type Child } from "velvet/core";

type Props = { title: string; mark: () => Child };

export const Caption = component<Props>(({ props }) => () => (
  <>{props.mark()} {props.title}</>
));
```

Such a package, step by step: [Writing a package for Velvet](https://github.com/velt-lang/velvet/blob/main/docs/extending.md).
