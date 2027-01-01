// Common app: the inputs that are neither a text nor a tick: a day, a time, a colour, a place on a range, and several of a list whose options may come later.

import { component } from "velvet";

export const App = component(({ signal }) => {
  const day = signal("2027-01-31");
  const hour = signal("08:30");
  const ink = signal("#ff0000");
  const loud = signal(3);
  const langs = signal<string[]>(["sv", "en"]);
  const all = signal(["de", "en", "sv"]);
  return () => (
    <main>
      <input id="day" type="date" model={() => day.value} />
      <input id="hour" type="time" model={() => hour.value} />
      <input id="ink" type="color" model={() => ink.value} />
      <input id="loud" type="range" min="0" max="10" model={() => loud.value} />
      <select id="langs" multiple model={() => langs.value}>
        {all.value.map((l) => <option key={l} value={l}>{l}</option>)}
      </select>
      <p id="all">
        {day.value}|{hour.value}|{ink.value}|{loud.value + 1}|{langs.value.join("+")}
      </p>
      <button id="set" onClick={() => { day.value = "2000-02-29"; hour.value = "23:59"; ink.value = "#0000ff"; loud.value = 10; langs.value = ["fi", "de"]; }}>Set</button>
      <button id="more" onClick={() => { all.value = ["de", "en", "fi", "sv"]; }}>More</button>
    </main>
  );
});
