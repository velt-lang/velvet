// A `<dialog modal>`: its `open` is the browser's `showModal()`, which puts it above all else, keeps the focus in it and gives it back. Only a page with
// such a tag has this in its script: transform.mjs gives it to the templates that need it.

import { owner } from "./owner";

/** `open` of a modal dialog. What it gives takes the value of each later render, and ends with the dialog. */
export function modalDialog(el: HTMLDialogElement, open: unknown): { give(open: unknown): void; end(): void } {
  const unseen = owner.within;
  let wanted: unknown, ended = false;
  const show = (): void => {
    if (ended || !wanted) return;
    // (One that a server wrote as open, or that `show()` opened, is not above the page: closed without a word, then opened as it is meant.)
    el.open = false;
    el.showModal();
  };
  const give = (now: unknown): void => {
    wanted = now;
    // Only an element that is in the page can be shown so: when what it is written in is mounted.
    if (now) unseen === null ? queueMicrotask(show) : unseen.mounted(show);
    else if (el.open) el.close();
  };
  give(open);
  // (Closed and not only taken away: that is what gives the focus back.)
  return { give, end: () => { ended = true; if (el.open) el.close(); } };
}
