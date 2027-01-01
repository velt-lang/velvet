// Common app: started, ended and started again, in the same place. Nothing of the first time is there the second.

import { component } from "velvet";
import { say } from "./said";

const Clock = component<{ name: string }>(({ props, signal, effect, onMounted, onUnmounted }) => {
  const ticks = signal(0);
  effect((onCleanup) => {
    say(`${props.name} listens`);
    onCleanup(() => say(`${props.name} stops`));
  });
  onMounted(() => say(`${props.name} there`));
  onUnmounted(() => say(`${props.name} gone`));
  return () => (
    <p id={props.name}>
      {ticks.value}
      <button id={`tick-${props.name}`} onClick={() => { ticks.value += 1; }}>Tick</button>
    </p>
  );
});

export const App = component(({ signal, onUnmounted }) => {
  const second = signal(false);
  onUnmounted(() => say("app gone"));
  return () => (
    <main>
      <Clock name="a" />
      {second.value && <Clock name="b" />}
      <button id="second" onClick={() => { second.value = !second.value; }}>Second</button>
    </main>
  );
});
