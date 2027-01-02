// Common app: a page that is begun while the one before still stands, and takes its place when its data is there; given up, failed, and asked for from a
// handler. What a router is made of.

import { component, defineInjectable } from "velvet";
import type { Begun } from "velvet";
import { ask } from "./outside";
import { say } from "./said";

const around = defineInjectable<string>("around", () => "nobody");

const Inner = component<{ of: string }>(({ props, onMounted }) => {
  onMounted(() => say(`${props.of} inner mounted`));
  return () => <i>in {props.of}</i>;
});

const Page = component<{ name: string; loads: boolean }>(({ props, inject, useData, onMounted, onUnmounted }) => {
  const who = inject(around);
  const { name } = props;
  say(`${name} setup`);
  const data = useData(() => (props.loads ? name : null), () => ask(name));
  onMounted(() => say(`${name} mounted`));
  onUnmounted(() => say(`${name} gone`));
  return () => (
    <section id={name}>
      <h1>{data.match({ idle: () => "no data", pending: () => "never seen", ready: (v) => v })}</h1>
      <p>{who}</p>
      <Inner of={name} />
    </section>
  );
});

const View = component(({ out, signal, provide, effect, errorScope }) => {
  provide(around, "the view");
  const begin = out.begins();
  const home = (): Begun => begin(<Page name="home" loads={false} />);
  const s = signal<Begun[]>([home()]);
  const next = signal<Begun[]>([]);
  const go = (to: Begun): void => {
    // What was on its way is given up.
    for (const old of next.value) {
      old.end();
    }
    next.value = [to];
  };
  effect(() => {
    if (next.value.length > 0 && next.value[0].ready) {
      s.value = next.value;
      next.value = [];
    }
  });
  errorScope({
    fallback: (e, retry) => (
      <p id="failed">
        {e.message}
        <button id="home" onClick={() => { s.value = [home()]; retry(); }}>Home</button>
      </p>
    ),
  });
  return () => (
    <div id="view">
      {s.value[0]}
      <button id="to-a" onClick={() => go(begin(<Page name="a" loads={true} />))}>a</button>
      <button id="to-b" onClick={() => go(begin(<Page name="b" loads={true} />))}>b</button>
    </div>
  );
});

export const App = component(({ signal }) => {
  const open = signal(true);
  return () => (
    <main>
      {open.value && <View />}
      <button id="close" onClick={() => { open.value = false; }}>Close</button>
    </main>
  );
});
