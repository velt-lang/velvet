// velvet/rpc, a page's half: `useForm`, a form's state. Explained in src/form.velt, whose names and rules these are.

import { InputError } from "./errors";
import type { Issue } from "./errors";

interface Cell<V> {
  value: V;
}
interface Context {
  signal: <V>(value: V) => Cell<V>;
}
type Line = ((input: unknown) => Promise<unknown>) & { action: string };

export const useForm = (to: Line, { signal }: Context) => {
  const issues = signal<Issue[]>([]);
  const error = signal<Error | null>(null);
  const pending = signal(false);
  const result = signal<unknown[]>([]);
  const issue = (name: string) => issues.value.find((i) => i.field === name)?.says ?? null;
  // (While one is under way there is no other.)
  const send = async (input: unknown) => {
    if (pending.value) return;
    pending.value = true;
    try {
      result.value = [await to(input)];
      issues.value = [];
      error.value = null;
    } catch (e) {
      const all = e instanceof InputError ? e.issues : [];
      const whole = all.find((i) => i.field === "");
      issues.value = all;
      error.value = e instanceof InputError ? (whole ? new Error(whole.says) : null) : e instanceof Error ? e : new Error(`${e}`);
    }
    pending.value = false;
  };
  return {
    to,
    form: { action: to.action, method: "post", onSubmit: async () => {} },
    field: (name: string) => ({ name, value: "", "aria-invalid": issue(name) !== null }),
    issue,
    get error() {
      return error.value;
    },
    get pending() {
      return pending.value;
    },
    get result() {
      return result.value[0];
    },
    send,
  };
};
