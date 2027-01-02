// The common apps' own: the world outside, which answers when the test says so and not after a time.

import { say } from "./said";

class Question {
  readonly key: string;
  readonly good: (value: string) => void;
  readonly bad: (error: Error) => void;

  constructor(key: string, good: (value: string) => void, bad: (error: Error) => void) {
    this.key = key;
    this.good = good;
    this.bad = bad;
  }
}

let open: Question[] = [];

/** A question to the outside, `key`; the steps `answer` and `refuse` end it. */
export function ask(key: string): Promise<string> {
  say(`asks ${key}`);
  return new Promise<string>((good, bad) => {
    open.push(new Question(key, good, bad));
  });
}

/** The oldest open question of this key, which is open no more; undefined: nobody asked. */
function next(key: string): Question | undefined {
  const found = open.find((q) => q.key === key);
  open = open.filter((q) => q !== found);
  return found;
}

/** Before an app begins where another has been: a question that one left open would take the answer. */
export function forget(): void {
  open = [];
}

/** Whether somebody had asked. */
export function answer(key: string, value: string): boolean {
  const q = next(key);
  q?.good(value);
  return q !== undefined;
}

export function refuse(key: string, why: string): boolean {
  const q = next(key);
  q?.bad(new Error(why));
  return q !== undefined;
}
