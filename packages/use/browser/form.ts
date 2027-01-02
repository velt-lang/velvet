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
  issues?: Issue[] | null;
  error?: string | null;
  texts?: Typed[] | null;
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
  for (const run of waiting.splice(0)) run();
};
type Hears = { addEventListener?(name: string, heard: (event: { button?: number }) => void, first: boolean): void };
/**
 * What a page is heard for: a press that begins, one that ends, and what ends one whose release the page never hears (a dialog took it, another window came
 * forward), or a field left by the keyboard afterwards would say nothing.
 * (A finger's tap is over as a pointer before the focus moves: the mouse's events that follow it are the press then.)
 */
const HEARD = ["pointerdown", "mousedown", "pointerup", "mouseup", "pointercancel", "keydown", "blur"];
/** Once for all forms of a page, at the first one. Never taken away: a setup's context says nothing of a form that has gone. */
const hear = () => {
  if (hearing) return;
  hearing = true;
  HEARD.forEach((name, i) =>
    (globalThis as Hears).addEventListener?.(name, (event) => {
      if (i > 3) over();
      // (One task later: the click that belongs to the release has been handed out by then.)
      else if (i > 1) pressing && setTimeout(over);
      // (The main button alone: another one's release may go to a menu, and is never heard.)
      else if (!event.button) {
        over();
        pressing = true;
      }
      // (A blur is the window's own alone: what an element hears of one doesn't come by here.)
    }, i < 6)
  );
};

/** With an `over`: `counts` says whether the answer still does, no more once the form was begun again. (In src/form.velt that is the `over`'s `sends`.) */
type Sends = (values: unknown, counts: () => boolean) => Promise<unknown>;

const NO_FIELDS = "useForm: no `first` values";

const at = <T extends { field: string }>(all: T[], name: string) => all.find((i) => i.field === name);
/** All but that one's. */
const but = <T extends { field: string }>(all: T[], name: string) => all.filter((i) => i.field !== name);
/** What is wrong with the form as a whole, each as an error. */
const wholes = (all: Issue[]) => all.filter((i) => i.field === "").map((i) => new Error(i.says));

export const useForm = ({ signal }: Context, options: Options, over: Over | null = null) => {
  // (None or one, in a list: a signal of an object is that object itself in a page, and has no `value` to put another in.)
  const begun = (first = options.first): Values[] => (first ? [{ ...first }] : []);
  const values = signal(begun());
  const told = signal<Issue[]>(over?.issues ?? []);
  const typed = signal<Typed[]>(over?.texts ?? []);
  const touched = signal<string[]>([]);
  hear();
  const unread = (name: string, text: string | null, says: string) => {
    const others = but(typed.value, name);
    if (text !== null) others.push({ field: name, text, says });
    if (text !== null || others.length !== typed.value.length) typed.value = others;
  };
  const tried = signal(!!over?.issues || over?.error != null);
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
  const said = (name: string) => (at(typed.value, name)?.says || (at(rules(), name) ?? at(told.value, name))?.says) ?? null;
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
      if (at(told.value, name)) told.value = but(told.value, name);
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
    const mine = round;
    // (A page has no types when it runs: without fields and without an input it may be a button alone, which sends nothing, and whoever takes it says whether that will do.)
    const sent = input === undefined ? values.value[0] : input;
    const wrong = sent ? check(sent as Values) : [];
    if (wrong.length) {
      told.value = input === undefined ? [] : wrong;
      return;
    }
    pending.value = true;
    try {
      // (An app's own `send` is handed the values alone: what it has for a second parameter is its own.)
      const got = await (over ? (options.send as Sends)(sent, () => mine === round) : options.send(sent));
      if (mine !== round) return;
      result.value = [got];
      done.value = true;
      told.value = [];
      error.value = [];
    } catch (e) {
      if (mine !== round) return;
      const issues = over?.issuesOf(e) ?? null;
      told.value = issues ?? [];
      error.value = issues ? wholes(issues) : [e instanceof Error ? e : new Error(`${e}`)];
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
    text: (name: string) => at(typed.value, name)?.text ?? null,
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
      return (tried.value && wholes(rules())[0]) || (error.value[0] ?? null);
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
      values.value = begun(first);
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
