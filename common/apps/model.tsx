// Common app: a value that a field shows and changes and its parent keeps, through one component and through two.

import { component } from "velvet";
import type { Define } from "velvet";

const Field = component<{ id: string } & Define.Model<string>>(({ props }) => () => (
  <label>
    <input id={props.id} model={() => props.model.value} />
    <button id={`${props.id}-clear`} onClick={() => { props.model.value = ""; }}>Clear</button>
  </label>
));

/** Passes the model on as it is. */
const Titled = component<{ id: string; title: string } & Define.Model<string>>(({ props }) => () => (
  <div>
    <h2>{props.title}</h2>
    <Field id={props.id} model={props.model} />
  </div>
));

export const App = component(({ signal }) => {
  const name = signal("Ada");
  const user = signal({ city: "London" });
  return () => (
    <main>
      <Field id="name" model={() => name.value} />
      <Titled id="city" title="City" model={() => user.city} />
      <p id="all">
        {name.value} of {user.city}
      </p>
      <button id="set" onClick={() => { name.value = "Grace"; user.city = "New York"; }}>Set</button>
    </main>
  );
});
