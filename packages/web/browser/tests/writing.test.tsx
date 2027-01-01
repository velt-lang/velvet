// web: a field with a `model` while somebody writes in it: what the program may change then, and what it may not.

import { hydrate, Signal, view } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

/** One step of an input method: the text so far stands in the field, and isn't final yet. */
function composed(input: HTMLInputElement, text: string): void {
  input.value = text;
  input.dispatchEvent(new InputEvent("input", { isComposing: true }));
}

test("while an input method composes, the field isn't the program's to change; afterwards it is", async (root) => {
  const text = new Signal("");
  const loud = view(text, (s) => s.toUpperCase(), (s) => s.toLowerCase());
  const end = await shown(component(() => () => <input model={loud} />), root);
  const input = root.querySelector("input")!;
  input.dispatchEvent(new CompositionEvent("compositionstart"));
  composed(input, "k");
  await settled();
  // The value has it at once, as for every key; the field is as the method left it.
  same([text.peek(), input.value], ["k", "k"]);
  text.value = "other";
  await settled();
  same(input.value, "k");
  // (Not every browser tells of the last step before it says that the method is done.)
  input.value = "ka";
  input.dispatchEvent(new CompositionEvent("compositionend"));
  await settled();
  // What was composed is what somebody wrote last, and counts; now it is shown as the program sees it.
  same([text.peek(), input.value], ["ka", "KA"]);
  // The same where the value had all of it already, and nothing else changes.
  input.dispatchEvent(new CompositionEvent("compositionstart"));
  composed(input, "kab");
  await settled();
  same([text.peek(), input.value], ["kab", "kab"]);
  input.dispatchEvent(new CompositionEvent("compositionend"));
  await settled();
  same(input.value, "KAB");
  text.value = "more";
  await settled();
  same(input.value, "MORE");
  end();
});

test("a field that went by itself is no longer the program's: nothing of its model stays behind", async (root) => {
  const text = new Signal("Ada"), there = new Signal(true);
  const end = await shown(component(() => () => <p>{there.value && <input model={text} />}</p>), root);
  const gone = root.querySelector("input")!;
  there.value = false;
  await settled();
  text.value = "Grace";
  await settled();
  same(gone.value, "Ada");
  gone.value = "typed into nothing";
  gone.dispatchEvent(new Event("input"));
  same(text.peek(), "Grace");
  end();
});

test("what was typed into a field of a server's page counts, also when the first render after takes the field away", async (root) => {
  const text = new Signal("Ada"), there = new Signal(true);
  root.innerHTML = "<p><input value=\"Ada\"></p>";
  const input = root.querySelector("input")!;
  input.value = "typed before the script";
  hydrate(component(() => () => <p>{there.value && <input model={text} />}</p>), root);
  // (In the same turn. The field is asked what it holds before any render runs, and is not shown anything after it went.)
  there.value = false;
  await settled();
  same([text.peek(), root.innerHTML], ["typed before the script", "<p></p>"]);
  text.value = "Grace";
  await settled();
  same(input.value, "typed before the script");
});
