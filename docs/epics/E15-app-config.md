# E15 · What the system knows about an app

**Plan. Everything in these files may ship with the app. Keep passwords,
private keys and signing details out.** The signing step gets what it needs
from outside the project.

## One app, three icons on the same phone

Field Notes opens a notebook from a file or a link. It can take a picture
for a page. A developer can keep a test copy beside the store copy without
either opening the other's links. This is the whole proposed
`app.config.velt`, beside `package.velt`.

```ts
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Field Notes",
  id: "org.example.notes",
  icon: "assets/icon.png",
  category: "utility",
  opens: ["notes"],
  scheme: "fieldnotes",
  permissions: {
    camera: "Take a picture to put on the open page.",
  },

  mac: { category: "productivity" },
  windows: { icon: "assets/tile.png" },
  linux: { opens: ["notes", "md"] },
  ios: { plist: { UISupportsDocumentBrowser: true } },
  android: { manifest: { application: { allowBackup: false } } },
  web: { display: "standalone" },

  variants: {
    store: {},
    staging: {
      idSuffix: ".staging",
      nameSuffix: " (Preview)",
      schemeSuffix: "-preview",
      iconBadge: "TEST",
    },
    dev: {
      extends: "staging",
      idSuffix: ".dev",
      nameSuffix: " (Dev)",
      schemeSuffix: "-dev",
      iconBadge: "DEV",
      web: { permissions: { camera: false } },
    },
  },
};
```

| Variant | Title | Installed id | A link to page 7 | Badge |
|---|---|---|---|---|
| `store` | Field Notes | `org.example.notes` | `fieldnotes://page/7` | none |
| `staging` | Field Notes (Preview) | `org.example.notes.staging` | `fieldnotes-preview://page/7` | TEST |
| `dev` | Field Notes (Dev) | `org.example.notes.dev` | `fieldnotes-dev://page/7` | DEV |

On the web the development copy also leaves out the optional camera.
On Linux each copy opens Markdown too. A system that cannot register a
file type or link reports that in the packing plan.

An app that only needs a title and an id can stop after those two fields.
The package already gives the program's name, version and description.
The running program can read the packed name, for example
`appVariant() == "staging"`. Choosing a server or a log level from that
name belongs to the program's own settings.
