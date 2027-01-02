# velvet/session

Who is signed in: a signed cookie, and who may do what. For the pages that a server writes and for its functions (`velvet/rpc`).

**Runs on:** a server, wherever Velt does. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/session
```

```ts
import { defineSession } from "velvet/session";

// From the surroundings in an app, never from the source: at least 32 bytes of chance.
const session = defineSession<{ user: string }>({ keys: () => ["an example of a key, 32 bytes at least"] });

function main() {
  const answer = new Headers();
  session.write(answer, { user: "ann" });
  const cookie = answer.getSetCookie()[0].split(";")[0];
  const request = new Request("https://shop.example/", { headers: { cookie } });
  console.log(session.read(request)?.user ?? "nobody");
}
```

```text
ann
```

The cookie is signed and not hidden: it holds who somebody is, and no secret.
