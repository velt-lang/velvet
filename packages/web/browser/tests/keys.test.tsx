// web: what a key costs in a form: L5's budget says that it renders only what shows the field, and changes nothing else in the page.

import { Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

const TEN = Array.from({ length: 10 }, (_, i) => i);

test("a key in a form of ten fields renders only what shows that field, and changes one text", async (root) => {
  const renders = { form: 0, shown: TEN.map(() => 0) };
  const fields = TEN.map(() => new Signal("")), top = new Signal("");
  const Shown = component<{ i: number }>(({ props }) => () => {
    renders.shown[props.i]++;
    return <b>{fields[props.i].value}</b>;
  });
  const end = await shown(component(({ signal }) => {
    const all = signal({ city: "" });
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
  const changes: MutationRecord[] = [], seen = new MutationObserver((some) => { changes.push(...some); });
  seen.observe(root, { subtree: true, childList: true, attributes: true, characterData: true });
  const key = async (input: HTMLInputElement, text: string): Promise<void> => {
    input.value = text;
    input.dispatchEvent(new Event("input"));
    await settled();
  };
  await key(root.querySelectorAll("input")[3], "a");
  same([renders.form, renders.shown, changes.map((c) => c.type), root.querySelectorAll("b")[3].textContent], [1, TEN.map((i) => (i === 3 ? 2 : 1)), ["characterData"], "a"]);
  // A field of an object that nothing shows: nobody renders, and the page is as it was.
  changes.length = 0;
  await key(root.querySelector<HTMLInputElement>("#city")!, "Oslo");
  same([renders.form, renders.shown[3], changes.length], [1, 2, 0]);
  // What the form shows itself: it renders once, none of the ten in it does, and one text changes.
  await key(root.querySelector<HTMLInputElement>("#top")!, "t");
  same([renders.form, renders.shown, changes.map((c) => c.type), root.querySelector("i")!.textContent], [2, TEN.map((i) => (i === 3 ? 2 : 1)), ["characterData"], "t"]);
  seen.disconnect();
  end();
});
