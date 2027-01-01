// Common app: a signal is a signal, whoever made it: a component, its parent or the app's store. Each is given to the same component, to be shown and changed.

import { component, defineInjectable } from "velvet";
import type { Define, Signal } from "velvet";

const COUNT = defineInjectable("count", ({ signal }) => ({ count: signal(1) }));

const Shows = component<{ id: string; of: Signal<number> }>(({ props }) => () => (
  <p id={props.id}>{props.of.value}</p>
));

const Adds = component<{ id: string } & Define.Model<number>>(({ props }) => () => (
  <button id={props.id} onClick={() => { props.model.value += 1; }}>Add to {props.model.value}</button>
));

export const App = component(({ signal, inject }) => {
  const own = signal(10);
  const { count } = inject(COUNT);
  return () => (
    <main>
      <Shows id="own" of={own} />
      <Shows id="store" of={count} />
      <Adds id="add-own" model={own} />
      <Adds id="add-store" model={count} />
    </main>
  );
});
