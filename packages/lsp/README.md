# velvet/lsp

A client for language servers, by the Language Server Protocol 3.17, for any editor: it starts a server, tells it of the documents and answers with types. **Not published yet** (`private: true`).

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64), where the server is a program.

```sh
velt add velvet/lsp
```

```ts
import { pathToUri, Session } from "velvet/lsp";

async function main() {
  const session = new Session({
    server: { program: "velt", args: ["lsp"] },
    onState: (state, why) => console.log(state, why),
  });
  session.open(pathToUri("/work/main.velt"), "velt", () => "function main() {}\n");
  await session.stop();
}
```
