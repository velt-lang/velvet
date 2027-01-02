// web: a component's own model, `props.model`: it is all that a signal or a view given to the tag is.

import { hydrate, Signal, whenLeft } from "velvet/core";
import type { Define, Model } from "velvet/core";
import { component } from "velvet/web/page";
import { press, same, settled, shown, test } from "./kit";

test("a component reads its model without following it, whether a signal or a function was given", async (root) => {
  const open = new Signal(false);
  let ran = 0;
  const seen: boolean[] = [];
  const Opens = component<{ n: number } & Define.Model<boolean>>(({ props, effect }) => {
    effect(() => {
      ran++;
      seen.push(props.model.peek());
    });
    return () => <button onClick={() => { props.model.value = !props.model.peek(); }}>{props.model.value ? "open" : "closed"}</button>;
  });
  const end = await shown(component(({ signal }) => {
    const all = signal({ open: false });
    return () => <section><Opens n={1} model={open} /><p><Opens n={2} model={() => all.open} /></p></section>;
  }), root);
  press(root);
  press(root, "p button");
  await settled();
  same([open.value, root.textContent], [true, "openopen"]);
  press(root);
  press(root, "p button");
  await settled();
  same([open.value, root.textContent], [false, "closedclosed"]);
  // Each effect looked once, and isn't told of what came later.
  same([ran, seen], [2, [false, false]]);
  end();
});

/** A field of a component that has the model itself, and one that is two components further in. */
const Field = component<Define.Model<string> & { n?: number }>(({ props }) => () => <input model={props.model} title={`${props.n ?? 0}`} />);
const Around = component<Define.Model<string>>(({ props }) => () => <p><Field model={props.model} /></p>);

function typed(input: HTMLInputElement, text: string): void {
  input.value = text;
  input.dispatchEvent(new Event("input"));
}

test("a model that writes when the field is left does so through the components that hand it on, also one given later", async (root) => {
  const name = new Signal("Ada"), late = new Signal(true), n = new Signal(0);
  const end = await shown(component(() => () => (
    <section><Around model={whenLeft(name)} /><Field model={late.value ? whenLeft(name) : name} n={n.value} /></section>
  )), root);
  const [deep, other] = root.querySelectorAll("input");
  for (const input of [deep, other]) {
    typed(input, "Grace");
    await settled();
    same(name.peek(), "Ada");
    input.dispatchEvent(new Event("change"));
    same(name.peek(), "Grace");
    name.value = "Ada";
    await settled();
  }
  // Another model in the next render, which writes at each key; and the one before again.
  late.value = false;
  n.value = 1;
  await settled();
  typed(other, "Lin");
  same(name.peek(), "Lin");
  late.value = true;
  n.value = 2;
  await settled();
  typed(other, "Mary");
  same(name.peek(), "Lin");
  end();
});

/** A form's model for a number: told of a text that is none, and that somebody was at the field before the script came. */
class Told implements Model<number> {
  readonly of = new Signal(1);
  readonly told: (string | null)[] = [];
  get value(): number { return this.of.value; }
  set value(n: number) { this.of.value = n; }
  peek(): number { return this.of.peek(); }
  unread(text: string | null): void { this.told.push(text); }
  wasAt(): void { this.told.push("was at"); }
}

test("a form's model is told of its field through a component that hands it on", async (root) => {
  const age = new Told();
  const Age = component<Define.Model<number>>(({ props }) => () => <input model={props.model} />);
  const end = await shown(component(() => () => <Age model={age} />), root);
  typed(root.querySelector("input")!, "18x");
  same(age.told, ["18x"]);
  end();
  const early = new Told();
  root.innerHTML = '<input value="1">';
  root.querySelector("input")!.value = "7";
  hydrate(component(() => () => <Age model={early} />), root);
  await settled();
  same([early.peek(), early.told], [7, ["was at"]]);
});
