// Data that comes later, `useData` of a context: what a page asks for itself, or takes from what the server sent.

import { loading, type Context } from "./cx";
import type { Place } from "./part";
import { live } from "./refresh";
import { awaited, leave, sent, wait, waitNoMore } from "./sent";
import { Signal, unread } from "velvet/reactive/page/signal";

export type DataKey = string | (string | number | boolean | null)[] | null;
export type Keyed = DataKey | (() => DataKey);
export interface DataOptions {
  late?: boolean;
  keepPrevious?: boolean;
}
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

/** What is asked under one key, for all who wait for it. The rules: packages/core/src/question.velt. */
export interface Question {
  who: Set<AsyncState<any>>;
  under: AbortController;
  /** It is another thing now: who wants it next asks anew, for all who wait. */
  old?: boolean;
}

/** The load of the key of now: an answer to an older key, or to an older question, is nobody's. */
export class AsyncState<T> {
  /** Of the question of now; "": none, also after the end. */
  key = "";
  /** What is shown: a value that is asked for once more is shown until the new one is there. */
  private now = new Signal<Now<T>>({ is: "idle", error: null });
  private asks = new Signal(false);
  /** What is shown was found for another key: after an error it would pass for this one's. */
  private older?: boolean;

  /** `all`: what the app asks now, by its keys. */
  constructor(private keyed: Keyed, private load: Load<T>, private all: Map<string, Question>, private told: () => void, private keeps?: boolean) {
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
    return !this.key || (this.now.peek().is !== "pending" && !this.asks.peek());
  }

  /** Run again when the key may be another one. */
  follow(): void {
    const { keyed } = this, key = textOf(typeof keyed === "function" ? keyed() : keyed);
    if (key === this.key) return;
    unread(() => {
      this.end();
      this.key = key;
      // (`keeps`: what was found stays until the next answer, and is asked for anew. Without a key nothing does, nor what was there before an error.)
      if (!key || !this.keeps || this.now.peek().is !== "ready") this.put(key ? "pending" : "idle");
      else this.older = true;
      if (!key || this.took()) return;
      // (What is kept is asked for anew meanwhile, whoever asks: the server, or the page.)
      this.asks.value = true;
      awaited(key) ? wait(this) : this.ask();
    });
  }

  /** Takes what the server sent, if it is there. */
  took(): boolean {
    const it = sent(this.key);
    if (it) this.put(it.error ? "errored" : "ready", it.value as T, it.error);
    return it !== null;
  }

  refresh = (): void => {
    this.spoil();
    this.again();
  };
  spoil(): void {
    const q = this.all.get(this.key);
    if (q) q.old = true;
  }
  /** Asks once more, or waits with who has done so since it was spoilt. */
  again(): void {
    const { key } = this;
    if (!key) return;
    const { is, value, error } = this.now.peek();
    if (is !== "ready") this.put("pending", value, error);
    this.ask();
    // Nobody takes the server's answer any more.
    for (const other of waitNoMore(key)) other.ask();
  }

  ask(): void {
    const { all, key } = this, was = all.get(key), who = was?.who ?? new Set();
    who.add(this);
    this.asks.value = true;
    if (was && !was.old) return;
    was?.under.abort();
    const mine: Question = { who, under: new AbortController() };
    all.set(key, mine);
    const answer = (is: Is, value?: T, error?: Error): void => {
      if (all.get(key) !== mine) return;
      all.delete(key);
      for (const a of who) {
        a.put(is, a.older || !error ? value : a.now.peek().value, error);
        a.told();
      }
    };
    // (What throws at once has failed as what is refused later.)
    unread(async () => this.load({ signal: mine.under.signal })).then(
      (v) => answer("ready", v),
      (e) => answer("errored", undefined, e instanceof Error ? e : new Error(String(e))),
    );
  }

  private put(is: Is, value?: T, error: Error | null = null): void {
    this.now.value = { is, value, error };
    this.asks.value = this.older = false;
  }

  /** It wants no answer any more. The question ends with the last who did. */
  end(): void {
    const { all, key } = this, q = all.get(key);
    leave(this);
    this.key = "";
    if (q?.who.delete(this) && q.who.size === 0) {
      all.delete(key);
      q.under.abort();
    }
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

/** The loads of one component. */
export class Loads {
  private all: AsyncState<any>[] = [];
  constructor(private cx: Context) {}

  add<T>(key: Keyed, load: Load<T>, options?: DataOptions): AsyncState<T> {
    const { cx } = this, { own } = cx, unseen = own.within;
    const data = new AsyncState<T>(key, load, (own.app.asked ??= new Map()), () => unseen?.look(), options?.keepPrevious);
    options?.late || unseen?.load(() => data.there);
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

  /** Around what waits for late data the server put marks: goes past the first, and gives what goes past the other. */
  marks(at: Place): (() => void) | null {
    const id = this.all.length > 0 ? at.mark : null;
    if (id === null) return null;
    at.skip();
    return () => void (at.mark === `/${id}` && at.skip());
  }
}
loading.of = (cx) => new Loads(cx);
