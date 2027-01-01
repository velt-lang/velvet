// Common app: a load whose key is worked out anew and is the same: its question stays the one that is under way.

import { component } from "velvet";
import { ask } from "./outside";

export const App = component(({ signal, useData }) => {
  const n = signal(1);
  const seen = signal("");
  const asked: AbortSignal[] = [];
  const size = useData(() => (n.value > 5 ? "big" : "small"), ({ signal }) => {
    asked.push(signal);
    return ask(n.value > 5 ? "big" : "small");
  }, { late: true });
  return () => (
    <main>
      <p id="n">{n.value}</p>
      <p id="size">{size.match({ pending: () => "Loading", error: (e) => e.message, ready: (v) => v })}</p>
      <p id="seen">{seen.value}</p>
      <button id="six" onClick={() => { n.value = 6; }}>Six</button>
      <button id="seven" onClick={() => { n.value = 7; }}>Seven</button>
      <button id="look" onClick={() => { seen.value = asked[asked.length - 1].aborted ? "aborted" : "under way"; }}>Look</button>
    </main>
  );
});
