// web: values seen another way.

import { hydrate, numberOrNull, numeric, Signal, trimmed, untrack, view } from "velvet/core";
import { component } from "velvet/web/page";
import { press, same, settled, shown, test } from "./kit";

test("a view reads and writes through, and follows what it is of", async (root) => {
  const all = new Signal([1, 2]);
  const second = view(all, (a) => a[1], (b, old) => [old[0], b]);
  await shown(component(() => () => <p>{second.value}</p>), root);
  second.value = 5;
  await settled();
  same([all.peek(), second.peek(), root.textContent], [[1, 5], 5, "5"]);
});

test("texts and numbers", () => {
  const text = new Signal(""), n = new Signal(1), m = new Signal<number | null>(1);
  trimmed(text).value = "  a b ";
  const say = (s: string) => { numeric(n).value = s; numberOrNull(m).value = s; return [n.peek(), m.peek()]; };
  same(text.peek(), "a b");
  same([say(" 2.5 "), say("0x10"), say(""), say("1e3"), say("1e999"), say("abc")], [[2.5, 2.5], [2.5, 2.5], [2.5, null], [1000, 1000], [1000, 1000], [1000, 1000]]);
  m.value = null;
  same([numberOrNull(m).peek(), numeric(n).peek()], ["", "1000"]);
});

test("an effect that writes through a view doesn't run again for it", async (root) => {
  const n = new Signal(1);
  let runs = 0;
  await shown(component(({ effect }) => {
    effect(() => { runs++; numeric(n).value = "7"; });
    return () => <p>{untrack(() => n.value)}</p>;
  }), root);
  n.value = 3;
  await settled();
  same(runs, 1);
});

test("handlers beside a spread and out of it: the later one alone, in the order they are written, and the newest", async (root) => {
  const said: string[] = [];
  const says = (what: string) => () => { said.push(what); };
  let more!: Signal<Record<string, unknown>>;
  const given = (what: string): Record<string, unknown> => { said.push(`reads ${what}`); return { onClick: says(what) }; };
  const handler = (what: string): (() => void) => { said.push(`reads ${what}`); return says(what); };
  const end = await shown(component(({ signal }) => {
    more = signal<any>(null);
    more.value = { onClick: says("one") };
    return () => (
      <div>
        <b onClick={handler("a")} {...given("b")} />
        <i {...given("c")} onClick={handler("d")} />
        <u {...more.value} />
      </div>
    );
  }), root);
  same(said.splice(0), ["reads a", "reads b", "reads c", "reads d"]);
  for (const what of ["b", "i", "u"]) press(root, what);
  same(said.splice(0), ["b", "d", "one"]);
  const step = async (now: Record<string, unknown>): Promise<string[]> => {
    more.value = now;
    await settled();
    said.length = 0;
    press(root, "u");
    root.querySelector("u")!.dispatchEvent(new Event("focus"));
    return said.splice(0);
  };
  same([await step({ onClick: says("two"), onFocus: says("focus") }), await step({ onFocus: says("focus") }), await step({ onClick: "alert(1)", title: "t" })], [["two", "focus"], ["focus"], []]);
  same([root.querySelector("u")!.getAttribute("onclick"), await step({ onClick: says("three") })], [null, ["three"]]);
  end();
});

test("a handler beside a model finds the new value in it, wherever it stands", async (root) => {
  const seen: string[] = [];
  const end = await shown(component(({ signal }) => {
    const text = signal(""), rest = { title: "t" }, hear = (): void => { seen.push(text.value); };
    return () => <p><input onInput={hear} model={text} /><input model={text} {...rest} onInput={hear} /></p>;
  }), root);
  for (const input of root.querySelectorAll("input")) {
    input.value += "a";
    input.dispatchEvent(new Event("input"));
    await settled();
  }
  same(seen, ["a", "aa"]);
  end();
});

test("handlers out of a spread are bound on a page that a server wrote", async (root) => {
  let presses = 0;
  root.innerHTML = "<button title=\"t\">press</button>";
  hydrate(component(() => () => <button {...{ title: "t", onClick: () => { presses++; } }}>press</button>), root);
  press(root);
  same(presses, 1);
});
