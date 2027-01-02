# velvet/a11y

What a screen reader hears of an app: roles, nodes, and the changes among them as bytes, which each system's adapter reads. **An app doesn't name this package:**
`velvet/native` tells of its elements by it.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64). What reads it: on Linux it works with Orca; on Windows buttons and menus are told and no reader was tried; on macOS the system
is told of buttons, fields and tables, and VoiceOver itself wasn't tried.

```sh
velt add velvet/a11y
```

```ts
import { Reader, Sender } from "velvet/a11y";

function main() {
  const sender = new Sender();
  sender.mark(1);
  const bytes = sender.update(1, 1, (_, heard) => {
    heard.role = "button";
    heard.label = "Save";
    return true;
  });
  const reader = new Reader();
  reader.take(bytes);
  console.log(reader.text());
}
```

```text
button "Save" focused
```
