// velvet/use, a page's half: the state of a form. Explained in src/form.velt, whose names and rules these are.

export interface Issue {
  field: string;
  says: string;
}

interface Cell<V> {
  value: V;
}
interface Context {
  signal: <V>(value: V) => Cell<V>;
}
type Values = Record<string, unknown>;
interface Options {
  first?: Values;
  rules?: (values: Values, issues: Issues) => void;
  send: (values: unknown) => Promise<unknown>;
}
export interface Over {
  action: string;
  issuesOf: (error: unknown) => Issue[] | null;
  issues: Issue[] | null;
  error: string | null;
}

export class Issues {
  readonly all: Issue[] = [];
  wrong(field: string, says: string) {
    this.all.push({ field, says });
  }
  whole(says: string) {
    this.all.push({ field: "", says });
  }
}

const NO_FIELDS = "this form has no fields: useForm was given no `first` values";

export const useForm = (options: Options, { signal }: Context, over: Over | null = null) => {
  const values = signal<Values | undefined>(options.first && { ...options.first });
  const told = signal<Issue[]>(over?.issues ?? []);
  const touched = signal<string[]>([]);
  const tried = signal(!!over && (!!over.issues || over.error !== null));
  const dirty = signal(false);
  const error = signal<Error | null>(over?.error == null ? null : new Error(over.error));
  const pending = signal(false);
  const result = signal<unknown[]>([]);
  const all = () => {
    if (!values.value) throw new Error(NO_FIELDS);
    return values.value;
  };
  const check = (of: Values) => {
    const issues = new Issues();
    options.rules?.(of, issues);
    return issues.all;
  };
  // (The values are another object after each change, so a render that read them runs again, and the rules run once for each.)
  let [checked, found]: [unknown, Issue[]] = [null, []];
  // (Counts the resets: an answer that comes after one is thrown away.)
  let round = 0;
  const rules = () => {
    const now = values.value;
    if (now && now !== checked) found = check(now);
    checked = now;
    return found;
  };
  const said = (name: string) => (rules().find((i) => i.field === name) ?? told.value.find((i) => i.field === name))?.says ?? null;
  const shown = (name: string) => (tried.value || touched.value.includes(name) ? said(name) : null);
  // (That there are no fields is said where one is asked for, and not when somebody types into it.)
  const model = (name: string) => (all() && {
    get value() {
      return all()[name];
    },
    set value(next: unknown) {
      if (Object.is(all()[name], next)) return;
      values.value = { ...all(), [name]: next };
      dirty.value = true;
      if (told.value.some((i) => i.field === name)) told.value = told.value.filter((i) => i.field !== name);
    },
    peek: () => all()[name],
  });
  const send = async (input?: unknown) => {
    tried.value = true;
    if (pending.value) return;
    if (input === undefined && !values.value) {
      error.value = new Error(NO_FIELDS);
      return;
    }
    const at = round;
    const sent = input === undefined ? all() : input;
    const wrong = check(sent as Values);
    if (wrong.length) {
      told.value = input === undefined ? [] : wrong;
      return;
    }
    pending.value = true;
    try {
      const got = await options.send(sent);
      if (at !== round) return;
      result.value = [got];
      told.value = [];
      error.value = null;
    } catch (e) {
      if (at !== round) return;
      const issues = over?.issuesOf(e) ?? null;
      const whole = issues?.find((i) => i.field === "");
      told.value = issues ?? [];
      error.value = issues ? (whole ? new Error(whole.says) : null) : e instanceof Error ? e : new Error(`${e}`);
    }
    pending.value = false;
  };
  const onSubmit = async (event: { preventDefault(): void }) => {
    event.preventDefault();
    await send();
  };
  return {
    get values() {
      return all();
    },
    model,
    field: (name: string) => ({
      name,
      model: model(name),
      "aria-invalid": shown(name) !== null,
      onBlur: () => {
        if (!touched.value.includes(name)) touched.value = [...touched.value, name];
      },
    }),
    issue: said,
    shown,
    touched: (name: string) => touched.value.includes(name),
    get valid() {
      return !rules().length;
    },
    get dirty() {
      return dirty.value;
    },
    get tried() {
      return tried.value;
    },
    get pending() {
      return pending.value;
    },
    get error() {
      const whole = tried.value ? rules().find((i) => i.field === "") : undefined;
      return whole ? new Error(whole.says) : error.value;
    },
    get result() {
      return result.value[0];
    },
    form: over ? { action: over.action, method: "post", onSubmit } : { onSubmit },
    send,
    reset(first?: Values) {
      const again = first ?? options.first;
      values.value = again && { ...again };
      told.value = [];
      touched.value = [];
      tried.value = false;
      dirty.value = false;
      error.value = null;
      pending.value = false;
      round += 1;
      result.value = [];
    },
  };
};
