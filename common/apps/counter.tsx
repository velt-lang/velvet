// Common app: a number, one made from it, and something that is there only above two.

import { component } from "velvet";
import { say } from "./said";

export const App = component(({ signal, computed }) => {
  const count = signal(0);
  const twice = computed(() => count.value * 2);
  say("setup");
  return () => {
    say(`render ${count.value}`);
    return (
      <main>
        <p id="count">
          Count: {count.value}, twice: {twice.value}
        </p>
        {count.value > 2 && <b id="many">Many</b>}
        <button id="more" onClick={() => { count.value += 1; }}>More</button>
        <button id="three" onClick={() => { count.value += 1; count.value += 1; count.value += 1; }}>Three more</button>
        <button id="same" onClick={() => { count.value = count.value; }}>The same</button>
        <button id="zero" onClick={() => { count.value = 0; }}>Zero</button>
      </main>
    );
  };
});
