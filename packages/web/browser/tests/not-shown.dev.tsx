// web: what a development build says when a value changes and the page can't show it: written in the render that shows it, or a prop that only the setup
// read; and of a list without keys. (Built with `__DEV__` true: run.mjs.)

import { Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { html, same, settled, shown, test } from "./kit";

/** Runs `what` and gives what the console was told meanwhile, errors and warnings. */
async function told(what: () => Promise<void>): Promise<string[]> {
  const said: string[] = [], { warn, error } = console;
  console.warn = console.error = (one: unknown) => void said.push(one instanceof Error ? one.message : String(one));
  try {
    await what();
  } finally {
    Object.assign(console, { warn, error });
  }
  return said;
}
const WROTE = "A value was written while the component that shows it was rendering, so the page shows the one of before. Write it in a handler or an effect, or work it out with computed(…).";

test("development: a render that writes what it has read is an error that says so", async (root) => {
  const n = new Signal(1);
  let end = () => {};
  const said = await told(async () => {
    end = await shown(component(() => () => {
      const now = n.value;
      if (now < 2) n.value = now + 1;
      return <b>{now}</b>;
    }), root);
  });
  same(html(root), "<b>1</b>");
  same(said, [WROTE]);
  end();
});

test("development: so is a component in it whose setup writes what the one around it shows", async (root) => {
  const n = new Signal(1);
  const Inner = component(() => {
    n.value = 5;
    return () => <i>inner</i>;
  });
  let end = () => {};
  const said = await told(async () => {
    end = await shown(component(() => () => <p>{n.value}<Inner /></p>), root);
  });
  same(html(root), "<p>1<i>inner</i></p>");
  same(said, [WROTE]);
  end();
});

test("development: what the render reads again after the write is there, and nothing is said", async (root) => {
  const n = new Signal<number | null>(null);
  let end = () => {};
  const said = await told(async () => {
    end = await shown(component(() => () => {
      if (n.value === null) n.value = 7;
      return <b>{n.value}</b>;
    }), root);
  });
  same(html(root), "<b>7</b>");
  same(said, []);
  end();
});

test("development: a computed value counts when it comes out as another one, and not when it is the same", async (root) => {
  const items = new Signal(1);
  const Inner = component<{ to: number }>(({ props }) => {
    items.value = props.to;
    return () => <i>{props.to}</i>;
  });
  const Outer = component<{ to: number }>(({ props, computed }) => {
    const some = computed(() => items.value > 0);
    return () => <p>{`${some.value}`}<Inner to={props.to} /></p>;
  });
  const ends: (() => void)[] = [];
  const said = await told(async () => {
    ends.push(await shown(component(() => () => <Outer to={2} />), root.appendChild(document.createElement("div"))));
    console.warn("until here");
    ends.push(await shown(component(() => () => <Outer to={-1} />), root.appendChild(document.createElement("div"))));
  });
  same(said, ["until here", WROTE]);
  for (const end of ends) end();
});

test("development: nothing is said of a write that the page shows, in a handler, an effect or before the read", async (root) => {
  const n = new Signal(1), twice = new Signal(0);
  let end = () => {};
  const said = await told(async () => {
    end = await shown(component(({ effect }) => {
      effect(() => { twice.value = n.value * 2; });
      // (An effect may read what it writes.)
      const runs = new Signal(0);
      effect(() => { runs.value = runs.value + n.value; });
      const own = new Signal(0);
      return () => {
        own.value = n.value;
        return <b>{own.value} {twice.value} {runs.value}</b>;
      };
    }), root);
    n.value = 2;
    await settled();
  });
  same(html(root), "<b>2 4 3</b>");
  same(said, []);
  end();
});

test("development: a prop that only the setup read and that changes is named, once for its component", async (root) => {
  const n = new Signal(1);
  const Row = component<{ size: number; shown: number; initialSize: number; onPick: () => void }>(({ props }) => {
    const { size, initialSize, onPick } = props, first = props.shown;
    return () => <i onClick={onPick}>{size} {initialSize} {first} {props.shown}</i>;
  });
  let end = () => {};
  const said = await told(async () => {
    end = await shown(component(() => () => <p><Row size={n.value} shown={n.value} initialSize={n.value} onPick={() => {}} /><Row size={n.value} shown={0} initialSize={0} onPick={() => {}} /></p>), root);
    n.value = 2;
    await settled();
    n.value = 3;
    await settled();
  });
  same(html(root), "<p><i>1 1 1 3</i><i>1 0 0 0</i></p>");
  same(said, ["The prop `size` was read once, in the setup, and has another value now, which nothing shows. Read props.size in the render, or in computed(…) or an effect. If its first value is meant, call it `initialSize`."]);
  end();
});

test("development: a prop that is written anew in each render and says the same is no other one; an object with another field is", async (root) => {
  const n = new Signal(1);
  const List = component<{ keys: string[]; book: { id: number }; children?: unknown }>(({ props }) => {
    const { keys, book, children } = props;
    return () => <i>{keys.length} {book.id} {children as string}</i>;
  });
  let end = () => {};
  const said = await told(async () => {
    end = await shown(component(() => () => <p title={`${n.value}`}><List keys={["a"]} book={{ id: n.value < 3 ? 1 : 2 }}><b>in it</b></List></p>), root);
    n.value = 2;
    await settled();
    same(html(root), '<p title="2"><i>1 1 <b>in it</b></i></p>');
    console.warn("until here");
    n.value = 3;
    await settled();
  });
  same(said.map((line) => line.slice(0, 15)), ["until here", "The prop `book`"]);
  end();
});

test("development: a list without keys is named, and several things between a component's tags are no list", async (root) => {
  const Box = component<{ children?: unknown }>(({ props }) => () => <div>{props.children as string}</div>);
  const rows = (list: number[], keys: boolean) => list.map((n) => (keys ? <i key={n}>{n}</i> : <i>{n}</i>));
  let ends: (() => void)[] = [];
  const said = await told(async () => {
    ends = [
      await shown(component(() => () => <Box><b>a</b><b>b</b> and {rows([1, 2], true)}</Box>), root.appendChild(document.createElement("p"))),
      await shown(component(() => () => <Box>{rows([1, 2], false)}</Box>), root.appendChild(document.createElement("p"))),
      await shown(component(() => () => <Box><b>a</b>{rows([1, 2], false)}</Box>), root.appendChild(document.createElement("p"))),
    ];
  });
  same(html(root), "<p><div><b>a</b><b>b</b> and <i>1</i><i>2</i></div></p><p><div><i>1</i><i>2</i></div></p><p><div><b>a</b><i>1</i><i>2</i></div></p>");
  same(said.map((line) => line.slice(0, 31)), ["A list has rows without a key: ", "A list has rows without a key: "]);
  for (const end of ends) end();
});
