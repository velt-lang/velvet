// Signals of a page: a signal knows what read it. One page, one thread, so what is running now may be a module variable here.

/** What has to happen before a reader's value counts: nothing, a look at what it read, or work. */
const CLEAN = 0, CHECK = 1, DIRTY = 2;
type State = 0 | 1 | 2;

/** Who read a value. `of`: the computed value it is, which may turn out to be the same after all. */
export class Readers extends Set<Reader> {
  constructor(readonly of: Computed<any> | null = null) {
    super();
  }
}
export interface Reader {
  sources: Readers[] | null;
  stale(how: State): void;
}

let reader: Reader | null = null;

/** Runs `run` with its reads kept for `who` (null: nobody). */
function reading<T>(who: Reader | null, run: () => T): T {
  const outer = reader;
  reader = who;
  try {
    return run();
  } finally {
    reader = outer;
  }
}

/** A value that can be read and written: a signal, or a field of a followed object. */
export interface Place {
  value: any;
}
let looks = false, seen: Place | null = null;

/** The place that `read` read last, for `model={() => state.name}`; null: none. */
export function placeOf(read: () => unknown): Place | null {
  const outer = seen, was = looks;
  looks = true;
  seen = null;
  try {
    reading(null, read);
    return seen;
  } finally {
    looks = was;
    seen = outer;
  }
}
export function noted(make: () => Place): void {
  if (looks) seen = make();
}

declare const __DEV__: boolean;

/** Reads while a page is built: a setup runs once, so nothing would ever follow them. */
const building: Reader = { sources: null, stale() {} };

export const unread = <T>(run: () => T): T => reading(null, run);
export const build = <T>(run: () => T): T => reading(building, run);

/** Who reads now; null: nobody who should be told. */
export const readerNow = (): Reader | null => (reader === building ? null : reader);
export const inBuild = (): boolean => reader === building;

/** Notes who reads in `readers` (made at the first), and gives them back. */
export function track(readers: Readers | null, of: Computed<any> | null = null): Readers | null {
  if (reader === null || reader === building) return readers;
  readers ??= new Readers(of);
  if (!readers.has(reader)) {
    readers.add(reader);
    (reader.sources ??= []).push(readers);
  }
  return readers;
}

function forget(who: Reader): void {
  if (who.sources === null) return;
  for (const readers of who.sources) readers.delete(who);
  who.sources = null;
}

export function tell(readers: Readers | null, how: State = DIRTY): void {
  if (readers !== null && readers.size > 0) for (const r of [...readers]) r.stale(how);
}

/** Whether something that `who` read has another value. In the order of reading, so that a guard keeps guarding. */
function changed(who: { state: State; sources: Readers[] | null }): boolean {
  if (who.state === CHECK) {
    for (const s of who.sources ?? []) {
      s.of?.refresh();
      if ((who.state as State) === DIRTY) return true;
    }
    who.state = CLEAN;
  }
  return who.state === DIRTY;
}

export class Signal<T> {
  private readers: Readers | null = null;
  constructor(private now: T) {}

  get value(): T {
    if (looks) seen = this;
    this.readers = track(this.readers);
    return this.now;
  }

  set value(next: T) {
    if (Object.is(next, this.now)) return;
    this.now = next;
    tell(this.readers);
  }

  /** The value of this moment, which nobody follows. */
  peek(): T {
    return this.now;
  }
}

export class Computed<T> implements Reader {
  sources: Readers[] | null = null;
  state: State = DIRTY;
  private readers: Readers | null = null;
  private now: T | undefined = undefined;
  private failed: { error: unknown } | null = null;
  constructor(private make: () => T) {}

  stale(how: State): void {
    const was = this.state;
    if (how > was) this.state = how;
    if (was === CLEAN) tell(this.readers, CHECK);
  }

  /** Brings it up to date. */
  refresh(): void {
    if (!changed(this)) return;
    forget(this);
    this.state = CLEAN;
    const old = this.now, had = this.failed;
    try {
      this.now = reading(this, this.make);
      this.failed = null;
    } catch (error) {
      this.failed = { error };
    }
    if (!Object.is(old, this.now) || had !== this.failed) tell(this.readers, DIRTY);
  }

  get value(): T {
    this.refresh();
    this.readers = track(this.readers, this);
    if (this.failed !== null) throw this.failed.error;
    return this.now as T;
  }

  peek(): T {
    return reading(null, () => this.value);
  }
}

export class Effect implements Reader {
  sources: Readers[] | null = null;
  state: State = CLEAN;
  waits = false;
  private ended = false;
  private runs = false;
  /** How often it had its turn in the flush of now. */
  private times = 0;
  private flush = 0;
  /** `depth`: of its owner, parents run first; `renders`: a component's render function, which runs after its effects. */
  constructor(private run: () => void, readonly depth = 0, readonly renders = false, made?: (e: Effect) => void) {
    made?.(this);
    this.go();
  }

  go(): void {
    this.waits = false;
    if (this.ended) return;
    forget(this);
    this.state = CLEAN;
    this.runs = true;
    try {
      reading(this, this.run);
    } finally {
      this.runs = false;
      // It may have ended in the middle, and read more after that.
      if (this.ended) forget(this);
    }
  }

  /** Its turn has come, in the flush with this number. */
  turn(flush: number): void {
    if (!this.waits) return;
    this.waits = false;
    this.times = this.flush === flush ? this.times + 1 : 1;
    this.flush = flush;
    if (this.times > ROUNDS) throw new Error("effects change each other without end");
    if (!this.ended && changed(this)) this.go();
  }

  stale(how: State): void {
    // What it writes itself doesn't run it again.
    if (this.ended || this.runs) {
      if (__DEV__ && this.runs && this.renders && !this.ended) console.error(new Error(WROTE));
      return;
    }
    if (how > this.state) this.state = how;
    if (this.waits) return;
    this.waits = true;
    later(this);
  }

  end(): void {
    this.ended = true;
    this.waits = false;
    forget(this);
  }
}

/** What a development build says of a render that writes what it has read. (A component that is set up or rendered for the first time in it counts as the render.) */
const WROTE = "A value was written while the component that shows it was rendering, so the page shows the one of before. Write it in a handler or an effect, or work it out with computed(…).";

/** What waits, by its turn: parents before children, and in a component the effects before the render. */
const turns: Effect[][] = [];
let lowest = 0, asked = false, flushes = 0;
const ROUNDS = 100;
let clockOf: (flush: () => void) => void = (run) => queueMicrotask(() => {
  try {
    run();
  } catch (error) {
    reportError(error);
  }
});
/** `later` is given `flush` when the first thing starts to wait, and calls it once. */
export function clock(later: (flush: () => void) => void): void {
  clockOf = later;
}

function later(e: Effect): void {
  const turn = e.depth * 2 + (e.renders ? 1 : 0);
  while (turns.length <= turn) turns.push([]);
  turns[turn].push(e);
  if (turn < lowest) lowest = turn;
  if (asked) return;
  asked = true;
  clockOf(flush);
}

/** Runs what waits; what that makes stale runs in the same flush. The first error that nobody took is thrown when all have run. */
export function flush(): void {
  const errors: unknown[] = [];
  flushes++;
  lowest = 0;
  while (lowest < turns.length) {
    const at = lowest, now = turns[at];
    if (now.length === 0) {
      lowest++;
      continue;
    }
    turns[at] = [];
    for (let i = 0; i < now.length; i++) {
      if (lowest < at) {
        turns[at].unshift(...now.slice(i));
        break;
      }
      try {
        now[i].turn(flushes);
      } catch (error) {
        errors.push(error);
      }
    }
  }
  asked = false;
  for (const error of errors.slice(1)) reportError(error);
  if (errors.length > 0) throw errors[0];
}

export const signal = <T>(value: T): Signal<T> => new Signal(value);
export const computed = <T>(make: () => T): Computed<T> => new Computed(make);
