// web: what a field tells a form (velvet/use) beyond its value: that what stands in it is no value of its kind; and the focus on the first field
// that is wrong. (The form here is a stand-in with the few names that a page asks of one.)

import { focusWrong, Signal } from "velvet/core";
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
