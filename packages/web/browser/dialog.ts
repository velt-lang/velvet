// A `<dialog modal>`: its `open` is the browser's `showModal()`, which puts it above all else, keeps the focus in it and gives it back. Only a page with
// such a tag has this in its script: transform.mjs gives it to the templates that need it.

import { owner } from "velvet/reactive/page/owner";

/** `open` of a modal dialog. What it gives takes the value of each later render, and ends with the dialog. */
export function modalDialog(el: HTMLDialogElement, open: unknown): { give(open: unknown): void; end(): void } {
  const unseen = owner.within;
  let wanted: unknown, ended = false;
  const show = (): void => {
    // (Another value that is as true as the last finds it shown: nothing is done, and the focus stays where somebody put it.)
    if (ended || !wanted || el.matches(":modal")) return;
    // One that a server wrote as open, or that `show()` opened, is not above the page: closed without a word, then opened as it is meant. Whoever
    // was in one of its fields before the script came is there again. (In one that was closed there is nobody, though Firefox still names its field.)
    const had = el.open ? document.activeElement : null;
    el.open = false;
    el.showModal();
    if (el.contains(had)) (had as HTMLElement).focus();
  };
  const give = (now: unknown): void => {
    wanted = now;
    // Only an element that is in the page can be shown so: when what it is written in is mounted.
    if (now) unseen === null ? queueMicrotask(show) : unseen.mounted(show);
    else if (el.open) el.close();
  };
  // A browser tells of a closing a task after `close()`. When the program has opened the dialog again by then, that word is stale: handed to an
  // `onClose` that sets `open` false, it would close what was just opened. (On the way down: before the tag's own listeners.)
  el.addEventListener("close", (event) => { if (wanted && el.open) event.stopImmediatePropagation(); }, true);
  give(open);
  // (Closed and not only taken away: that is what gives the focus back.)
  return { give, end: () => { ended = true; if (el.open) el.close(); } };
}
