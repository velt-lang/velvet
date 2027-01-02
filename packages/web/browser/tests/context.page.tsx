// web: what a setup is given: refs, hooks, stores, error scopes, sleep and wake.

import { component as core, type Context, defineInjectable, Define, hydrate, mount, ref, type Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { html, press, same, settled, shown, test, unheard } from "./kit";

test("a ref has what is exposed, as long as the component is there", async (root) => {
  const box = ref<{ up: () => void }>();
  const Count = component<Define.Expose<{ up: () => void }>>(({ signal, expose }) => {
    const n = signal(0);
    expose({ up: () => { n.value += 1; } });
    return () => <b>{n.value}</b>;
  });
  const App = component(({ signal }) => {
    const open = signal(true);
    return () => <p>{open.value && <Count ref={box} />}<button onClick={() => { open.value = false; }} /></p>;
  });
  await shown(App, root);
  box.current!.up();
  await settled();
  same(root.querySelector("b")!.textContent, "1");
  press(root);
  await settled();
  same(box.current, null);
});

test("root is the element the page was started in, in every component", async (root) => {
  const seen: HTMLElement[] = [];
  const Inner = component(({ root }) => { seen.push(root); return () => <i />; });
  await shown(component(({ root }) => { seen.push(root); return () => <Inner />; }), root);
  same(seen.map((e) => e === root), [true, true]);
});

test("mount shows in an empty element, and refuses one with something in it", async (root) => {
  const App = component(() => () => <p>here</p>);
  root.innerHTML = "\n  ";
  const end = mount(App, root);
  same(html(root), "<p>here</p>");
  let why = "";
  try { mount(App, root); } catch (e) { why = (e as Error).message; }
  same(why.startsWith("mount: there is something in the element already"), true);
  end();
  same(root.childElementCount, 0);
});

test("hydrate takes over the elements that are there", async (root) => {
  root.innerHTML = "<p>3<button>more</button></p>";
  const p = root.firstChild;
  hydrate(component(({ signal }) => {
    const n = signal(3);
    return () => <p>{n.value}<button onClick={() => { n.value += 1; }}>more</button></p>;
  }), root);
  press(root);
  await settled();
  same([root.firstChild === p, html(root)], [true, "<p>4<button>more</button></p>"]);
});

test("a value of undefined that is provided is found, and hides the one of last resort", async (root) => {
  const what = defineInjectable<string | undefined>("what", () => "last");
  const Inner = core(({ inject }) => { const it = inject(what); return () => String(it); });
  await shown(component(({ provide }) => { provide(what, undefined); return () => <p><Inner /></p>; }), root);
  same(root.textContent, "undefined");
});

test("what nobody provides and has no value of last resort is an error that names it", async (root) => {
  const what = defineInjectable<string>("the thing");
  const Inner = component(({ inject }) => { const it = inject(what); return () => <i>{it}</i>; });
  await shown(component(({ errorScope }) => { errorScope({ fallback: (e) => <b>{e.message}</b> }); return () => <Inner />; }), root);
  same(root.textContent, 'inject: nothing around this component provides "the thing"');
});

test("onError hears of each error that the scope takes, also without a fallback", async (root) => {
  const said: string[] = [];
  const App = component(({ errorScope, signal }) => {
    errorScope({ onError: (e) => { said.push(e.message); } });
    const n = signal(0);
    return () => {
      if (n.value === 1) throw new Error("render");
      return <p><button onClick={() => { n.value += 1; }}>{n.value}</button></p>;
    };
  });
  await shown(App, root);
  same(said, []);
  press(root);
  await settled();
  same([said, root.textContent], [["render"], ""]);
});

test("an onError that fails itself doesn't take the fallback away", async (root) => {
  const App = component(({ errorScope }) => {
    errorScope({ onError: () => { throw new Error("also"); }, fallback: () => <b>sorry</b> });
    return () => { throw new Error("first"); };
  });
  await shown(App, root);
  same([html(root), unheard.splice(0)], ["<b>sorry</b>", ["also"]]);
});

/** What listens to the document from now on. */
function listening(): Set<unknown> {
  const all = new Set<unknown>(), { addEventListener: add, removeEventListener: remove } = Document.prototype;
  document.addEventListener = (...given: Parameters<typeof add>) => { all.add(given[1]); add.apply(document, given); };
  document.removeEventListener = (...given: Parameters<typeof remove>) => { all.delete(given[1]); remove.apply(document, given); };
  return all;
}

/** Makes the page say it is hidden, or seen again. */
function hidden(is: boolean): void {
  Object.defineProperty(document, "hidden", { value: is, configurable: true });
  document.dispatchEvent(new Event("visibilitychange"));
}

test("sleep and wake: once each time, in their order, and never after the end", async (root) => {
  const said: string[] = [];
  const App = component(({ onSleep, onWake }: Context<{}>) => {
    onSleep(() => said.push("sleep 1"));
    onSleep(() => said.push("sleep 2"));
    onWake(() => said.push("wake"));
    return () => <p />;
  });
  const all = listening(), before = all.size, end = await shown(App, root);
  hidden(true);
  same(said, ["sleep 1", "sleep 2"]);
  hidden(false);
  same(said, ["sleep 1", "sleep 2", "wake"]);
  end();
  hidden(true);
  hidden(false);
  same([said.length, all.size - before], [3, 0]);
});

test("an error in onSleep goes to the scope, and the others hear of it all the same", async (root) => {
  const said: string[] = [];
  const Bad = component(({ onSleep }) => { onSleep(() => { throw new Error("no room"); }); return () => <i>fine</i>; });
  const App = component(({ errorScope, onSleep }) => {
    errorScope({ fallback: (e) => <b>{e.message}</b> });
    onSleep(() => said.push("app"));
    return () => <Bad />;
  });
  const end = await shown(App, root);
  hidden(true);
  hidden(false);
  await settled();
  same([said, root.textContent], [["app"], "no room"]);
  end();
});

test("a style with the same values in a new object leaves the element alone, and what somebody else gave it", async (root) => {
  const App = component(({ signal }) => {
    const n = signal(0);
    return () => <p style={{ padding: "1px", color: n.value > 1 ? "blue" : "red" }}>{n.value}<button onClick={() => { n.value += 1; }} /></p>;
  });
  await shown(App, root);
  const p = root.querySelector("p")!, { style } = p;
  style.width = "5px";
  style.color = "green";
  press(root);
  await settled();
  same([p.textContent, style.color, style.width], ["1", "green", "5px"]);
  press(root);
  await settled();
  same([style.color, style.padding, style.width], ["blue", "1px", "5px"]);
});

test("a watch goes on from where its own `run` left what it watches", async (root) => {
  const said: string[] = [];
  let done!: Signal<boolean>;
  await shown(component(({ signal, watch }) => {
    done = signal(false);
    watch(() => done.value, (now, before) => {
      said.push(`${before} to ${now}`);
      // (As who adds a thing and makes the form ready for the next.)
      done.value = false;
    });
    return () => <p />;
  }), root);
  for (let i = 0; i < 2; i++) {
    done.value = true;
    await settled();
  }
  same(said, ["false to true", "false to true"]);
});

test("a watch follows what its source reads after its own `run`, and nothing that `run` read", async (root) => {
  const said: string[] = [];
  let all!: Record<"a" | "b" | "other", Signal<number>>, asked = 0;
  await shown(component(({ signal, watch }) => {
    const left = signal(true);
    all = { a: signal(0), b: signal(10), other: signal(0) };
    watch(() => { asked++; return left.value ? all.a.value : all.b.value; }, (now, before) => {
      said.push(`${before} to ${now}, ${all.other.value}`);
      left.value = false;
    });
    return () => <p />;
  }), root);
  all.a.value = 1;
  await settled();
  // (It is asked once more, as it was read before; what is watched is `b` by now, and that is as it was.)
  all.a.value = 5;
  await settled();
  same(said, ["0 to 1, 0"]);
  all.b.value = 11;
  await settled();
  same(said, ["0 to 1, 0", "10 to 11, 0"]);
  asked = 0;
  all.a.value = 2;
  all.other.value = 1;
  await settled();
  same([said.length, asked], [2, 0]);
});

test("a watch hears at once of what its source reads only since its own `run`", async (root) => {
  const said: string[] = [];
  let all!: Record<"a" | "b", Signal<number>>;
  await shown(component(({ signal, watch }) => {
    const left = signal(true);
    all = { a: signal(0), b: signal(10) };
    watch(() => (left.value ? all.a.value : all.b.value), (now, before) => {
      said.push(`${before} to ${now}`);
      left.value = false;
    });
    return () => <p />;
  }), root);
  all.a.value = 1;
  await settled();
  all.b.value = 11;
  await settled();
  same(said, ["0 to 1", "10 to 11"]);
});

test("a watch goes on after an error in its `run`, which has been told of that value", async (root) => {
  const said: string[] = [];
  let n!: Signal<number>;
  await shown(component(({ signal, watch }) => {
    n = signal(0);
    watch(() => n.value, (now, before) => {
      said.push(`${before} to ${now}`);
      if (now === 1) throw new Error("run");
    });
    return () => <p />;
  }), root);
  n.value = 1;
  await settled();
  n.value = 2;
  await settled();
  same([said, unheard.splice(0)], [["0 to 1", "1 to 2"], ["run"]]);
});

test("a watch's source is asked nothing any more when its own `run` ended the component", async (root) => {
  const said: string[] = [];
  let n!: Signal<number>;
  const end = await shown(component(({ signal, watch, onUnmounted }) => {
    n = signal(0);
    onUnmounted(() => said.push("ends"));
    watch(() => { said.push("asked"); return n.value; }, () => end());
    return () => <p />;
  }), root);
  n.value = 1;
  await settled();
  same(said, ["asked", "asked", "ends"]);
});
