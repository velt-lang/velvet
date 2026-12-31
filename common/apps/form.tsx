// Common app: every kind of input, each bound to a value, with what is wrong said beside it.

import { component } from "velvet";

export const App = component(({ signal, computed }) => {
  const name = signal("");
  const age = signal(36);
  const about = signal("Two\nlines & <more>");
  const plan = signal("small");
  const country = signal("se");
  const news = signal(true);
  const likes = signal<string[]>(["tea"]);
  const tried = signal(false);
  const sent = signal("");
  const wrong = computed(() => (name.value.trim() === "" ? "A name, please" : ""));
  const old = computed(() => (age.value < 18 ? "Too young" : ""));
  return () => (
    <form
      id="form"
      onSubmit={(e) => {
        e.preventDefault();
        tried.value = true;
        if (wrong.value === "" && old.value === "") {
          sent.value = `${name.value.trim()}, ${age.value}`;
        }
      }}
    >
      <input id="name" model={() => name.value} />
      {tried.value && wrong.value !== "" && <p id="name-wrong">{wrong.value}</p>}
      <input id="age" type="number" model={() => age.value} />
      {tried.value && old.value !== "" && <p id="age-wrong">{old.value}</p>}
      <textarea id="about" model={() => about.value} />
      <input id="small" type="radio" name="plan" value="small" model={() => plan.value} />
      <input id="large" type="radio" name="plan" value="large" model={() => plan.value} />
      <select id="country" model={() => country.value}>
        <option value="no">Norway</option>
        <option value="se">Sweden</option>
      </select>
      <input id="news" type="checkbox" model={() => news.value} />
      <input id="tea" type="checkbox" value="tea" model={() => likes.value} />
      <input id="coffee" type="checkbox" value="coffee" model={() => likes.value} />
      <p id="all">
        {name.value}|{age.value}|{about.value.length}|{plan.value}|{country.value}|{news.value ? "news" : "none"}|{likes.value.join("+")}
      </p>
      <p id="sent">{sent.value}</p>
      <button id="send" type="submit" disabled={tried.value && (wrong.value !== "" || old.value !== "")}>Send</button>
      <button id="set" type="button" onClick={() => { name.value = "Grace"; age.value = 85; plan.value = "large"; country.value = "no"; news.value = false; likes.value = ["coffee"]; }}>Set</button>
    </form>
  );
});
