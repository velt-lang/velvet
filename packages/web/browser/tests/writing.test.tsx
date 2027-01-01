// web: a field with a `model` while somebody writes in it: what the program may change then, and what it may not.

import { debounce, hydrate, numeric, Signal, trimmed, view, whenLeft } from "velvet/core";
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

/** Waits until `is` holds, and not for ever. */
async function until(is: () => boolean, what: string): Promise<void> {
  for (const end = Date.now() + 2000; !is();) {
    if (Date.now() > end) throw new Error(`waited in vain: ${what}`);
    await new Promise((done) => setTimeout(done, 2));
  }
}
function keyed(input: HTMLInputElement, text: string): void {
  input.value = text;
  input.dispatchEvent(new Event("input"));
}
const left = (input: HTMLInputElement): boolean => input.dispatchEvent(new Event("change"));

test("whenLeft: what is typed reaches the value when the field is left, through a view on either side of it", async (root) => {
  const a = new Signal("Ada"), b = new Signal("Ada"), n = new Signal(1);
  let sets = 0;
  const counted = view(a, (s) => s, (s) => { sets++; return s; });
  const end = await shown(component(() => () => (
    <p>
      <input model={whenLeft(trimmed(a))} /><input model={trimmed(whenLeft(b))} /><input model={numeric(whenLeft(n))} />
      <input model={whenLeft(counted)} />
    </p>
  )), root);
  const [one, two, three, four] = root.querySelectorAll("input");
  keyed(one, " Grace ");
  keyed(two, " Grace ");
  keyed(three, "2");
  await settled();
  same([a.peek(), b.peek(), n.peek(), one.value], ["Ada", "Ada", 1, " Grace "]);
  left(one);
  left(two);
  left(three);
  same([a.peek(), b.peek(), n.peek()], ["Grace", "Grace", 2]);
  // Left without a key since: nothing is written again.
  keyed(four, "x");
  left(four);
  left(four);
  same(sets, 1);
  end();
});

test("debounce: once, some time after the last key; at once when the field is left; and when it goes", async (root) => {
  const query = new Signal(""), there = new Signal(true);
  let writes = 0;
  const end = await shown(component(({ effect }) => {
    effect(() => { query.value; writes++; });
    return () => <p>{there.value && <input model={debounce(query, 60)} />}</p>;
  }), root);
  const input = root.querySelector("input")!, after = (ms: number): Promise<void> => new Promise((done) => setTimeout(done, ms));
  // (Timers run in the order in which they are due, however late: what is asked at 40 comes before what is due at 60, and that before what is asked at 70.)
  const second = after(40), between = after(70);
  keyed(input, "v");
  keyed(input, "ve");
  same([query.peek(), writes], ["", 1]);
  await second;
  keyed(input, "vel");
  await between;
  // The time counts from the last key.
  same([query.peek(), writes], ["", 1]);
  await until(() => query.peek() === "vel", "the value after the last key");
  await settled();
  same(writes, 2);
  keyed(input, "velt");
  left(input);
  same(query.peek(), "velt");
  // What still waited when the field was left doesn't come a second time.
  query.value = "other";
  await after(90);
  same(query.peek(), "other");
  keyed(input, "last");
  there.value = false;
  await settled();
  same(query.peek(), "last");
  end();
});

test("a timer that is on its way when the field is left takes nothing of what is typed after", async (root) => {
  const query = new Signal("");
  const end = await shown(component(() => () => <input model={debounce(query, 60)} />), root);
  const input = root.querySelector("input")!, after = (ms: number): Promise<void> => new Promise((done) => setTimeout(done, ms));
  // (In the order in which they are due: the first key's timer at 60, what is asked at 70, the later key's timer at 100.)
  const second = after(40), between = after(70);
  keyed(input, "a");
  await second;
  keyed(input, "ab");
  left(input);
  keyed(input, "abc");
  same(query.peek(), "ab");
  await between;
  same(query.peek(), "ab");
  await until(() => query.peek() === "abc", "the value after the last key");
  end();
});

test("debounce: no time is at each key, and what is no time is refused", async (root) => {
  const text = new Signal("");
  const end = await shown(component(() => () => <input model={debounce(text, 0)} />), root);
  keyed(root.querySelector("input")!, "a");
  same(text.peek(), "a");
  const refused = [-1, -0.5, NaN, Infinity, -Infinity].map((ms) => {
    try {
      debounce(text, ms);
      return "taken";
    } catch (e) {
      return (e as Error).message.includes("is no time to wait");
    }
  });
  same(refused, [true, true, true, true, true]);
  end();
});

test("a model that a later render gives says anew when the field writes", async (root) => {
  const text = new Signal("a"), slow = new Signal(true);
  const end = await shown(component(() => () => <input model={slow.value ? whenLeft(text) : text} />), root);
  const input = root.querySelector("input")!;
  keyed(input, "b");
  same(text.peek(), "a");
  slow.value = false;
  await settled();
  keyed(input, "c");
  same(text.peek(), "c");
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

test("while typed text waits the field is its writer's: what the program writes meanwhile is shown only if it is still the value afterwards", async (root) => {
  const name = new Signal("Ada"), other = new Signal("x");
  const end = await shown(component(() => () => <p><input model={whenLeft(name)} /><input model={whenLeft(other)} /></p>), root);
  const [input, second] = root.querySelectorAll("input");
  keyed(input, "Grace");
  name.value = "cleared by the program";
  await settled();
  // What was typed stands, and is what counts when the field is left.
  same(input.value, "Grace");
  left(input);
  await settled();
  same([name.peek(), input.value], ["Grace", "Grace"]);
  // A field in which nothing waits shows what the program writes, as ever.
  other.value = "y";
  await settled();
  same(second.value, "y");
  end();
});

test("whenLeft takes at Enter before the key's own handlers, which find what was typed", async (root) => {
  const name = new Signal("Ada"), sent: string[] = [];
  const end = await shown(component(() => () => (
    <input model={whenLeft(name)} onKeyDown={(e) => { if (e.key === "Enter") sent.push(name.value); }} />
  )), root);
  const input = root.querySelector("input")!;
  keyed(input, "Grace");
  input.dispatchEvent(new KeyboardEvent("keydown", { key: "a" }));
  same(name.peek(), "Ada");
  input.dispatchEvent(new KeyboardEvent("keydown", { key: "Enter" }));
  same([sent, name.peek()], [["Grace"], "Grace"]);
  end();
});

test("another model in a later render: what was typed for the one before is its own", async (root) => {
  const a = new Signal("a"), b = new Signal("b"), first = new Signal(true);
  const end = await shown(component(() => () => <input model={whenLeft(first.value ? a : b)} />), root);
  const input = root.querySelector("input")!;
  keyed(input, "typed for a");
  first.value = false;
  await settled();
  same([a.peek(), b.peek(), input.value], ["typed for a", "b", "b"]);
  end();
});

test("what was typed before the script into a field that writes when it is left waits there, and is taken when it is left", async (root) => {
  const name = new Signal("Ada"), city = new Signal("London");
  root.innerHTML = '<p><input value="Ada"><input value="London"></p>';
  const [first, second] = root.querySelectorAll("input");
  first.value = "Alan";
  second.value = "Paris";
  hydrate(component(() => () => <p><input model={whenLeft(name)} /><input model={city} /></p>), root);
  await settled();
  // The one that writes at each key has what was typed; the other keeps it in the field.
  same([name.peek(), first.value, city.peek()], ["Ada", "Alan", "Paris"]);
  left(first);
  same(name.peek(), "Alan");
});
