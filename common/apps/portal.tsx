// Common app: content whose place in the page is elsewhere. It follows the state of the place where it is written, and goes with it.

import { component, Portal } from "velvet";

export const App = component(({ signal }) => {
  const open = signal(false);
  const n = signal(0);
  return () => (
    <main>
      <button id="open" onClick={() => { open.value = !open.value; }}>{open.value ? "Close" : "Open"}</button>
      {open.value && (
        <Portal to="#layer">
          <p id="note">Pressed {n.value}</p>
          <button id="more" onClick={() => { n.value += 1; }}>More</button>
        </Portal>
      )}
      <p id="count">{n.value}</p>
      <div id="layer">
        <b>Layer</b>
      </div>
    </main>
  );
});
