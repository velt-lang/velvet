# velvet/app

What a system knows about an app: its name, icon, category and what it may do, in `app.config.velt` beside `package.velt`, which is read as data where the app
is packed. No program takes the packer in.

**Runs on:** an app's own half wherever Velt does, tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64). It packs for Linux (tried on clean systems), and on Windows and macOS our own
apps were packed and start; nothing is signed. A project that has this package has the command for it, `velt pack`.

```sh
velt add --dev velvet/app
```

```ts
// app.config.velt
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Counter",
  id: "com.example.Counter",
  category: "utility",
};
```

All of its fields: [E15, an app's config](https://github.com/velt-lang/velvet/blob/main/docs/epics/E15-app-config.md).
