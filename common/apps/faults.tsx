// Common app: errors in a setup, a render, an effect, a computed value and a handler. The nearest `errorScope` around shows something
// else and can try again; what stands beside it goes on.

import { component } from "velvet";
import type { Define } from "velvet";
import { say } from "./said";

const Scope = component<{ id: string } & Define.Slot<"default">>(({ props, slots, errorScope }) => {
  errorScope({
    fallback: (e, retry) => (
      <p id={props.id} class="failed">
        {e.message}
        <button id={`${props.id}-again`} onClick={() => retry()}>Again</button>
      </p>
    ),
  });
  return () => <div id={props.id}>{slots.default?.()}</div>;
});

let broken = true;

/** Fails in its setup as long as `broken` says so. */
const Setup = component(() => {
  if (broken) {
    throw new Error("setup failed");
  }
  return () => <b id="mended">Mended</b>;
});

const Shelf = component<{ at: number }>(({ props, signal, computed, effect, onUnmounted }) => {
  const books = ["Solaris", "Kindred"];
  const own = signal(0);
  const book = computed(() => {
    if (props.at === 9) {
      throw new Error("computed failed");
    }
    return props.at < books.length ? books[props.at] : "";
  });
  effect(() => {
    if (props.at === 5) {
      throw new Error("effect failed");
    }
  });
  onUnmounted(() => say("shelf gone"));
  return () => {
    if (book.value === "") {
      throw new Error(`no book ${props.at}`);
    }
    return (
      <p id="shelf">
        {book.value} {own.value}
        <button id="own" onClick={() => { own.value += 1; }}>Own</button>
        <button id="throws" onClick={() => { throw new Error("handler failed"); }}>Throws</button>
        <button id="later" onClick={async () => { await Promise.resolve(); throw new Error("handler failed later"); }}>Later</button>
      </p>
    );
  };
});

export const App = component(({ signal }) => {
  broken = true;
  const at = signal(0);
  const beside = signal(0);
  return () => (
    <main>
      <Scope id="one">
        <i>before</i>
        <Setup />
      </Scope>
      <Scope id="two">
        <Shelf at={at.value} />
        <i>after</i>
      </Scope>
      <p id="beside">{beside.value}</p>
      <button id="count" onClick={() => { beside.value += 1; }}>Count</button>
      <button id="mend" onClick={() => { broken = false; }}>Mend</button>
      <button id="next" onClick={() => { at.value += 1; }}>Next</button>
      <button id="far" onClick={() => { at.value = 9; }}>Far</button>
      <button id="effect" onClick={() => { at.value = 5; }}>Effect</button>
      <button id="back" onClick={() => { at.value = 0; }}>Back</button>
    </main>
  );
});
