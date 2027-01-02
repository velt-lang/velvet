# velvet/threads

Which thread a long piece of work goes to: one place that chooses for all packages, so that they keep out of each other's way and of the thread
that draws.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/threads
```

```ts
import { chooseThread } from "velvet/threads";
import { spawn } from "velt/task";

async function sum(to: i64, runs: shared<Atomic<i64>>): Promise<i64> {
  let all: i64 = 0;
  for (let i: i64 = 1; i <= to; i++) {
    all += i;
  }
  runs.add(-1);
  return all;
}

async function main() {
  const { worker, runs } = chooseThread();
  console.log(await spawn(sum(1000, runs), { worker }));
}
```

```text
500500
```
