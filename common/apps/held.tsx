// Common app: an object of a class in a followed object. It is held as it is, with its private field and its methods, and keeps its own state in
// signals; only another object in its place is a change of the field.

import { component } from "velvet";
import type { Signal } from "velvet";
import { say } from "./said";

class Cart {
  readonly #owner: string;
  readonly #count: Signal<number>;

  constructor(owner: string, count: Signal<number>) {
    this.#owner = owner;
    this.#count = count;
  }
  put(): void {
    this.#count.value += 1;
  }
  says(): string {
    return `${this.#owner} has ${this.#count.value}`;
  }
}

export const App = component(({ signal }) => {
  const first = new Cart("Ada", signal(1));
  const second = new Cart("Grace", signal(5));
  const s = signal({ cart: first });
  return () => {
    say("render");
    return (
      <main>
        <p id="cart">{s.cart.says()}</p>
        <button id="put" onClick={() => s.cart.put()}>Put</button>
        <button id="other" onClick={() => { s.cart = second; }}>Other</button>
        <button id="which" onClick={() => say(s.cart === second ? "the second itself" : "not the second")}>Which</button>
      </main>
    );
  };
});
