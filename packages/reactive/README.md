# velvet/reactive

Signals, computed values and effects: what reads a signal runs again when it changes. Everything that is made in a scope goes with it.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a page's script only from a checkout of Velvet's repository so far, tested in Chromium.

```sh
velt add velvet/reactive
```

```ts
import { computed, effect, flush, scope, signal } from "velvet/reactive";

function main() {
  const all = scope();
  all.run(() => {
    const count = signal<i64>(1);
    const twice = computed(() => count.value * 2);
    effect(() => {
      console.log(`twice is ${twice.value}`);
    });
    count.value = 5;
    flush();
  });
  all.dispose();
}
```

```text
twice is 2
twice is 10
```

Effects run after the code that is running has ended; `flush()` runs them now. An app with components gets all of this from its target
(`velvet/native`, `velvet/web`) and needs no `flush`.
