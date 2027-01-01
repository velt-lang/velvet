// An input's two ways to a value. Only a page with a `model` on a tag has this in its script: transform.mjs gives it to the templates that need it.

import { effect, owned, owner, Owner } from "./owner";
import { Bound, type Model } from "./props";
import { unread } from "./signal";
import { decimal, type Later } from "./view";

declare const __DEV__: boolean;

/** What the tag furthest out was given, where components handed their own model on: only that says when a field is to write, and wants to be told of it. */
const first = (of: Model): Later & { unread?(text: string | null, says?: string): void; wasAt?(): void } => (of instanceof Bound ? first(of.of.peek()) : (of as Later));

/** Two ways between an input and `model`, a signal or what reads one. `found`: the server wrote it, and it may have been used before the script was there. What it gives takes the one of the next render. */
export function bindModel(el: HTMLInputElement, of: Model, found: boolean): Bound & { end(): void } {
  if (__DEV__ && el.type === "file") throw new Error("model: a file's input has none, a browser lets nobody set it: read its files in onChange");
  const model = new Bound(of);
  // A checkbox holds true or false, or is one text of a list; a radio button is one text of several; a select of several is a list.
  const box = el.type === "checkbox", one = el.type === "radio", select = el.localName === "select", many = select && el.multiple;
  // What is between the two ends with the field: with its component, or before it when its block goes by itself.
  const by = new Owner(owner);
  const options = <T>(f: (o: HTMLOptionElement) => T): T[] => [...(el as unknown as HTMLSelectElement).options].map(f);
  // (Of several: which of the options, one after the other. The list's own order is the program's.)
  const shown = (): unknown => {
    const now = model.value;
    return one ? now === el.value : box ? (Array.isArray(now) ? now.includes(el.value) : now === true) : many ? `${options((o) => listed(now).includes(o.value))}` : String(Array.isArray(now) ? now[0] ?? "" : now);
  };
  /** A model as the list that a select of several shows: a list is itself, one text is a list of it. (Never asked whether a text has a part.) */
  const listed = (v: unknown): unknown[] => (Array.isArray(v) ? v : [v]);
  const is = (): unknown => (box || one ? el.checked : many ? `${options((o) => o.selected)}` : el.value);
  // What `model` was given last, and whether what stands in the field is no value of its kind.
  let given = of, unreadable = false;
  const take = (): void => {
    const now = unread(() => model.value);
    if (one) {
      if (el.checked) model.value = el.value;
    } else if (box) model.value = !Array.isArray(now) ? el.checked : el.checked ? [...now, el.value] : now.filter((v: string) => v !== el.value);
    else if (many) {
      // What of the list has no option yet stays in it, after those that are chosen: it is chosen when its option comes.
      const all = options((o) => o.value), picked = options((o) => o).filter((o) => o.selected).map((o) => o.value);
      // (A model that is one text stays one: the first that is chosen, or none.)
      model.value = Array.isArray(now) ? [...picked, ...now.filter((v: string) => !all.includes(v))] : picked[0] ?? "";
    }
    // (The tag says of how many a select is, as a browser reads it: of one, a list is its first entry, and stays a list.)
    else if (typeof now !== "number") model.value = Array.isArray(now) ? [el.value] : el.value;
    else {
      const n = decimal(el.value);
      // A form's model (velvet/use) is told when what stands in the field is no number, in the browser's words where it has some, and when it is one again.
      if (n === null || unreadable) first(given).unread?.(n === null ? el.value : null, el.validationMessage || undefined);
      unreadable = n === null;
      if (n !== null) model.value = n;
    }
  };
  // An input method writes in steps, and between them the field isn't the program's to change.
  let composing = false;
  // What was typed is taken at each key, or later where the model says so (view.ts): then at the latest when the field is left, or goes. While it
  // waits the field is its writer's too: what the value becomes meanwhile is shown when the typed text has been taken, if it is still another.
  let waits = false, timer = 0;
  const put = (): void => {
    const now = shown(), value = unread(() => model.value);
    if (composing || waits) return;
    // While somebody types "1." into a number, the number is 1: what they typed stays.
    if (typeof value === "number" && Number(el.value) === Number(now) && el.value !== "") return;
    if (now !== is()) {
      if (box || one) el.checked = now as boolean;
      else if (many) options((o) => (o.selected = listed(value).includes(o.value)));
      else el.value = now as string;
    }
  };
  const show = (): void => {
    effect(put);
    if (!select) return;
    // A select's options may come later than its value, in the same render or in a later one; and one that stays may get another value.
    const late = new MutationObserver(put);
    late.observe(el, { childList: true, subtree: true, attributeFilter: ["value"] });
    by.onEnd(() => late.disconnect());
  };
  // All that was typed and ticked is taken before any is shown: showing one radio button unticks another.
  // (The taking comes before any render that could take the field away: it was asked for first. The showing may find it gone.)
  // (What was typed into a field that writes later waits there, as it would have with the script: it is taken when the field is left.)
  if (found) queueMicrotask(() => {
    if (unread(shown) !== is()) {
      first(given).wait ? (waits = true) : take();
      // A form's model (velvet/use) is told that somebody was at this field before the script came: nobody saw it left, and the form would take it for untouched.
      // (One that somebody is still in isn't left: that it is comes later, as with the script, and until then nothing is said of it.)
      if (document.activeElement !== el) first(given).wasAt?.();
    }
    queueMicrotask(() => { if (by.active) owned(by, show); });
  });
  else owned(by, show);
  const on = (name: string, run: (e: Event) => void): void => {
    // (Before the handlers, wherever they stand in the tag: they find the new value in the model.)
    el.addEventListener(name, run, true);
    by.onEnd(() => el.removeEventListener(name, run, true));
  };
  // (A timer that is still on its way finds nothing that waits.)
  const now = (): void => {
    if (waits) take();
    waits = false;
  };
  const typed = (): void => {
    waits = true;
    clearTimeout(timer);
    // (Asked at each key: a component that hands its model on may have been given another.)
    const { wait } = first(given);
    if (!wait) now();
    else if (wait > 0) timer = setTimeout(now, wait);
  };
  if (box || one || select) on("change", take);
  else {
    on("input", typed);
    on("change", now);
    // (At the key itself: a handler of Enter on the field finds the value as it was typed. `change` comes after it.)
    on("keydown", (e) => { if ((e as KeyboardEvent).key === "Enter") now(); });
    by.onEnd(now);
  }
  on("compositionstart", () => { composing = true; });
  // (What was composed is what somebody wrote last: it counts, and then it is shown as the program sees it, unless it still waits to be taken.)
  on("compositionend", () => { composing = false; typed(); if (!waits) put(); });
  // What is no number is forgotten when the field is left.
  on("blur", () => {
    const now = unread(() => model.value);
    if (!box && !one && typeof now === "number" && el.value !== String(now)) el.value = String(now);
  });
  return Object.assign(model, {
    end: () => by.end(),
    give(next: Model): void {
      // (What was typed for the model that was there is its own: taken before another one comes.)
      if (waits) now();
      Bound.prototype.give.call(model, (given = next));
    },
  });
}
