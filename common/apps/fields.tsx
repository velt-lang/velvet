// Common app: a form of `useForm` with a field of every kind: a text, a number, several lines, one of two, one of a list, a tick, and ticks that are a
// list. What is wrong stands beside its field, and the server says what it took of each. The same steps with the page's script and without it.

import { component } from "velvet";
import { useForm } from "velvet/rpc";
import { forms, joinRules } from "./lines";

export const App = component(({ signal, inject }) => {
  const joining = useForm(forms.join, { signal, inject }, {
    first: { name: "", age: 36, about: "Two\nlines & <more>", plan: "small", country: "", news: true, likes: ["tea"] },
    rules: joinRules,
  });
  return () => (
    <main>
      <form id="form" {...joining.form}>
        {/* First in the form: what a field says when it is left comes into the page on the press that leaves it, and must not move the button away from under it. */}
        <button id="send" type="submit" disabled={joining.pending}>Join</button>
        <input id="name" {...joining.field("name")} />
        <span id="name-wrong">{joining.shown("name") ?? ""}</span>
        <input id="age" type="number" {...joining.field("age")} />
        <span id="age-wrong">{joining.shown("age") ?? ""}</span>
        <textarea id="about" {...joining.field("about")} />
        <input id="small" type="radio" value="small" {...joining.field("plan")} />
        <input id="large" type="radio" value="large" {...joining.field("plan")} />
        <select id="country" {...joining.field("country")}>
          <option value="">Choose</option>
          <option value="no">Norway</option>
          <option value="se">Sweden</option>
        </select>
        <span id="country-wrong">{joining.shown("country") ?? ""}</span>
        <input id="news" type="checkbox" {...joining.field("news")} />
        <input id="tea" type="checkbox" value="tea" {...joining.field("likes")} />
        <input id="coffee" type="checkbox" value="coffee" {...joining.field("likes")} />
        <span id="likes-wrong">{joining.shown("likes") ?? ""}</span>
      </form>
      <p id="error">{joining.error?.message ?? ""}</p>
      <p id="result">{joining.result ?? ""}</p>
    </main>
  );
});
