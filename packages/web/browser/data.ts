// Data that comes later, `useData` of a context: what a page asks for itself, or takes from what the server sent.

import type { Context } from "./cx";
import { Cursor } from "./cursor";
import { awaited, gone, late, sent, wait, waitNoMore } from "./sent";
import { Signal, unread } from "./signal";

export type DataKey = string | (string | number | boolean | null)[] | null;
export type Keyed = DataKey | (() => DataKey);
export type Load<T> = (context: { signal: AbortSignal }) => Promise<T>;
interface Arms<T, R> {
  idle?: () => R;
  pending?: () => R;
  error?: (error: Error, retry: () => void) => R;
  ready: (value: T) => R;
}

/** As a server writes it: the page finds its value by it. "": nothing to load yet. */
function textOf(key: DataKey): string {
  return key === null ? "" : typeof key === "string" ? key : JSON.stringify(key);
}

type Is = "idle" | "pending" | "ready" | "errored";
/** A new object for each answer, so that whoever shows the old one is told. */
interface Now<T> {
  is: Is;
  value?: T;
  error: Error | null;
}

/** The load of the key of now: an answer to an older key, or to an older question, is nobody's. */
export class AsyncState<T> {
  /** Of the question of now; "": none, also after the end. */
  key = "";
  /** What is shown: a value that is asked for once more is shown until the new one is there. */
  private now = new Signal<Now<T>>({ is: "idle", error: null });
  private asks = new Signal(false);
  /** Ends the question that is under way. */
  private under: AbortController | null = null;

  constructor(private keyed: Keyed, private load: Load<T>, private told: () => void) {
    this.follow();
  }

  get state(): Is | "refreshing" {
    const { is } = this.now.value;
    return is === "ready" && this.asks.value ? "refreshing" : is;
  }
  get value(): T | undefined {
    return this.now.value.value;
  }
  get error(): Error | null {
    return this.now.value.error;
  }

  /** Nothing is asked that has no answer yet, also not once more, or nobody wants one any more. */
  get there(): boolean {
    return this.key === "" || (this.now.peek().is !== "pending" && !this.asks.peek());
  }

  /** Run again when the key may be another one. */
  follow(): void {
    const { keyed } = this, key = textOf(typeof keyed === "function" ? keyed() : keyed);
    if (key === this.key) return;
    unread(() => {
      this.end();
      this.key = key;
      this.put(key === "" ? "idle" : "pending");
      if (key === "" || this.took()) return;
      if (awaited(key)) wait(this);
      else this.ask();
    });
  }

  /** Takes what the server sent, if it is there. */
  took(): boolean {
    const it = sent(this.key);
    if (it) this.put(it.error ? "errored" : "ready", it.value as T, it.error);
    return it !== null;
  }

  refresh = (): void => {
    if (this.key === "") return;
    waitNoMore(this);
    const { is, value, error } = this.now.peek();
    if (is !== "ready") this.put("pending", value, error);
    this.ask();
  };

  private ask(): void {
    this.under?.abort();
    const mine = (this.under = new AbortController());
    this.asks.value = true;
    const answer = (is: Is, value?: T, error?: Error): void => {
      if (this.under !== mine) return;
      this.under = null;
      this.put(is, value, error);
      this.told();
    };
    // (What throws at once has failed as what is refused later.)
    unread(async () => this.load({ signal: mine.signal })).then(
      (v) => answer("ready", v),
      (e) => answer("errored", this.now.peek().value, e instanceof Error ? e : new Error(String(e))),
    );
  }

  private put(is: Is, value?: T, error: Error | null = null): void {
    this.now.value = { is, value, error };
    this.asks.value = false;
  }

  /** Nobody wants an answer any more. */
  end(): void {
    waitNoMore(this);
    this.key = "";
    const { under } = this;
    this.under = null;
    under?.abort();
  }

  match<R>(arms: Arms<T, R>): R | undefined {
    const { is, value, error } = this.now.value;
    if (is === "ready") return arms.ready(value as T);
    if (is === "errored") {
      if (arms.error === undefined) throw error;
      return arms.error(error!, this.refresh);
    }
    return ((is === "idle" && arms.idle) || arms.pending)?.();
  }
}

/** Every load of what the page shows, or has begun. */
export const live = new Set<AsyncState<any>>();
/** What the texts of all keys begin with that `key` covers, by whole parts; a text alone is the list of it. */
const begins = (key: string): string => `${(/^\[.*\]$/s.test(key) ? key : JSON.stringify([key])).slice(0, -1)},`;

/** The rules: packages/core/src/refresh.velt. */
export function refreshLoads(keys: string[]): void {
  // (A load that has no key asks for nothing.)
  for (const data of [...live]) if (keys.some((key) => key !== "" && begins(data.key).startsWith(begins(key)))) data.refresh();
}

/** The loads of one component. */
export class Loads {
  private all: AsyncState<any>[] = [];
  constructor(private cx: Context) {}

  add<T>(key: Keyed, load: Load<T>, late = false): AsyncState<T> {
    const { cx } = this, { own } = cx, unseen = own.within;
    const data = new AsyncState<T>(key, load, () => unseen?.look());
    if (!late) unseen?.load(() => data.there);
    if (data.state !== "idle") this.all.push(data);
    live.add(data);
    own.onEnd(() => {
      live.delete(data);
      data.end();
      // (What is begun waits for it no longer: its component has failed, or went.)
      unseen?.look();
    });
    if (typeof key === "function") cx.effect(() => data.follow());
    return data;
  }

  /**
   * Around what waits for late data the server put marks. Once the data has come what stands between them is another, and is taken over as the rest was:
   * what this gives is called when the first is taken over, with how to take over anew.
   */
  halves(at: Cursor): ((again: (at: Cursor) => void) => void) | null {
    const id = this.all.length > 0 ? at.mark : null;
    if (id === null) return null;
    const mark = at.skip();
    return (again) => {
      if (at.mark !== `/${id}`) return;
      at.skip();
      if (this.all.every((a) => a.there)) return;
      late.set(id, () => again(new Cursor(mark.parentNode, mark.nextSibling, true)));
      this.cx.own.onEnd(() => gone(id));
    };
  }
}
