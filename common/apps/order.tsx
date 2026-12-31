// Common app: in which order things run. A computed value runs when it is read and something it read has changed; effects and
// renders run after the handler, once, parents first.

import { component } from "velvet";
import { say } from "./said";

const Child = component<{ n: number }>(({ props, effect, onMounted, onUpdated, onUnmounted }) => {
  say("child setup");
  effect(() => {
    say(`child effect ${props.n}`);
  });
  onMounted(() => say("child mounted"));
  onUpdated(() => say("child updated"));
  onUnmounted(() => say("child gone"));
  return () => {
    say(`child render ${props.n}`);
    return <p id="child">{props.n}</p>;
  };
});

export const App = component(({ signal, computed, effect, onCreated, onMounted, onUpdated, onUnmounted }) => {
  say("setup");
  const a = signal(1);
  const b = signal(10);
  const quiet = signal(0);
  const sum = computed(() => {
    say("sum");
    return a.value + b.value;
  });
  const big = computed(() => {
    say("big");
    return sum.value > 20;
  });
  effect((onCleanup) => {
    const n = a.value;
    say(`effect ${n}`);
    onCleanup(() => say(`cleanup ${n}`));
  });
  onCreated(() => say("created"));
  onMounted(() => say("mounted"));
  onUpdated(() => say("updated"));
  onUnmounted(() => say("gone"));
  onUnmounted(() => say("gone, asked last"));
  return () => {
    say("render");
    return (
      <main>
        <p id="sum">{sum.value}</p>
        <p id="big">{big.value ? "big" : "small"}</p>
        <button id="a" onClick={() => { a.value += 1; }}>a</button>
        <button id="b" onClick={() => { b.value += 9; }}>b</button>
        <button id="swap" onClick={() => { a.value += 1; b.value -= 1; }}>swap</button>
        <button id="read" onClick={() => { a.value += 1; say(`read ${sum.value}`); }}>read</button>
        <button id="quiet" onClick={() => { quiet.value += 1; }}>quiet</button>
        <button id="back" onClick={() => { a.value = 1; }}>back</button>
        {a.value < 5 && <Child n={a.value} />}
      </main>
    );
  };
});
