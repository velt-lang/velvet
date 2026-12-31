// Data that comes later: what a page asks for itself, or takes from what the server sent.

import { awaited, sent, wait, waitNoMore } from "./sent";
import { Signal, unread } from "./signal";

export type DataKey = string | (string | number | boolean | null)[] | null;
export type Keyed = DataKey | (() => DataKey);
type Load<T> = (context: { signal: AbortSignal }) => Promise<T>;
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

/** The load of the key of now: an answer to an older key, or to an older question, is nobody's. */
export class AsyncState<T> {
  private key = "";
  /** What is shown: a value that is asked for once more is shown until the new one is there. */
  private shows = new Signal<"idle" | "pending" | "ready" | "errored">("idle");
  private asks = new Signal(false);
  /** The last answer; a new object for each, so that whoever shows the old one is told. */
  private last = new Signal<{ value: T } | null>(null);
  private why = new Signal<Error | null>(null);
  /** Ends the question that is under way. */
  private under: AbortController | null = null;

  constructor(private keyed: Keyed, private load: Load<T>, private told: () => void) {
    this.follow();
  }

  get state(): "idle" | "pending" | "ready" | "refreshing" | "errored" {
    const is = this.shows.value;
    return is === "ready" && this.asks.value ? "refreshing" : is;
  }
  get value(): T | undefined {
    return this.last.value?.value;
  }
  get error(): Error | null {
    return this.why.value;
  }

  /** Nothing is asked that has no answer yet. */
  get there(): boolean {
    return this.shows.peek() !== "pending";
  }

  /** Run again when the key may be another one. */
  follow(): void {
    const { keyed } = this, key = textOf(typeof keyed === "function" ? keyed() : keyed);
    if (key === this.key) return;
    unread(() => {
      this.end();
      this.key = key;
      this.last.value = null;
      this.why.value = null;
      this.shows.value = key === "" ? "idle" : "pending";
      if (key === "" || this.took()) return;
      if (awaited(key)) wait(this);
      else this.ask();
    });
  }

  /** Takes what the server sent, if it is there. */
  took(): boolean {
    const it = sent(this.key);
    if (it === null) return false;
    if (it.error !== undefined) this.failed(it.error);
    else this.came(it.value as T);
    return true;
  }

  refresh = (): void => {
    if (this.key === "") return;
    waitNoMore(this);
    if (this.shows.peek() !== "ready") this.shows.value = "pending";
    this.ask();
  };

  private ask(): void {
    this.under?.abort();
    const mine = (this.under = new AbortController()), { signal } = mine;
    this.asks.value = true;
    const answer = (then: () => void): void => {
      if (this.under !== mine) return;
      this.under = null;
      then();
      this.told();
    };
    let asked: Promise<T>;
    try {
      asked = unread(() => this.load({ signal }));
    } catch (e) {
      asked = Promise.reject(e);
    }
    asked.then(
      (v) => answer(() => this.came(v)),
      (e) => answer(() => this.failed(e instanceof Error ? e : new Error(String(e)))),
    );
  }

  private came(value: T): void {
    this.last.value = { value };
    this.why.value = null;
    this.asks.value = false;
    this.shows.value = "ready";
  }
  private failed(why: Error): void {
    this.why.value = why;
    this.asks.value = false;
    this.shows.value = "errored";
  }

  /** Nobody wants an answer any more. */
  end(): void {
    waitNoMore(this);
    const { under } = this;
    this.under = null;
    under?.abort();
  }

  match<R>(arms: Arms<T, R>): R | undefined {
    const is = this.shows.value;
    if (is === "idle") return (arms.idle ?? arms.pending)?.();
    if (is === "pending") return arms.pending?.();
    if (is === "ready") return arms.ready(this.last.value!.value);
    const why = this.why.value!;
    if (arms.error === undefined) throw why;
    return arms.error(why, this.refresh);
  }
}
