// Common app: a field whose value is written when it is left, or at Enter, and not at each key; beside one that is written at each.

import { component, trimmed, whenLeft } from "velvet";

export const App = component(({ signal }) => {
  const name = signal("Ada");
  const city = signal("London");
  return () => (
    <main>
      <input id="name" model={whenLeft(trimmed(name))} />
      <input id="city" model={() => city.value} />
      <p id="all">
        {name.value} of {city.value}
      </p>
      <button id="set" onClick={() => { name.value = "Grace"; }}>Set</button>
    </main>
  );
});
