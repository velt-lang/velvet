// Common app: a computed value in a component that goes together with what the value is made from. A cleanup that reads it is told of what is there then.

import { component } from "velvet";
import type { Signal } from "velvet";
import { say } from "./said";

type User = { name: string };

const Hello = component<{ user: Signal<User | null> }>(({ props, computed, effect, onUnmounted }) => {
  const long = computed(() => {
    say(`made of ${props.user.value?.name ?? "NOTHING"}`);
    return props.user.value?.name ?? "NOTHING";
  });
  effect((onCleanup) => {
    const now = long.value;
    onCleanup(() => say(`cleanup of ${now}, now ${long.value}`));
  });
  onUnmounted(() => say(`gone, was ${long.value}`));
  return () => <p id="hello">{long.value}</p>;
});

export const App = component(({ signal }) => {
  const user = signal<User | null>(null);
  return () => (
    <main>
      {user.value !== null && <Hello user={user} />}
      <button id="in" onClick={() => { user.value = { name: "Ada" }; }}>In</button>
      <button id="out" onClick={() => { user.value = null; }}>Out</button>
    </main>
  );
});
