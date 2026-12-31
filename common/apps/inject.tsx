// Common app: what a component gives to all in it, however deep, and a store that two parts of the page share.

import { component, defineInjectable } from "velvet";
import type { Define, Signal } from "velvet";
import { say } from "./said";

type Theme = { name: string };
const theme = defineInjectable<Theme>("theme", () => ({ name: "light" }));

/** What each page has one of, and each request of a server: made when it is first asked for. */
class Basket {
  readonly things: Signal<string[]>;

  constructor(things: Signal<string[]>) {
    this.things = things;
    say("basket made");
  }

  put(thing: string): void {
    this.things.value = [...this.things.value, thing];
  }
}
const basket = defineInjectable<Basket>("basket", ({ signal }) => new Basket(signal<string[]>(["book"])));

const Shows = component<{ id: string }>(({ props, inject }) => {
  const t = inject(theme);
  return () => <i id={props.id}>{t.name}</i>;
});

const Middle = component<Define.Slot<"default">>(({ slots }) => () => <div>{slots.default?.()}</div>);

const Dark = component<Define.Slot<"default">>(({ provide, slots }) => {
  provide(theme, { name: "dark" });
  return () => <section>{slots.default?.()}</section>;
});

const Count = component(({ inject }) => {
  const b = inject(basket);
  return () => <p id="count">{b.things.value.length} things</p>;
});

const Things = component(({ inject }) => {
  const b = inject(basket);
  return () => (
    <div id="things">
      {b.things.value.join(", ")}
      <button id="put" onClick={() => b.put(`thing ${b.things.value.length + 1}`)}>Put</button>
    </div>
  );
});

export const App = component(({ signal }) => {
  const more = signal(false);
  return () => (
    <main>
      <Shows id="outside" />
      <Dark>
        <Middle>
          <Shows id="inside" />
        </Middle>
        {more.value && <Shows id="later" />}
      </Dark>
      <Shows id="after" />
      <Count />
      <Things />
      <button id="more" onClick={() => { more.value = true; }}>More</button>
    </main>
  );
});
