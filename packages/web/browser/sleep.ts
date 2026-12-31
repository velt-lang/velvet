// Sleep and wake: the page isn't seen any more, or is again. A page that is hidden may be ended without another word.

type Hook = () => void;
const hooks = { sleep: new Set<Hook>(), wake: new Set<Hook>() };
let asleep = false, listens = false;

function turn(to: boolean): void {
  // Several events say the same: a page that is left is hidden too.
  if (to === asleep) return;
  asleep = to;
  for (const run of [...hooks[to ? "sleep" : "wake"]]) run();
}

/** `run` at each such moment, in the order they were asked for; what it gives takes it back. */
export function onMoment(moment: "sleep" | "wake", run: Hook): Hook {
  if (!listens) {
    listens = true;
    asleep = document.hidden;
    document.addEventListener("visibilitychange", () => turn(document.hidden));
    addEventListener("pagehide", () => turn(true));
    // (Out of the browser's memory of pages; it may be shown in a tab that isn't seen.)
    addEventListener("pageshow", () => turn(document.hidden));
  }
  hooks[moment].add(run);
  return () => hooks[moment].delete(run);
}
