// common: a list to be timed in a page: each row a component with a number of its own and a value that all rows read. hand.js does the same by hand.

import { component } from "velvet";
import type { Signal } from "velvet";

export type Item = { id: number; title: string; likes: number };
export type Ops = { mark: (s: string) => void; tenth: () => void; swap: () => void; add: (more: Item[]) => void; clear: () => void };

const Row = component<{ item: Item; mark: Signal<string> }>(({ props, signal }) => {
  const count = signal(props.item.likes);
  return () => (
    <li class="row">
      <a href={`/items/${props.item.id}`}>{props.item.title}</a>
      <span class="mark">{props.mark.value}</span>
      <button onClick={() => { count.value += 1; }}>{count.value}</button>
    </li>
  );
});

/** `ready` is given what the test does to the list. */
export const Rows = component<{ items: Item[]; ready: (ops: Ops) => void }>(({ props, signal }) => {
  const rows = signal<Item[]>(props.items);
  const mark = signal("-");
  props.ready({
    mark: (s) => {
      mark.value = s;
    },
    tenth: () => {
      rows.value = rows.value.map((r, i) => (i % 10 === 0 ? { id: r.id, title: `${r.title} !`, likes: r.likes } : r));
    },
    swap: () => {
      const all = [...rows.value];
      const last = all.length - 2;
      const one = all[1];
      all[1] = all[last];
      all[last] = one;
      rows.value = all;
    },
    add: (more) => {
      rows.value = [...rows.value, ...more];
    },
    clear: () => {
      rows.value = [];
    },
  });
  return () => (
    <section>
      <p>{rows.value.length} rows</p>
      <ul>{rows.value.map((r) => <Row key={r.id} item={r} mark={mark} />)}</ul>
    </section>
  );
});
