// An input's two ways to a value. Only a page with a `model` on a tag has this in its script: transform.mjs gives it to the templates that need it.

import { effect, owned, owner } from "./owner";
import { Bound, type Model } from "./props";
import { unread } from "./signal";
import { decimal } from "./view";

/** Two ways between an input and `model`, a signal or what reads one. `found`: the server wrote it, and it may have been used before the script was there. What it gives takes the one of the next render. */
export function bindModel(el: HTMLInputElement, of: Model, found: boolean): Bound {
  const model = new Bound(of);
  // A checkbox holds true or false, or is one text of a list; a radio button is one text of several.
  const box = el.type === "checkbox", one = el.type === "radio", by = owner;
  const shown = (): unknown => {
    const now = model.value;
    return one ? now === el.value : box ? (Array.isArray(now) ? now.includes(el.value) : now === true) : String(now);
  };
  const is = (): unknown => (box || one ? el.checked : el.value);
  const take = (): void => {
    const now = unread(() => model.value);
    if (one) {
      if (el.checked) model.value = el.value;
    } else if (box) model.value = !Array.isArray(now) ? el.checked : el.checked ? [...now, el.value] : now.filter((v: string) => v !== el.value);
    else if (typeof now !== "number") model.value = el.value;
    else model.value = decimal(el.value) ?? now;
  };
  const show = (): void => effect(() => {
    const now = shown();
    // While somebody types "1." into a number, the number is 1: what they typed stays.
    if (typeof unread(() => model.value) === "number" && Number(el.value) === Number(now) && el.value !== "") return;
    if (now !== is()) {
      if (box || one) el.checked = now as boolean;
      else el.value = now as string;
    }
  });
  // All that was typed and ticked is taken before any is shown: showing one radio button unticks another.
  if (found) queueMicrotask(() => { if (unread(shown) !== is()) take(); queueMicrotask(() => { if (by.active) owned(by, show); }); });
  else show();
  const on = (name: string, run: () => void): void => {
    // (Before the handlers, wherever they stand in the tag: they find the new value in the model.)
    el.addEventListener(name, run, true);
    by.onEnd(() => el.removeEventListener(name, run, true));
  };
  on(box || one || el.localName === "select" ? "change" : "input", take);
  // What is no number is forgotten when the field is left.
  on("blur", () => {
    const now = unread(() => model.value);
    if (!box && !one && typeof now === "number" && el.value !== String(now)) el.value = String(now);
  });
  return model;
}
