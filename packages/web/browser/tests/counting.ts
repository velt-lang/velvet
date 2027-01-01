// web (internal): a store in a file without JSX, which takes names that only some pages need: the line that gives them goes into such a file too.

import { defineInjectable, type Signal } from "velvet/core";

export const step = defineInjectable<number>("step", () => 1);
export const ended: string[] = [];

export class Counting {
  constructor(readonly count: Signal<number>, readonly seen: Signal<string>) {}
}
export const counting = defineInjectable<Counting>("counting", ({ signal, watch, inject, effect }) => {
  const count: Signal<number> = signal(0), seen: Signal<string> = signal("");
  const by = inject(step);
  watch(() => count.value, (now, before) => { seen.value = `${before}>${now} by ${by}`; });
  effect((onCleanup) => { onCleanup(() => ended.push("store")); });
  return new Counting(count, seen);
});
