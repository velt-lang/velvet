// web: a `<dialog modal>`: `open` shows it above all else, by the browser's own `showModal()`: the focus goes in, stays in, and comes back.

import { hydrate, Signal } from "velvet/core";
import { component, mount } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

const modal = (root: Element): boolean => root.querySelector("dialog")!.matches(":modal");
const active = (): string => document.activeElement?.id ?? "";

test("a modal dialog is shown by `open`: the focus goes in, and comes back when it closes", async (root) => {
  document.body.append(root);
  const open = new Signal(false);
  const end = await shown(component(() => () => (
    <p>
      <button id="opener" onClick={() => { open.value = true; }}>open</button>
      <dialog modal open={open.value} onClose={() => { open.value = false; }}><input id="inside" /></dialog>
    </p>
  )), root);
  const dialog = root.querySelector("dialog")!, opener = root.querySelector<HTMLElement>("#opener")!;
  same([dialog.open, modal(root)], [false, false]);
  opener.focus();
  opener.click();
  await settled();
  same([dialog.open, modal(root), active()], [true, true, "inside"]);
  open.value = false;
  await settled();
  same([dialog.open, active()], [false, "opener"]);
  // Somebody closes it, with Esc or a form in it: the program hears of it, and can open it again.
  open.value = true;
  await settled();
  dialog.close();
  // (Heard on the way down, so that a dialog that keeps the word to itself makes this red and doesn't hold it up for ever.)
  await new Promise((done) => root.addEventListener("close", done, { capture: true, once: true }));
  await settled();
  same([open.peek(), dialog.open], [false, false]);
  open.value = true;
  await settled();
  same(modal(root), true);
  end();
});

test("a dialog that the program opens again before the browser has told of its closing stays open", async (root) => {
  document.body.append(root);
  const open = new Signal(true);
  let told = 0;
  const end = await shown(component(() => () => (
    <p><dialog modal open={open.value} onClose={() => { told += 1; open.value = false; }}><input id="asked" /></dialog></p>
  )), root);
  const dialog = root.querySelector("dialog")!;
  same(modal(root), true);
  // Within one task: a browser tells of a closing a task after `close()`, and a press may come before that.
  const turns = async (): Promise<void> => { for (let i = 0; i < 50; i++) await Promise.resolve(); };
  // (Heard on the way down to the dialog, whatever the dialog's own listeners do with it.)
  const closing = new Promise((done) => root.addEventListener("close", done, { capture: true, once: true }));
  open.value = false;
  await turns();
  same([dialog.open, told], [false, 0]);
  open.value = true;
  await turns();
  same([modal(root), told], [true, 0]);
  await closing;
  await settled();
  same([open.peek(), modal(root), told], [true, true, 0]);
  // What somebody closes afterwards is told as before.
  dialog.close();
  await new Promise((done) => root.addEventListener("close", done, { capture: true, once: true }));
  await settled();
  same([open.peek(), dialog.open, told], [false, false, 1]);
  end();
});

test("a dialog that is open from the start is modal when the page has it, on a server's page too, and is the server's element", async (root) => {
  document.body.append(root);
  const end = await shown(component(() => () => <dialog modal open><input id="first" /></dialog>), root);
  same([modal(root), active()], [true, "first"]);
  end();
  root.innerHTML = '<dialog modal="" open=""><input id="served"></dialog>';
  const served = root.querySelector("dialog")!;
  same(modal(root), false);
  hydrate(component(() => () => <dialog modal open><input id="served" /></dialog>), root);
  await settled();
  same([root.querySelector("dialog") === served, modal(root), active()], [true, true, "served"]);
});

test("a modal dialog that goes by itself while it is open gives the focus back", async (root) => {
  document.body.append(root);
  const there = new Signal(false);
  const end = await shown(component(() => () => (
    <p><button id="from">from</button>{there.value && <dialog modal open><input id="in-it" /></dialog>}</p>
  )), root);
  root.querySelector<HTMLElement>("#from")!.focus();
  there.value = true;
  await settled();
  same(active(), "in-it");
  there.value = false;
  await settled();
  same([root.querySelector("dialog"), active()], [null, "from"]);
  end();
});

test("a dialog without `modal` is as HTML has it: `open` is its attribute, and nothing is above the page", async (root) => {
  const open = new Signal(true);
  const end = await shown(component(() => () => <dialog open={open.value}>x</dialog>), root);
  same([root.querySelector("dialog")!.open, modal(root)], [true, false]);
  open.value = false;
  await settled();
  same(root.querySelector("dialog")!.open, false);
  end();
});

test("a modal dialog that ends before the page had it is never shown, and nothing is said", async (root) => {
  const end = mount(component(() => () => <dialog modal open>x</dialog>), root);
  const dialog = root.querySelector("dialog")!;
  end();
  await settled();
  same(dialog.open, false);
});

test("in what is begun before it is shown, a modal dialog opens when that is shown, if it is still to be open then", async (root) => {
  document.body.append(root);
  const show = new Signal(false), first = new Signal(true), second = new Signal(true);
  const Page = component(() => () => <p><dialog id="one" modal open={first.value}>1</dialog><dialog id="two" modal open={second.value}>2</dialog></p>);
  const end = await shown(component(({ out }) => {
    const it = out.begins()(<Page />);
    return () => <section>{show.value && it}</section>;
  }), root);
  first.value = false;
  await settled();
  show.value = true;
  await settled();
  const [one, two] = root.querySelectorAll("dialog");
  same([one.open, two.matches(":modal")], [false, true]);
  end();
});

test("another value that is as true as the last leaves an open dialog as it is, and the focus where somebody put it", async (root) => {
  document.body.append(root);
  const item = new Signal<{ id: number } | null>({ id: 1 });
  const end = await shown(component(() => () => <dialog modal open={item.value as unknown as boolean}><input id="a" /><input id="b" /></dialog>), root);
  root.querySelector<HTMLElement>("#b")!.focus();
  // (Closed and opened again it would look the same in the end, and a screen reader would read it all once more.)
  let changes = 0;
  new MutationObserver((all) => { changes += all.length; }).observe(root, { attributes: true, subtree: true });
  item.value = { id: 2 };
  await settled();
  same([modal(root), active(), changes], [true, "b", 0]);
  // Two in one turn, before the page had the first.
  item.value = null;
  await settled();
  item.value = { id: 3 };
  item.value = { id: 4 };
  await settled();
  same([modal(root), active()], [true, "a"]);
  end();
});

test("somebody who is in a field of a server's open dialog is there still when the script has made it modal", async (root) => {
  document.body.append(root);
  root.innerHTML = '<dialog modal="" open=""><input id="one"><input id="two"></dialog>';
  root.querySelector<HTMLElement>("#two")!.focus();
  hydrate(component(() => () => <dialog modal open><input id="one" /><input id="two" /></dialog>), root);
  await settled();
  same([modal(root), active()], [true, "two"]);
});

test("an open modal dialog in a row that another order moves stays above the page", async (root) => {
  document.body.append(root);
  const order = new Signal(["a", "b", "c"]);
  const end = await shown(component(() => () => (
    <ul>{order.value.map((k) => <li key={k}>{k === "b" ? <dialog modal open><input id="kept" /></dialog> : k}</li>)}</ul>
  )), root);
  const dialog = root.querySelector("dialog")!;
  same([modal(root), active()], [true, "kept"]);
  order.value = ["b", "c", "a"];
  await settled();
  order.value = ["c", "a", "b"];
  await settled();
  // (Without `moveBefore`, as in Safari, it falls out of the top layer: docs/framework/L5-web-inputs.md.)
  same([root.querySelector("dialog") === dialog, root.textContent, modal(root), active()], [true, "ca", "moveBefore" in root, "kept"]);
  end();
});
