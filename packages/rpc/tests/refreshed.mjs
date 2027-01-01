// velvet/rpc's tests: in place of the page's `velvet/core`, whose `refreshLoads` is tried where it is written. It notes what it was given.

export function refreshLoads(keys) {
  globalThis.refreshed.push(keys);
}
