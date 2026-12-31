// Common app: a number that is typed. While one types, the text stays as it is; what is no number changes nothing, and is forgotten on leaving.

import { component } from "velvet";

export const App = component(({ signal }) => {
  const age = signal(36);
  return () => (
    <main>
      <input id="age" type="text" model={() => age.value} />
      <p id="is">{age.value}</p>
    </main>
  );
});
