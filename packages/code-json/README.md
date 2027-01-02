# velvet/code/json

JSON for a code editor: errors, schemas, completion, hover, outline and folding, over a text and nothing else. **Not published yet** (`private: true`).

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/code/json
```

```ts
import { parseJson } from "velvet/code/json";

function main() {
  for (const e of parseJson(`{ "a": 1, "a": 2 }`).errors) {
    console.log(`${e.from}: ${e.message}`);
  }
}
```

```text
2: Duplicate object key
10: Duplicate object key
```

What is of others in it: `NOTICE`.
