// Common app: a `Record` as state is itself, as an object literal is: names come, change and go, and who walks them hears of it.

import { component } from "velvet";

export const App = component(({ signal, computed }) => {
  const first: Record<string, number> = { pen: 1, ink: 2 };
  const stock = signal(first);
  const all = computed(() => Object.keys(stock).map((name) => stock[name] ?? 0).reduce((a, b) => a + b, 0));
  return () => (
    <main>
      <ul id="stock">
        {Object.keys(stock).map((name) => <li key={name}>{name} {stock[name]}</li>)}
      </ul>
      <p id="ink">{"ink" in stock ? `ink ${stock["ink"]}` : "no ink"}</p>
      <p id="all">{all.value}</p>
      <button id="more" onClick={() => { stock["ink"] += 1; }}>More</button>
      <button id="new" onClick={() => { stock["cap"] = 5; }}>New</button>
      <button id="gone" onClick={() => { delete stock["ink"]; }}>Gone</button>
    </main>
  );
});
