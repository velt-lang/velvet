// Common app: a store belongs to the whole app (on a server to the request), not to the component that asked for it first: it goes on when that one
// ends, and sees nothing that a component provides.

import { component, defineInjectable } from "velvet";
import type { Signal } from "velvet";
import { say } from "./said";

const theme = defineInjectable<string>("theme", () => "light");

class Count {
  readonly n: Signal<number>;
  readonly theme: string;

  constructor(n: Signal<number>, theme: string) {
    this.n = n;
    this.theme = theme;
  }
}
const counts = defineInjectable<Count>("counts", ({ signal, effect, inject }) => {
  const n = signal(0);
  effect((onCleanup) => {
    const now = n.value;
    say(`store ${now}`);
    onCleanup(() => say(`store leaves ${now}`));
  });
  return new Count(n, inject(theme));
});

const Uses = component<{ id: string }>(({ props, inject, onUnmounted }) => {
  const count = inject(counts);
  const own = inject(theme);
  onUnmounted(() => say(`${props.id} gone`));
  return () => (
    <p id={props.id}>
      {count.n.value} {count.theme} {own}
      <button id={`add-${props.id}`} onClick={() => { count.n.value += 1; }}>Add</button>
    </p>
  );
});

export const App = component(({ signal, provide }) => {
  provide(theme, "dark");
  const first = signal(true);
  return () => (
    <main>
      {first.value ? <Uses key="first" id="first" /> : <Uses key="second" id="second" />}
      <button id="turn" onClick={() => { first.value = !first.value; }}>Turn</button>
    </main>
  );
});
