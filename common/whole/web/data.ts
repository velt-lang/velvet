// Data that comes later: what the server's page brought, what it still sends, and what the page asks for itself.

import { page, take, waiting } from "./owner";
import { Signal, unread } from "./signal";

/** What to do when the late content with this number is in the page; null: its place has gone from the page. */
export const late = new Map<string, (() => void) | null>();

/** One load of one key. */
export class Loaded<T> {
  readonly state = new Signal<"pending" | "errored" | "ready">("pending");
  readonly times = new Signal(0);
  value: T | undefined = undefined;
  error: Error | null = null;
  constructor(readonly key: string, private start: (key: string) => Promise<T>, private told: () => void) {
    if (this.took()) return;
    if (page.wait !== undefined && key in page.wait) waiting.set(key, this);
    else this.reload();
  }

  get there(): boolean {
    return unread(() => this.state.value) !== "pending";
  }

  took(): boolean {
    if (page.failed !== undefined && this.key in page.failed) {
      this.error = new Error(String(page.failed[this.key]));
      delete page.failed[this.key];
      delete page.wait?.[this.key];
      this.state.value = "errored";
      return true;
    }
    if (!(this.key in page.data)) return false;
    this.value = take(this.key) as T;
    this.state.value = "ready";
    return true;
  }

  /** Asks again; a value that is there stays until then. */
  reload = (): void => {
    if (unread(() => this.state.value) !== "ready") this.state.value = "pending";
    unread(() => this.start(this.key)).then(
      (v) => {
        this.value = v;
        this.state.value = "ready";
        this.times.value += 1;
        this.told();
      },
      (e) => {
        this.error = e instanceof Error ? e : new Error(String(e));
        this.state.value = "errored";
        this.told();
      },
    );
  };
}

interface Arms<T> {
  idle?: () => any;
  pending?: () => any;
  error?: (error: Error, retry: () => void) => any;
  ready: (value: T) => any;
}

/** The load of the key of now: an answer to an older key is nobody's. */
export class Data<T> {
  readonly first: Loaded<T> | null;
  private now: Signal<Loaded<T> | null>;
  constructor(private key: () => string | null, private load: (key: string) => Promise<T>, private told: () => void) {
    const key0 = unread(key);
    this.first = key0 === null ? null : new Loaded(key0, load, told);
    this.now = new Signal(this.first);
  }

  /** Nothing is asked that has no answer yet. */
  get there(): boolean {
    return this.now.peek()?.there ?? true;
  }

  follow(): void {
    const key = this.key(), old = this.now.peek();
    if (key === (old?.key ?? null)) return;
    unread(() => { this.now.value = key === null ? null : new Loaded(key, this.load, this.told); });
  }

  refresh(): void {
    unread(() => this.now.value)?.reload();
  }

  match(arms: Arms<T>): any {
    const l = this.now.value;
    if (l === null) return (arms.idle ?? arms.pending)?.();
    const is = l.state.value;
    if (l.times.value >= 0 && is === "ready") return arms.ready(l.value as T);
    if (is === "pending") return arms.pending?.();
    if (arms.error === undefined) throw l.error;
    return arms.error(l.error!, l.reload);
  }
}
