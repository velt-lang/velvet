// web (internal): what the page's own tests are written with. They run in a browser (run.mjs), each in an element of its own.

import { mount } from "velvet/web/page";
import { said } from "../cursor";

type Test = [name: string, run: (root: HTMLElement) => Promise<void> | void];
const all: Test[] = [];

export function test(...it: Test): void {
  all.push(it);
}

/** After all that waits has had its turn: microtasks, and what they began. */
export const settled = (): Promise<void> => new Promise((done) => {
  const c = new MessageChannel();
  c.port1.onmessage = () => done();
  c.port2.postMessage(0);
});

export function same(seen: unknown, wanted: unknown): void {
  const [a, b] = [JSON.stringify(seen), JSON.stringify(wanted)];
  if (a !== b) throw new Error(`seen ${a}, wanted ${b}`);
}

/** What the page has in `root`. */
export const html = (root: Element): string => root.innerHTML;
export const press = (root: Element, what = "button"): void => root.querySelector<HTMLElement>(what)!.click();

/** `app` shown in `root`, for a test that ends it itself or not at all. */
export async function shown(app: Parameters<typeof mount>[0], root: HTMLElement): Promise<() => void> {
  const end = mount(app, root);
  await settled();
  return end;
}

/** Answers that a test gives when it wants to. */
export class Outside {
  readonly asked: { signal: AbortSignal; answer: (v: string) => void; refuse: (why: string) => void }[] = [];
  ask = ({ signal }: { signal: AbortSignal }): Promise<string> =>
    new Promise((answer, no) => { this.asked.push({ signal, answer, refuse: (why) => no(new Error(why)) }); });
}

/** Errors that nobody took, until the test has looked at them. */
export const unheard: string[] = [];
addEventListener("error", (e) => {
  unheard.push(e.error instanceof Error ? e.error.message : e.message);
  e.preventDefault();
});
addEventListener("unhandledrejection", (e) => {
  unheard.push(`rejected: ${e.reason?.message ?? e.reason}`);
  e.preventDefault();
});

// (A page that had to be mended looks right afterwards: who doesn't expect it has to hear of it.)
const { warn } = console;
console.warn = (...what: unknown[]) => {
  unheard.push(`warned: ${what[0]}`);
  warn(...what);
};

/** What each test said, for run.mjs: its name, and why it is red or null. */
export async function results(only: string): Promise<[string, string | null][]> {
  const out: [string, string | null][] = [];
  for (const [name, run] of all) {
    if (!name.includes(only)) continue;
    const root = document.createElement("div");
    document.body.replaceChildren(root);
    unheard.length = 0;
    said.once = false;
    let why: string | null = null;
    try {
      await run(root);
      await settled();
      if (unheard.length > 0) why = `an error or a warning that nobody took: ${unheard.join("; ")}`;
    } catch (e) {
      why = e instanceof Error ? e.message : String(e);
    }
    out.push([name, why]);
  }
  return out;
}
