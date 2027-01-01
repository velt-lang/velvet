// web: what a field tells a form (velvet/use) beyond its value: that what stands in it is no value of its kind; and the focus on the first field
// that is wrong. (The form here is a stand-in with the few names that a page asks of one.)

import { focusWrong, hydrate, Signal, whenLeft } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

/** A form's model for a number, which keeps what it was told about a text that is none. */
class Counted {
  readonly told: (string | null)[] = [];
  private of = new Signal(18);
  get value(): number {
    return this.of.value;
  }
  set value(n: number) {
    this.of.value = n;
  }
  peek(): number {
    return this.of.peek();
  }
  unread(text: string | null, says?: string): void {
    this.told.push(text === null ? null : `${text}${says === undefined ? "" : `: ${says}`}`);
  }
}

function keyed(input: HTMLInputElement, text: string): void {
  input.value = text;
  input.dispatchEvent(new Event("input"));
}

test("a number's field tells a form's model when what stands in it is no number, and when it is one again", async (root) => {
  const age = new Counted();
  const end = await shown(component(() => () => <input model={age} />), root);
  const input = root.querySelector("input")!;
  keyed(input, "18x5");
  same([age.told, age.peek()], [["18x5"], 18]);
  keyed(input, "");
  same([age.told, age.peek()], [["18x5", ""], 18]);
  keyed(input, "41");
  same([age.told, age.peek()], [["18x5", "", null], 41]);
  // Told once: a number after a number is nothing new.
  keyed(input, "42");
  same([age.told, age.peek()], [["18x5", "", null], 42]);
  end();
});

test("a model without that name is told nothing, and a text's field never is", async (root) => {
  const n = new Signal(1), text = new Counted();
  const end = await shown(component(() => () => <p><input id="n" model={n} /><input id="t" type="checkbox" model={text as never} /></p>), root);
  keyed(root.querySelector<HTMLInputElement>("#n")!, "x");
  same([n.peek(), text.told], [1, []]);
  end();
});

test("a later render's model is the one that is told", async (root) => {
  const a = new Counted(), b = new Counted(), first = new Signal(true);
  const end = await shown(component(() => () => <input model={first.value ? a : b} />), root);
  first.value = false;
  await settled();
  keyed(root.querySelector("input")!, "x");
  same([a.told, b.told], [[], ["x"]]);
  end();
});

test("focusWrong puts the focus into the first field, as the page has them, whose name the form calls wrong", async (root) => {
  document.body.append(root);
  const wrong = new Set(["city", "age"]);
  const form = { issue: (name: string): string | null => (wrong.has(name) ? "wrong" : null) };
  const end = await shown(component(() => () => (
    <form id="f"><input name="name" /><textarea name="age" /><select name="city"><option>x</option></select><input name="other" /></form>
  )), root);
  same([focusWrong(form), document.activeElement?.getAttribute("name")], [true, "age"]);
  wrong.delete("age");
  same([focusWrong(form, root.querySelector("form")), document.activeElement?.getAttribute("name")], [true, "city"]);
  // Nothing is wrong: the focus stays, and that is said.
  wrong.clear();
  same([focusWrong(form), document.activeElement?.getAttribute("name")], [false, "city"]);
  // Only what is within is looked at.
  wrong.add("name");
  same(focusWrong(form, root.querySelector("select")), false);
  end();
});

/** A form's model for a text or a list, which counts how often it was told that somebody was at its field before the script came. */
class Seen<T> {
  at = 0;
  private of: Signal<T>;
  constructor(first: T) {
    this.of = new Signal(first);
  }
  get value(): T {
    return this.of.value;
  }
  set value(next: T) {
    this.of.value = next;
  }
  peek(): T {
    return this.of.peek();
  }
  wasAt(): void {
    this.at += 1;
  }
}

test("at the takeover a form's model is told of each field that somebody was at before the script came, and of no other", async (root) => {
  const name = new Seen("Ada"), city = new Seen("Lund"), plan = new Seen("small"), likes = new Seen(["tea"]), news = new Seen(true);
  root.innerHTML = '<form><input value="Ada"><input value="Lund"><input type="radio" name="plan" value="small" checked><input type="radio" name="plan" value="large"><input type="checkbox" value="tea" checked><input type="checkbox" checked></form>';
  const [first, , , large, tea] = root.querySelectorAll("input");
  first.value = "Ada L";
  large.checked = true;
  tea.checked = false;
  hydrate(component(() => () => (
    <form>
      <input model={name} /><input model={city} />
      <input type="radio" name="plan" value="small" model={plan} /><input type="radio" name="plan" value="large" model={plan} />
      <input type="checkbox" value="tea" model={likes} /><input type="checkbox" model={news} />
    </form>
  )), root);
  await settled();
  // (One of two: each of its buttons is another than the model says, so it is told by both.)
  same([name.peek(), name.at, city.at, plan.peek(), plan.at, likes.peek(), likes.at, news.at], ["Ada L", 1, 0, "large", 2, [], 1, 0]);
  // What is typed once the script is there is no news of that kind: the field's own leaving tells the form.
  keyed(first, "Ada Lo");
  same([name.peek(), name.at], ["Ada Lo", 1]);
});

test("a field that writes later is told of too, though what was typed still waits; and a fresh page tells of none", async (root) => {
  const note = new Seen("a");
  root.innerHTML = '<input value="a">';
  const input = root.querySelector("input")!;
  input.value = "ab";
  hydrate(component(() => () => <input model={whenLeft(note)} />), root);
  await settled();
  same([note.peek(), note.at], ["a", 1]);
  // (Left: a browser says `change` then.)
  input.dispatchEvent(new Event("change"));
  same([note.peek(), note.at], ["ab", 1]);
  const fresh = new Seen("x"), place = document.createElement("div");
  const end = await shown(component(() => () => <input model={fresh} />), place);
  same(fresh.at, 0);
  end();
});

test("a field that somebody is still in when the script comes is told of by its being left, and not before", async (root) => {
  const name = new Seen("Ada"), city = new Seen("Lund");
  root.innerHTML = '<input value="Ada"><input value="Lund">';
  const [first, second] = root.querySelectorAll("input");
  first.value = "Ada L";
  second.value = "Oslo";
  second.focus();
  hydrate(component(() => () => <><input model={name} /><input model={city} /></>), root);
  await settled();
  same([name.peek(), name.at, city.peek(), city.at], ["Ada L", 1, "Oslo", 0]);
});
