// web: `model` on the kinds of input beyond a text and a tick: a select of several, a date, a time, a range, a colour; and what is left alone.
// (A file's input has no model: a browser lets nobody set it. Its files are read in `onChange`.)

import { hydrate, Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

const chosen = (root: Element): string[] => [...root.querySelectorAll("option")].filter((o) => o.selected).map((o) => o.value);
/** What somebody does to a field: its value, then the events that a browser sends. */
function typed(el: HTMLInputElement, text: string): void {
  el.value = text;
  el.dispatchEvent(new Event("input"));
  el.dispatchEvent(new Event("change"));
}
/** Chooses or drops one option, as a press with Ctrl does. */
function toggled(root: Element, value: string): void {
  const option = [...root.querySelectorAll("option")].find((o) => o.value === value)!;
  option.selected = !option.selected;
  option.closest("select")!.dispatchEvent(new Event("change"));
}

test("a select of several holds the list of those that are chosen, both ways", async (root) => {
  const likes = new Signal(["b"]);
  const end = await shown(component(() => () => (
    <select multiple model={likes}><option value="a">A</option><option value="b">B</option><option value="c, d">C</option></select>
  )), root);
  same(chosen(root), ["b"]);
  toggled(root, "c, d");
  same(likes.peek(), ["b", "c, d"]);
  toggled(root, "b");
  same(likes.peek(), ["c, d"]);
  likes.value = ["a", "b"];
  await settled();
  same(chosen(root), ["a", "b"]);
  // (A list that reads the same with commas is another one.)
  likes.value = ["c", "d"];
  await settled();
  same(chosen(root), []);
  likes.value = [];
  toggled(root, "a");
  same(likes.peek(), ["a"]);
  end();
});

test("options that come after the value are chosen when they come", async (root) => {
  const one = new Signal("se"), many = new Signal(["no", "dk"]), all = new Signal<string[]>([]);
  const end = await shown(component(() => () => (
    <p>
      <select id="one" model={one}>{all.value.map((c) => <option key={c} value={c}>{c}</option>)}</select>
      <select id="many" multiple model={many}>{all.value.map((c) => <option key={c} value={c}>{c}</option>)}</select>
    </p>
  )), root);
  const at = (id: string): Element => root.querySelector(`#${id}`)!;
  all.value = ["dk", "no", "se"];
  await settled();
  same([chosen(at("one")), chosen(at("many")), one.peek(), many.peek()], [["se"], ["dk", "no"], "se", ["no", "dk"]]);
  // What somebody chose stays when more of them come.
  toggled(at("many"), "se");
  all.value = ["dk", "fi", "no", "se"];
  await settled();
  same([chosen(at("one")), chosen(at("many"))], [["se"], ["dk", "no", "se"]]);
  end();
});

test("what of a list has no option yet stays in it when somebody chooses, and is chosen when its option comes", async (root) => {
  const many = new Signal(["fi", "de"]), all = new Signal(["de", "en"]);
  const end = await shown(component(() => () => (
    <select multiple model={many}>{all.value.map((c) => <option key={c} value={c}>{c}</option>)}</select>
  )), root);
  toggled(root, "en");
  same(many.peek(), ["de", "en", "fi"]);
  toggled(root, "de");
  same(many.peek(), ["en", "fi"]);
  all.value = ["de", "en", "fi"];
  await settled();
  same([chosen(root), many.peek()], [["en", "fi"], ["en", "fi"]]);
  end();
});

test("an option that stays and gets another value is looked at again", async (root) => {
  const one = new Signal("b"), many = new Signal(["b"]), names = new Signal(["a", "x"]);
  // (Without keys: the two options stay, and only what they say changes.)
  const end = await shown(component(() => () => (
    <p>
      <select model={one}>{names.value.map((c) => <option value={c}>{c}</option>)}</select>
      <select multiple model={many}>{names.value.map((c) => <option value={c}>{c}</option>)}</select>
    </p>
  )), root);
  const [first, second] = root.querySelectorAll("select"), were = [...root.querySelectorAll("option")];
  names.value = ["a", "b"];
  await settled();
  same([chosen(first), chosen(second), were.every((o) => o.isConnected)], [["b"], ["b"], true]);
  end();
});

test("options that are there from the start are chosen at the start", async (root) => {
  const one = new Signal("b");
  const end = await shown(component(() => () => <select model={one}>{["a", "b"].map((c) => <option key={c} value={c}>{c}</option>)}</select>), root);
  same(chosen(root), ["b"]);
  end();
});

test("a date, a time and a colour are texts, and a range is a number", async (root) => {
  const day = new Signal("2027-01-31"), hour = new Signal("08:30"), ink = new Signal("#ff0000"), loud = new Signal(3);
  const end = await shown(component(() => () => (
    <p>
      <input type="date" model={day} /><input type="time" model={hour} /><input type="color" model={ink} />
      <input type="range" min="0" max="10" model={loud} />
    </p>
  )), root);
  const [date, time, color, range] = root.querySelectorAll("input");
  same([date.value, time.value, color.value, range.value], ["2027-01-31", "08:30", "#ff0000", "3"]);
  typed(date, "2028-02-29");
  typed(time, "23:59");
  typed(color, "#00ff00");
  typed(range, "7");
  same([day.peek(), hour.peek(), ink.peek(), loud.peek()], ["2028-02-29", "23:59", "#00ff00", 7]);
  day.value = "2000-01-01";
  hour.value = "00:00";
  ink.value = "#0000ff";
  loud.value = 10;
  await settled();
  same([date.value, time.value, color.value, range.value], ["2000-01-01", "00:00", "#0000ff", "10"]);
  // A date that is taken away is the empty text.
  typed(date, "");
  same(day.peek(), "");
  end();
});

test("what somebody wrote into an element that they may edit is left alone", async (root) => {
  const n = new Signal(0);
  const end = await shown(component(() => () => <div title={`${n.value}`}><p contenteditable>Write <b>here</b></p><i>{n.value}</i></div>), root);
  const p = root.querySelector("p")!;
  p.innerHTML = "written <u>by hand</u>";
  n.value = 1;
  await settled();
  same([p.innerHTML, root.querySelector("i")!.textContent], ["written <u>by hand</u>", "1"]);
  end();
});

test("what was chosen of several before the page was alive is kept", async (root) => {
  const likes = new Signal(["a"]);
  root.innerHTML = '<select multiple><option value="a" selected>A</option><option value="b">B</option><option value="c">C</option></select>';
  const [a, , c] = root.querySelectorAll("option");
  a.selected = false;
  c.selected = true;
  hydrate(component(() => () => (
    <select multiple model={likes}><option value="a">A</option><option value="b">B</option><option value="c">C</option></select>
  )), root);
  await settled();
  same([likes.peek(), chosen(root)], [["c"], ["c"]]);
  likes.value = ["b"];
  await settled();
  same(chosen(root), ["b"]);
});

test("a list of several that nobody touched before the page was alive is the program's own still, in its order", async (root) => {
  const first = ["c", "a"], likes = new Signal(first);
  root.innerHTML = '<select multiple><option value="a" selected>A</option><option value="b">B</option><option value="c" selected>C</option></select>';
  hydrate(component(() => () => (
    <select multiple model={likes}><option value="a">A</option><option value="b">B</option><option value="c">C</option></select>
  )), root);
  await settled();
  same([likes.peek() === first, chosen(root)], [true, ["a", "c"]]);
});

test("a select of several beside a model that is one text has that one value, and never a part of it", async (root) => {
  const one = new Signal("se");
  const end = await shown(component(() => () => (
    <select multiple model={one}><option value="s">s</option><option value="se">se</option><option value="e">e</option></select>
  )), root);
  same(chosen(root), ["se"]);
  // What somebody chooses is one text still: the first that is chosen, or none.
  toggled(root, "e");
  same([one.peek(), typeof one.peek()], ["se", "string"]);
  toggled(root, "se");
  same(one.peek(), "e");
  toggled(root, "e");
  same(one.peek(), "");
  one.value = "s";
  await settled();
  same(chosen(root), ["s"]);
  end();
});

test("the tag says of how many a select is: of one, a list is its first entry, an empty one chooses none, and it stays a list", async (root) => {
  const list = new Signal<string[]>(["b", "a"]);
  const end = await shown(component(() => () => (
    <select model={list}><option value="">none</option><option value="a">A</option><option value="b">B</option></select>
  )), root);
  const select = root.querySelector("select")!;
  same(select.value, "b");
  list.value = [];
  await settled();
  // (The option without a value, and not no option at all.)
  same(select.selectedIndex, 0);
  select.value = "a";
  select.dispatchEvent(new Event("change", { bubbles: true }));
  same(list.peek(), ["a"]);
  end();
});
