// Common app: a list with keys. Rows come at both ends, move, are filtered and go; each has a number of its own.

import { component } from "velvet";
import { say } from "./said";

type Item = { id: number; name: string };

const Row = component<{ item: Item; onGone: (id: number) => void }>(({ props, signal, onUnmounted }) => {
  const likes = signal(0);
  onUnmounted(() => say(`row ${props.item.id} gone`));
  return () => {
    say(`row ${props.item.id}`);
    return (
      <li id={`row-${props.item.id}`}>
        {props.item.name}: {likes.value}
        <button id={`like-${props.item.id}`} onClick={() => { likes.value += 1; }}>Like</button>
        <button id={`gone-${props.item.id}`} onClick={() => props.onGone(props.item.id)}>Gone</button>
      </li>
    );
  };
});

export const App = component(({ signal }) => {
  const items = signal<Item[]>([{ id: 1, name: "Ada" }, { id: 2, name: "Grace" }, { id: 3, name: "Edsger" }]);
  const next = signal(4);
  const only = signal("");
  const gone = (id: number) => {
    items.value = items.value.filter((x) => x.id !== id);
  };
  const made = (): Item => {
    const item: Item = { id: next.value, name: `New ${next.value}` };
    next.value += 1;
    return item;
  };
  return () => {
    const shown = items.value.filter((x) => x.name.includes(only.value));
    return (
      <main>
        <input id="only" model={() => only.value} />
        <ul id="rows">
          {shown.map((x) => <Row key={x.id} item={x} onGone={gone} />)}
        </ul>
        {shown.length === 0 && <p id="none">Nobody</p>}
        <button id="last" onClick={() => { items.value = [...items.value, made()]; }}>Last</button>
        <button id="first" onClick={() => { items.value = [made(), ...items.value]; }}>First</button>
        <button id="turn" onClick={() => { items.value = items.value.toReversed(); }}>Turn</button>
        <button id="rename" onClick={() => { items.value = items.value.map((x) => (x.id === 2 ? { id: 2, name: "Hopper" } : x)); }}>Rename</button>
        <button id="clear" onClick={() => { items.value = []; }}>Clear</button>
      </main>
    );
  };
});
