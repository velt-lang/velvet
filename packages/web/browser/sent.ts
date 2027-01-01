// What the server's page brought: the values it loaded, those it still sends, and the late content that comes with them.

import { taken } from "velvet/core/wire";
import { takeover, taking } from "./owner";

/** What the server's inline scripts write to. */
interface Page {
  /** Each as `velvet/core/wire` writes it, with its shape. */
  data: Record<string, { v?: unknown; s?: unknown }>;
  /** The keys that are still on their way. */
  wait?: Record<string, number>;
  /** Loads that failed on the server, with what may be said of it. */
  failed?: Record<string, string>;
  /** Puts late content in its place. */
  late?: (id: number | string) => void;
}
export const page: Page = ((globalThis as any).__ui ??= { data: {} });

/** What to do when the late content with this number is in the page; null: its place has gone from the page. */
export const late = new Map<string, (() => void) | null>();

/** Late content that comes for a place that is gone is for nobody. */
export function gone(mark: string | null): void {
  if (mark !== null && late.has(mark)) late.set(mark, null);
}

function forget(key: string): void {
  delete page.data[key];
  delete page.failed?.[key];
  delete page.wait?.[key];
}

/** What the server has for `key`: its value, or why it failed; null: nothing. It is there for the takeover it was sent for, and later for the first who asks. */
export function sent(key: string): { value?: unknown; error?: Error } | null {
  const { data, failed = {} } = page;
  const it = Object.hasOwn(failed, key) ? { error: new Error(String(failed[key])) } : Object.hasOwn(data, key) ? { value: taken(data[key]) } : null;
  // (Two components may have asked for the same. What `taken` has made of a value it leaves as it is the second time.)
  if (it) {
    if (taking) taking.push(() => forget(key));
    else forget(key);
  }
  return it;
}

interface Waits {
  key: string;
  took(): boolean;
  refresh(): void;
}
/** Loads whose answer the server still sends. */
const waiting = new Set<Waits>();
/** Keys that a load has stopped waiting for: when their answer comes and nobody else wants it, it isn't kept, or it would be old when somebody asks. */
const left = new Set<string>();
/** Whether the answer is still on its way. Once the page is read to its end the server sends nothing more. */
export const awaited = (key: string): boolean => document.readyState === "loading" && Object.hasOwn(page.wait ?? {}, key);
export function wait(load: Waits): void {
  listen();
  waiting.add(load);
}
export function waitNoMore(load: Waits): void {
  if (waiting.delete(load)) left.add(load.key);
}

function arrived(): void {
  for (const load of [...waiting]) if (load.took()) waiting.delete(load);
}

/** The server has sent all it will, or its answer broke off: whoever still waits asks for itself. */
function ended(): void {
  // (Each stops waiting by that.)
  for (const load of waiting) load.refresh();
}

let heard: Page["late"];
/** From now on what comes late is taken over by whoever waits for it. */
function listen(): void {
  const put = page.late;
  if (put === undefined || put === heard) return;
  page.late = heard = (id) => {
    const key = String(id), then = late.get(key);
    late.delete(key);
    if (then === null) document.getElementById(`ui${id}`)?.remove();
    else put(id);
    // An error scope makes what is in it anew, which takes the values that came.
    const scope = key.startsWith("e");
    takeover(() => {
      if (scope) then?.();
      arrived();
      if (!scope) then?.();
    });
    for (const key of left) if (sent(key)) left.delete(key);
  };
  document.addEventListener("DOMContentLoaded", ended);
}
