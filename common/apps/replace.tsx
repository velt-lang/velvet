// Common app: all of an object that is state at once, and of a `Record`: what differs is shown, what the new one hasn't goes, in one render.

import { component, replace } from "velvet";
import { say } from "./said";

type Form = { name: string; age?: number };

export const App = component(({ signal }) => {
  const form = signal<Form>({ name: "Ada", age: 36 });
  const first: Record<string, number> = { pen: 1, ink: 2 };
  const stock = signal(first);
  let renders = 0;
  const both = (): void => {
    replace(form, { name: "Bo" });
    replace(stock, { ink: 3, cap: 5 });
  };
  return () => {
    say(`render ${renders++}`);
    return (
      <main>
        <p id="who">{form.name}, {form.age ?? "of no age"}</p>
        <ul id="stock">
          {Object.keys(stock).map((name) => <li key={name}>{name} {stock[name]}</li>)}
        </ul>
        <button id="both" onClick={both}>Both</button>
        <button id="back" onClick={() => { replace(form, { name: "Ada", age: 37 }); }}>Back</button>
      </main>
    );
  };
});
