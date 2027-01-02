// velvet/rpc's tests: in place of the page's `velvet/core`, whose `refreshLoads` is tried where it is written. It notes what it was given. `ownPath` is the page's own.

export function refreshLoads(keys) {
  globalThis.refreshed.push(keys);
}

export { ownPath } from "../../core/browser/own-path.ts";
