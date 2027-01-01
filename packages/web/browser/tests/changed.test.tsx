// web: a page that something else changed after it came alive: a browser's translator takes each text out and puts an element of its own in its place. A text
// that is written then is put back where it stood; nothing else is touched, and nothing throws.

import { Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

/** What a translator does to `root`: each text that says something goes out, and `<tag><tag>` with the same letters stands in its place. */
function translate(root: Element, tag = "font"): number {
  const walk = document.createTreeWalker(root, NodeFilter.SHOW_TEXT), texts: Text[] = [];
  while (walk.nextNode()) if ((walk.currentNode as Text).data.trim() !== "" && walk.currentNode.parentElement!.localName !== tag) texts.push(walk.currentNode as Text);
  for (const t of texts) {
    const outer = document.createElement(tag), inner = document.createElement(tag);
    inner.append(t.data);
    outer.append(inner);
    t.replaceWith(outer);
  }
  return texts.length;
}
/** The page as somebody reads it, and how many of the translator's elements stand in it. */
const read = (root: Element): [string, number] => [root.textContent!, root.querySelectorAll("font > font").length];

test("a text that a translator took out is written where it stood, and what it put elsewhere stays", async (root) => {
  const n = new Signal(0), m = new Signal(0);
  await shown(component(() => () => <p>Count: {n.value}, twice: {m.value}<b>and {n.value}</b>!</p>), root);
  same(translate(root), 7);
  // The second of two that say the same: the first one's place is not taken for it.
  m.value = 5;
  await settled();
  same(read(root), ["Count: 0, twice: 5and 0!", 6]);
  n.value = 1;
  await settled();
  same(read(root), ["Count: 1, twice: 5and 1!", 4]);
  // A translator that stays takes the new texts too, every time.
  for (const next of [2, 3]) {
    translate(root);
    n.value = next;
    await settled();
    same(read(root), [`Count: ${next}, twice: 5and ${next}!`, 5]);
  }
});

test("a text behind a list, in a block without a tag around it, and in a component's own", async (root) => {
  const rows = new Signal(["a", "b"]), n = new Signal(0);
  const Inner = component<{ n: number }>(({ props }) => () => <><i>x</i> is {props.n}</>);
  await shown(component(() => () => <main><p>{rows.value.map((r) => <u key={r}>{r}</u>)} of {n.value}</p><Inner n={n.value} /></main>), root);
  translate(root);
  n.value = 4;
  rows.value = ["c", "a", "b"];
  await settled();
  same(root.textContent, "cab of 4x is 4");
});

test("where the text's place holds nothing of a translator, nothing is touched and nothing throws", async (root) => {
  const n = new Signal(0);
  await shown(component(() => () => <p>{n.value}<b>stays</b><i>{n.value}</i></p>), root);
  const [first, second] = [root.querySelector("p")!.firstChild!, root.querySelector("i")!.firstChild!];
  // One is taken out and nothing put there; for the other stands something that no translator puts.
  first.remove();
  translate(root.querySelector("i")!, "span");
  n.value = 1;
  await settled();
  same([root.innerHTML, (first as Text).data, (second as Text).data], ["<p><b>stays</b><i><span><span>0</span></span></i></p>", "1", "1"]);
});

test("a list grows and changes its order in a page that was translated, and the page is translated back", async (root) => {
  const rows = new Signal(["a", "b"]), n = new Signal(0);
  await shown(component(() => () => <main><ul>{rows.value.map((r) => <li key={r}>{r} is {n.value}</li>)}</ul><p>{n.value} in all, {rows.value.length}</p></main>), root);
  translate(root);
  rows.value = ["c", "b", "a", "d"];
  await settled();
  same(root.textContent, "c is 0b is 0a is 0d is 00 in all, 4");
  // Back to the original: the translator's elements go, and a text with the letters that stood there comes for each.
  for (const outer of [...root.querySelectorAll("font:has(> font)")]) outer.replaceWith(outer.textContent!);
  rows.value = ["d", "c"];
  n.value = 2;
  await settled();
  same([root.textContent, root.querySelectorAll("font").length], ["d is 2c is 22 in all, 2", 0]);
});

test("a text that is gone and not found gives way to an element without an error, and a text is emptied and filled again", async (root) => {
  const open = new Signal(false), word = new Signal("word");
  await shown(component(() => () => <main><p>{open.value ? <b>open</b> : "shut"}</p><i>{word.value}!</i></main>), root);
  translate(root);
  // Something else puts the translator's element into one of its own: the text's place holds nothing that is known.
  const font = root.querySelector("p > font")!, span = document.createElement("span");
  font.replaceWith(span);
  span.append(font);
  open.value = true;
  word.value = "";
  await settled();
  same(root.textContent, "shut!");
  word.value = "again";
  open.value = false;
  await settled();
  same(root.textContent, "shutagain!");
});
