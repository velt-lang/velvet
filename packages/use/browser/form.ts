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
  texts: Typed[] | null;
}
export interface Typed {
  field: string;
  text: string;
  says: string;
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

// A field that a press leaves says what is wrong with it only when that press is over. The press moves the focus before it is released, and a
// message that came at once would move the button away from under it: the press would miss. Left by the keyboard, a field speaks at once.
let pressing = false;
// (What waits holds its form until the press ends, and writes to it then once more, also when the form has gone meanwhile: nobody reads that.)
let waiting: (() => void)[] = [];
let hearing = false;
const over = () => {
  pressing = false;
  const all = waiting;
  waiting = [];
  for (const run of all) run();
};
type Hears = { addEventListener(name: string, heard: (event: { button?: number }) => void, first: boolean): void };
/** Once for all forms of a page, at the first one. Never taken away: a setup's context says nothing of a form that has gone. */
const hear = () => {
  const page = (globalThis as { document?: Hears }).document;
  if (hearing || !page) return;
  hearing = true;
  // (The main button alone: another one's release may go to a menu, and is never heard.)
  const begun = (event: { button?: number }) => {
    if (event?.button) return;
    over();
    pressing = true;
  };
  // (One task later: the click that belongs to the release has been handed out by then.)
  const ended = () => {
    if (pressing) setTimeout(over);
  };
  // A finger's tap is over as a pointer before the focus moves: the mouse's events that follow it are the press then.
  for (const name of ["pointerdown", "mousedown"]) page.addEventListener(name, begun, true);
  for (const name of ["pointerup", "mouseup", "click"]) page.addEventListener(name, ended, true);
  // A press whose release the page never hears (a dialog took it, another window came forward) is over with the next key, and when the window
  // loses the focus: or a field left by the keyboard afterwards would say nothing.
  for (const name of ["pointercancel", "keydown"]) page.addEventListener(name, over, true);
  (globalThis as Partial<Hears>).addEventListener?.("blur", over, false);
};

const NO_FIELDS = "this form has no fields: useForm was given no `first` values";

export const useForm = ({ signal }: Context, options: Options, over: Over | null = null) => {
  // (None or one, in a list: a signal of an object is that object itself in a page, and has no `value` to put another in.)
  const values = signal<Values[]>(options.first ? [{ ...options.first }] : []);
  const told = signal<Issue[]>(over?.issues ?? []);
  const typed = signal<Typed[]>(over?.texts ?? []);
  const touched = signal<string[]>([]);
  hear();
  const unread = (name: string, text: string | null, says: string) => {
    const others = typed.value.filter((t) => t.field !== name);
    if (text !== null) typed.value = [...others, { field: name, text, says }];
    else if (others.length !== typed.value.length) typed.value = others;
  };
  const tried = signal(!!over && (!!over.issues || over.error !== null));
  const dirty = signal(false);
  // (In a list as well: an error is an object.)
  const error = signal<Error[]>(over?.error == null ? [] : [new Error(over.error)]);
  const pending = signal(false);
  const result = signal<unknown[]>([]);
  const done = signal(false);
  const all = () => {
    if (!values.value.length) throw new Error(NO_FIELDS);
    return values.value[0];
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
    const now = values.value[0];
    if (now && now !== checked) found = check(now);
    checked = now;
    return found;
  };
  const said = (name: string) => typed.value.find((t) => t.field === name && t.says)?.says ?? (rules().find((i) => i.field === name) ?? told.value.find((i) => i.field === name))?.says ?? null;
  const wasAt = (name: string) => {
    if (!touched.value.includes(name)) touched.value = [...touched.value, name];
  };
  const shown = (name: string) => (tried.value || touched.value.includes(name) ? said(name) : null);
  // (That there are no fields is said where one is asked for, and not when somebody types into it.)
  const model = (name: string) => (all() && {
    get value() {
      return all()[name];
    },
    set value(next: unknown) {
      unread(name, null, "");
      if (Object.is(all()[name], next)) return;
      values.value = [{ ...all(), [name]: next }];
      dirty.value = true;
      if (told.value.some((i) => i.field === name)) told.value = told.value.filter((i) => i.field !== name);
    },
    peek: () => all()[name],
    unread: (text: string | null, says = "it isn't what this field takes") => unread(name, text, says),
    wasAt: () => wasAt(name),
  });
  const send = async (input?: unknown) => {
    tried.value = true;
    done.value = false;
    if (pending.value) return;
    if (input === undefined && typed.value.length) return;
    const at = round;
    // (A page has no types when it runs: without fields and without an input it may be a button alone, which sends nothing, and whoever takes it says whether that will do.)
    const sent = input === undefined ? values.value[0] : input;
    const wrong = sent ? check(sent as Values) : [];
    if (wrong.length) {
      told.value = input === undefined ? [] : wrong;
      return;
    }
    pending.value = true;
    try {
      const got = await options.send(sent);
      if (at !== round) return;
      result.value = [got];
      done.value = true;
      told.value = [];
      error.value = [];
    } catch (e) {
      if (at !== round) return;
      const issues = over?.issuesOf(e) ?? null;
      const whole = issues?.find((i) => i.field === "");
      told.value = issues ?? [];
      error.value = issues ? (whole ? [new Error(whole.says)] : []) : [e instanceof Error ? e : new Error(`${e}`)];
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
        const at = round;
        // (A form that was reset meanwhile begins anew: nobody was at its fields.)
        if (pressing) waiting.push(() => at === round && wasAt(name));
        else wasAt(name);
      },
    }),
    issue: said,
    shown,
    touched: (name: string) => touched.value.includes(name),
    text: (name: string) => typed.value.find((t) => t.field === name)?.text ?? null,
    get valid() {
      return !rules().length && !typed.value.length;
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
      return whole ? new Error(whole.says) : error.value[0] ?? null;
    },
    get done() {
      return done.value;
    },
    get result() {
      return result.value[0];
    },
    form: over ? { action: over.action, method: "post" as const, onSubmit } : { onSubmit },
    send,
    reset(first?: Values) {
      const again = first ?? options.first;
      values.value = again ? [{ ...again }] : [];
      told.value = [];
      typed.value = [];
      touched.value = [];
      tried.value = false;
      dirty.value = false;
      error.value = [];
      pending.value = false;
      round += 1;
      result.value = [];
      done.value = false;
    },
  };
};
