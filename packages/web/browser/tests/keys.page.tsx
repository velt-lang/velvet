// web: what a key costs in a form: L5's budget says that it renders only what shows the field, and changes nothing else in the page.

import { Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

const TEN = Array.from({ length: 10 }, (_, i) => i);

test("a key in a form of ten fields renders only what shows that field, changes one text, and writes no other field", async (root) => {
  const renders = { form: 0, shown: TEN.map(() => 0) };
  const fields = TEN.map(() => new Signal("")), top = new Signal("");
  let all!: { city: string };
  const Shown = component<{ i: number }>(({ props }) => () => {
    renders.shown[props.i]++;
    return <b>{fields[props.i].value}</b>;
  });
  const end = await shown(component(({ signal }) => {
    all = signal({ city: "" });
    return () => {
      renders.form++;
      return (
        <form>
          {TEN.map((i) => <label key={i}><input model={fields[i]} /><Shown i={i} /></label>)}
          <input id="city" model={() => all.city} />
          <input id="top" model={top} /><i>{top.value}</i>
        </form>
      );
    };
  }), root);
  same([renders.form, renders.shown], [1, TEN.map(() => 1)]);
  const inputs = [...root.querySelectorAll("input")], city = inputs[10], above = inputs[11];
  // What a field is told to hold is no attribute, and leaves no record: each write is counted at the field itself.
  const writes = inputs.map(() => 0), own = Object.getOwnPropertyDescriptor(HTMLInputElement.prototype, "value")!;
  inputs.forEach((input, i) => Object.defineProperty(input, "value", {
    configurable: true,
    get: () => own.get!.call(input),
    set: (text: string) => { writes[i]++; own.set!.call(input, text); },
  }));
  // (Records come by themselves some time after a change: those that came, and those that still wait when it is looked.)
  const changes: string[] = [], seen = new MutationObserver((some) => { changes.push(...some.map((c) => c.type)); });
  seen.observe(root, { subtree: true, childList: true, attributes: true, characterData: true });
  /** The key, and then what it did: the records of the page, and which fields were written (the test's own write is one). */
  const key = async (input: HTMLInputElement, text: string): Promise<[string[], number[]]> => {
    input.value = text;
    input.dispatchEvent(new Event("input"));
    await settled();
    changes.push(...seen.takeRecords().map((c) => c.type));
    return [changes.splice(0), writes.splice(0, writes.length, ...inputs.map(() => 0))];
  };
  const only = (i: number): number[] => inputs.map((_, at) => (at === i ? 1 : 0));
  same([await key(inputs[3], "a"), renders.form, renders.shown, root.querySelectorAll("b")[3].textContent], [[["characterData"], only(3)], 1, TEN.map((i) => (i === 3 ? 2 : 1)), "a"]);
  // A field of an object that nothing shows: the object has it, nobody renders, and the page is as it was.
  same([await key(city, "Oslo"), all.city, renders.form, renders.shown[3]], [[[], only(10)], "Oslo", 1, 2]);
  // What the form shows itself: it renders once, none of the ten in it does, and one text changes.
  same([await key(above, "t"), renders.form, renders.shown, root.querySelector("i")!.textContent], [[["characterData"], only(11)], 2, TEN.map((i) => (i === 3 ? 2 : 1)), "t"]);
  seen.disconnect();
  end();
});

test("who types in a row goes on typing when the rows are sorted, also where the browser can only take a row out and put it in again", async (root) => {
  const own = Object.getOwnPropertyDescriptor(Element.prototype, "moveBefore");
  delete (Element.prototype as { moveBefore?: unknown }).moveBefore;
  try {
    const rows = new Signal(["a", "b", "c"]);
    const end = await shown(component(() => () => <ul>{rows.value.map((k) => <li key={k}><input id={k} /></li>)}</ul>), root);
    for (const k of ["a", "b", "c"]) {
      const field = root.querySelector<HTMLInputElement>(`#${k}`)!;
      field.value = "half a word";
      field.focus();
      field.setSelectionRange(4, 6);
      for (const next of [["c", "a", "b"], ["b", "c", "a"], ["a", "b", "c"]]) {
        rows.value = next;
        await settled();
        same([[...root.querySelectorAll("input")].map((e) => e.id), document.activeElement === field, field.selectionStart, field.selectionEnd], [next, true, 4, 6]);
      }
    }
    end();
    // What takes the focus by itself when it comes, or when it is moved, keeps it: nobody lost it then.
    customElements.define("takes-focus", class extends HTMLElement {
      connectedCallback(): void {
        this.querySelector("input")!.focus();
      }
    });
    const more = new Signal(["old"]);
    // @ts-expect-error: a tag that only this page knows
    const over = await shown(component(() => () => <ul>{more.value.map((k) => <li key={k}>{k === "old" ? <input id="old" /> : <takes-focus><input id={k} /><input id={`${k}2`} /></takes-focus>}</li>)}</ul>), root);
    root.querySelector<HTMLInputElement>("#old")!.focus();
    more.value = ["old", "new"];
    await settled();
    same(document.activeElement?.id, "new");
    root.querySelector<HTMLInputElement>("#new2")!.focus();
    for (const next of [["new", "old"], ["old", "new"]]) {
      more.value = next;
      await settled();
    }
    same(document.activeElement?.id, "new");
    over();
  } finally {
    if (own) Object.defineProperty(Element.prototype, "moveBefore", own);
  }
});
