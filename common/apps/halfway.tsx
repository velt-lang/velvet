// Common app: a page that is begun while the one before still stands, with a part that fails or goes before all it asked for is there. Nobody
// waits for the rest: the page takes its place with what it has.

import { component, defineInjectable } from "velvet";
import type { Begun, Define } from "velvet";
import { ask } from "./outside";
import { say } from "./said";

const Part = component<{ of: string }>(({ props, useData, onUnmounted }) => {
  const { of } = props;
  const first = useData(() => `${of}-first`, () => ask(`${of}-first`));
  const second = useData(() => `${of}-second`, () => ask(`${of}-second`));
  onUnmounted(() => say(`${of} gone`));
  return () => {
    if (first.value === "bad") {
      throw new Error(`${of} can't be shown`);
    }
    return <p>{first.value ?? "no first"}, {second.value ?? "no second"}</p>;
  };
});

const Scope = component<Define.Slot<"default">>(({ slots, errorScope }) => {
  errorScope({ fallback: (e) => <em>{e.message}</em> });
  return () => <div>{slots.default?.()}</div>;
});

/** Its part fails; what stands around the part goes on. */
const Fails = component(() => () => <section id="fails"><Scope><Part of="a" /></Scope></section>);

/** Its part goes when its own data is there. */
const Goes = component(({ useData }) => {
  const own = useData(() => "own", () => ask("own"));
  return () => <section id="goes">{own.value ?? "no data"}{own.state !== "ready" && <Part of="b" />}</section>;
});

export const App = component(({ out, signal, effect }) => {
  const begin = out.begins();
  const now = signal<Begun[]>([]);
  const next = signal<Begun[]>([]);
  effect(() => {
    if (next.value.length > 0 && next.value[0].ready) {
      now.value = next.value;
      next.value = [];
    }
  });
  return () => (
    <main>
      {now.value.length > 0 && now.value[0]}
      <button id="to-fails" onClick={() => { next.value = [begin(<Fails />)]; }}>Fails</button>
      <button id="to-goes" onClick={() => { next.value = [begin(<Goes />)]; }}>Goes</button>
    </main>
  );
});
