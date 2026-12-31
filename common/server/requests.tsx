// common: a page for many requests at once. Every value in it belongs to one request: what it was given, a signal, a store, what a component provides
// to those in it, and data that comes after an await in the middle of the page.

import { component, defineInjectable } from "velvet";
import type { Define, Signal } from "velvet";

/** One for each request, made when it is first asked for: so the first who asks is number 1 in every page. */
class Visits {
  readonly seen: Signal<number[]>;

  constructor(seen: Signal<number[]>) {
    this.seen = seen;
  }

  next(): number {
    this.seen.value = [...this.seen.value, this.seen.value.length + 1];
    return this.seen.value.length;
  }
}
const visits = defineInjectable<Visits>("visits", ({ signal }) => new Visits(signal<number[]>([])));
const who = defineInjectable<number>("who", () => -1);

const Gives = component<{ who: number } & Define.Slot<"default">>(({ props, provide, slots }) => {
  provide(who, props.who);
  return () => <div>{slots.default?.()}</div>;
});

const Shows = component<{ load: boolean }>(({ props, inject, signal, useData }) => {
  const me = inject(who);
  const n = signal(me * 10);
  const at = inject(visits).next();
  const data = useData(() => (props.load ? `data-${at}` : null), async () => {
    await sleep((1 + (me % 5)) as i64);
    return `data of ${me}`;
  });
  n.value += 1;
  return () => (
    <p>
      {at}: {me} {n.value} {data.match({ idle: () => "none", ready: (v) => v })}
    </p>
  );
});

export const Requests = component<{ who: number }>(({ props }) => () => (
  <main>
    <Gives who={props.who}>
      <Shows load={false} />
      <Shows load={true} />
      <Gives who={props.who + 1000}>
        <Shows load={true} />
      </Gives>
      <Shows load={true} />
    </Gives>
  </main>
));

/** What the page of request `n` says. */
export function wanted(n: number): string {
  const line = (at: number, me: number, data: string): string => `${at}: ${me} ${me * 10 + 1} ${data}`;
  return [
    line(1, n, "none"),
    line(2, n, `data of ${n}`),
    line(3, n + 1000, `data of ${n + 1000}`),
    line(4, n, `data of ${n}`),
  ].join("\n");
}
