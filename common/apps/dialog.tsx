// Common app: a dialog above the page. It is open from the start, also in a server's page, asks something, and is opened again.

import { component } from "velvet";

export const App = component(({ signal }) => {
  const open = signal(true);
  const name = signal("");
  const said = signal("");
  return () => (
    <main>
      <button id="ask" onClick={() => { open.value = true; }}>Ask</button>
      <p id="said">{said.value}</p>
      <dialog id="asks" modal open={open.value} onClose={() => { open.value = false; }}>
        <input id="name" model={() => name.value} />
        <button id="ok" onClick={() => { said.value = `Hello ${name.value}`; open.value = false; }}>OK</button>
        <button id="no" onClick={() => { open.value = false; }}>Cancel</button>
      </dialog>
    </main>
  );
});
