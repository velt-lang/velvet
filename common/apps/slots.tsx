// Common app: slots of all three kinds: between the tags, by name, and with a value; each with something to show when it isn't given.

import { component } from "velvet";
import type { Define } from "velvet";
import { say } from "./said";

type ListingProps = { id: string; items: string[] } & Define.Slot<"head"> & Define.Slot<"empty"> & Define.Slot<"row", string>;

const Listing = component<ListingProps>(({ props, slots }) => () => (
  <section id={props.id}>
    <h2>{slots.head?.() ?? <i>No title</i>}</h2>
    {props.items.length === 0 ? <p>{slots.empty?.() ?? "Nothing here"}</p> : <ul>{props.items.map((x) => <li key={x}>{slots.row?.(x) ?? x}</li>)}</ul>}
  </section>
));

/** What stands between its tags, twice or once. */
const Twice = component<{ id: string; on: boolean } & Define.Slot<"default">>(({ props, slots }) => () => (
  <div id={props.id}>
    {props.on && slots.default?.()}|{slots.default?.() ?? "none"}
  </div>
));

const Inner = component<{ stars: number }>(({ props, onUnmounted }) => {
  say("inner made");
  onUnmounted(() => say("inner gone"));
  return () => <u>{props.stars}</u>;
});

export const App = component(({ signal }) => {
  const names = signal<string[]>([]);
  const stars = signal(1);
  const on = signal(false);
  return () => (
    <main>
      <Listing
        id="people"
        items={names.value}
        slots={{
          head: () => <b>{names.value.length} people</b>,
          empty: () => <em>Come back later</em>,
          row: (name) => <span>{name} {"*".repeat(stars.value)}</span>,
        }}
      />
      <Listing id="empty" items={[]} />
      <Listing id="plain" items={["plain"]} />
      <Twice id="twice" on={on.value}>
        <Inner stars={stars.value} />
      </Twice>
      <Twice id="bare" on={false} />
      <button id="add" onClick={() => { names.value = [...names.value, `Ada ${names.value.length + 1}`]; }}>Add</button>
      <button id="star" onClick={() => { stars.value += 1; }}>Star</button>
      <button id="both" onClick={() => { on.value = !on.value; }}>Both</button>
    </main>
  );
});
