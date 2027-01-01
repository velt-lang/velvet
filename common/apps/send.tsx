// Common app: a form over a server's function: a field that is wrong, one that is right, sent, the answer there; what only the server knows said beside the
// form. The same steps with the page's script and without it.

import { component } from "velvet";
import { useForm } from "velvet/rpc";
import { bookRules, forms } from "./lines";

export const App = component(({ signal, inject }) => {
  const adding = useForm(forms.add, { signal, inject }, { first: { title: "", year: 2027 }, rules: bookRules });
  // What is wrong stands beside its field, in the same line, and is there from the start: one that came and went below a field would move the button away from
  // under the mouse that is pressing it, as leaving the field is what shows it.
  return () => (
    <main>
      <form id="form" {...adding.form}>
        <input id="title" {...adding.field("title")} />
        <span id="title-wrong">{adding.shown("title") ?? ""}</span>
        <input id="year" type="number" {...adding.field("year")} />
        <span id="year-wrong">{adding.shown("year") ?? ""}</span>
        <button id="send" type="submit" disabled={adding.pending}>Add</button>
      </form>
      <p id="error">{adding.error?.message ?? ""}</p>
      <p id="result">{adding.result === undefined ? "" : `number ${adding.result}`}</p>
    </main>
  );
});
