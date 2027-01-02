// velvet/rpc, a page's half: `useForm`, the form of velvet/use over a server's function. Explained in src/form.velt, whose names and rules these are.

import { useForm as form } from "velvet/use";
import type { Issue } from "velvet/use";
import { InputError } from "./errors";

type Line = ((input: unknown, options?: { led: (n: unknown) => void }) => Promise<unknown>) & { action: string; route: { name: string } };
type Context = Parameters<typeof form>[0];
type Values = Record<string, unknown>;
interface Start {
  first?: Values;
  rules?: Parameters<typeof form>[1]["rules"];
  onNext?: Go;
}
type Go = (path: string) => void;
/** What the server found wrong with this form when a browser had sent it by itself: it wrote the page with it, and carried it here for the script. */
interface Fault {
  issues: Issue[];
  error: string | null;
  /** Those that may be filled in again, each with the texts that were sent for it. */
  fields: [string, string[]][];
}

/** Taken, so that a form that is made anew later begins as new. Null: nothing was wrong, or it can't be read. */
function carried(name: string): Fault | null {
  const all = (globalThis as { __ui?: { carried?: Record<string, string> } }).__ui?.carried ?? {};
  const key = `velvet/rpc form ${name}`, text = all[key];
  delete all[key];
  // (None reads as nothing.)
  return read(text) as Fault | null;
}

/** What a text of JSON says; null: it is none. (A number is written there just as the server's reader takes one out of a form.) */
const read = (text: string): unknown => {
  try {
    return JSON.parse(text);
  } catch {
    return null;
  }
};

/** The first values with what was sent in the fields that may be filled in again, each by the kind of its first value, as the server did by its type. */
function refilled(first: Values, fields: Fault["fields"]) {
  const values = { ...first }, texts: { field: string; text: string; says: string }[] = [];
  for (const [name, all] of fields) if (Object.hasOwn(first, name)) {
    const was = first[name], kind = typeof was, [one = ""] = all, text = one.trim(), n = read(text);
    if (kind === "string") values[name] = all[0] ?? was;
    else if (kind === "boolean") values[name] = !!all.length && one !== "false";
    else if (Array.isArray(was)) values[name] = all;
    else if (kind === "number" && typeof n === "number") values[name] = n;
    else if (text) texts.push({ field: name, text, says: "" });
  }
  return { values, texts };
}

/**
 * A path of this site, as `ownPath` says it: no second sign that begins another host, no "." and ".." that a browser takes away, no sign that it reads otherwise, also
 * written as "%2e". The server has asked `ownPath` itself, which looks through an address that was encoded more than once as well; here nobody decodes it, and that
 * would be a fifth of what a form costs.
 */
const OWN = /^(?!\/(\/|%2f)|[^?#]*(%(5c|[01])|(\/|%2f)(\.|%2e){1,2}(\/|%2f|[?#]|$)))\/[^\\\s]*$/i;

/** The page that the form stands on. */
const here = () => location.pathname + location.search;

/**
 * Where the form's function leads, as the server said it with the answer. Another page of this site: a whole new document in place of this one, as after a form
 * that the browser sent by itself: nothing of who was here before stays, and going back doesn't send again. The page it stands on stays. Anything else is nowhere.
 * `go`: the form's `onNext`, which goes there in its own way, also to this very page; not when the form is gone with its component. (A new document comes for such a
 * one too: after signing out nothing that this page holds may stay.) Of a form that was begun again meanwhile no answer counts.
 */
const led = (n: unknown, counts: () => boolean, c: Context, go?: Go) => {
  if (typeof n === "string" && OWN.test(n) && counts()) go ? c.own.active && go(n) : n !== here() && location.replace(n);
};

/**
 * The form's address with the page it stands on in it, as the server writes it: a browser that sends the form by itself is led back there. A page that was
 * written again after a mistake stands at the function's own address, and says there where it stood.
 */
const actionOf = (action: string) => {
  const page = here();
  const at = page.startsWith("/rpc/") ? new URLSearchParams(location.search).get("from") : page;
  return at ? `${action}?from=${encodeURIComponent(at)}` : action;
};

export const useForm = (c: Context, to: Line, start: Start = {}) => {
  const fault = carried(to.route.name);
  // (Without first values a form has no fields, and nothing to fill in again.)
  const again = refilled(start.first ?? {}, fault?.fields ?? []);
  return form(c, { ...start, first: start.first && again.values, send: (input: unknown, counts: () => boolean) => to(input, { led: (n) => led(n, counts, c, start.onNext) }) }, {
    action: actionOf(to.action),
    issuesOf: (e) => (e instanceof InputError ? e.issues : null),
    ...fault,
    // (Its `texts`; of `values` nothing is asked here.)
    ...again,
  });
};
