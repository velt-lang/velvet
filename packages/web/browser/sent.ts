// What the server's page brought: the values it loaded, those it still sends, and the late content that comes with them.

import { flush } from "./signal";

/** What the server's inline scripts write to. */
interface Page {
  data: Record<string, unknown>;
  /** The keys that are still on their way. */
  wait?: Record<string, number>;
  /** Loads that failed on the server, with what may be said of it. */
  failed?: Record<string, string>;
  /** Puts late content in its place. */
  late?: (id: number | string) => void;
  /**
   * There while late content is held back, as somebody has been at a field in its place: puts it in. The server's script calls it when the page has loaded and no
   * script of the app has come.
   */
  kept?: () => void;
}
// (Its own, and not what the window has by that name: in a page that no server wrote, an element with the id `__ui` is found there.)
const own = globalThis as { __ui?: Page };
export const page: Page = Object.hasOwn(own, "__ui") ? own.__ui! : (own.__ui = { data: {} });

function forget(key: string): void {
  delete page.data[key];
  delete page.failed?.[key];
  delete page.wait?.[key];
}

/** What the server has for `key`: its value, or why it failed; null: nothing. It is there for all who ask in the same turn: two components may want the same. */
export function sent(key: string): { value?: unknown; error?: Error } | null {
  const { data, failed = {} } = page;
  const it = Object.hasOwn(failed, key) ? { error: new Error(String(failed[key])) } : Object.hasOwn(data, key) ? { value: data[key] } : null;
  if (it) queueMicrotask(() => forget(key));
  return it;
}

interface Waits {
  key: string;
  took(): boolean;
  refresh(): void;
  ask(): void;
}
/** Loads whose answer the server still sends. */
const waiting = new Set<Waits>();
/** Keys that a load has waited for: an answer that comes when nobody does, or a second time for another place, isn't kept, or it would be old when somebody asks. */
const left = new Set<string>();
/** Whether the answer is still on its way. Once the page is read to its end the server sends nothing more. */
export const awaited = (key: string): boolean => document.readyState === "loading" && Object.hasOwn(page.wait ?? {}, key);
export function wait(load: Waits): void {
  listen();
  waiting.add(load);
}
export function leave(load: Waits): void {
  if (waiting.delete(load)) left.add(load.key);
}
/** The page asks for `key` itself: gives who waited for the server's answer. */
export function waitNoMore(key: string): Waits[] {
  const all = [...waiting].filter((load) => load.key === key);
  for (const load of all) leave(load);
  delete page.wait?.[key];
  return all;
}

function arrived(): void {
  for (const load of [...waiting]) if (load.took()) leave(load);
}

/** The server has sent all it will, or its answer broke off: whoever still waits asks for itself. */
function ended(): void {
  // (All of one key stop waiting by that.)
  for (const load of waiting) load.refresh();
}

let heard: Page["late"];
/**
 * From now on what comes late is a load's answer like any other: who waits for it renders, and so keeps what is there, a field with what somebody has typed
 * above all. What the server wrote for it is for a page whose script isn't there yet.
 */
function listen(): void {
  const put = page.late;
  if (put === undefined || put === heard) return;
  // `document.currentScript`, whatever in the page has that name. (Asked for here: only a page has a document.)
  const running: (this: Document) => Element | null = Object.getOwnPropertyDescriptor(Document.prototype, "currentScript")!.get!;
  page.late = heard = (id) => {
    // The server's template is the nearest one before the script that says so; what something else put between the two is not ours. (Found by its place, not by
    // an id: a page has ids and names of its own.)
    let wrote = id === "" ? null : running.call(document);
    while (wrote && (wrote = wrote.previousElementSibling) && wrote.localName !== "template");
    wrote?.remove();
    arrived();
    flush();
    for (const key of left) forget(key);
  };
  document.addEventListener("DOMContentLoaded", ended);
}
