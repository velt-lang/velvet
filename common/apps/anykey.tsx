// Common app: loads whose key is any text, as one out of an address is: also a name that objects have of their own, and one with quotes in it.

import { component } from "velvet";
import { ask } from "./outside";

const Load = component<{ of: string; asks: string }>(({ props, useData }) => {
  const data = useData(() => props.of, () => ask(props.asks), { late: true });
  return () => <p>{data.match({ pending: () => "Loading", error: (e) => e.message, ready: (v) => v })}</p>;
});

export const App = component(() => () => (
  <main>
    <Load of="toString" asks="one" />
    <Load of={'x"__proto__'} asks="two" />
    <Load of="__proto__" asks="three" />
  </main>
));
