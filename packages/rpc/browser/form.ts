// velvet/rpc, a page's half: `useForm`, the form of velvet/use over a server's function. Explained in src/form.velt, whose names and rules these are.

import { ownPath } from "velvet/core";
import { useForm as form } from "velvet/use";
import type { Issue } from "velvet/use";
import { InputError } from "./errors";

type Line = ((input: unknown, options?: { led: (n: unknown) => void }) => Promise<unknown>) & { action: string; route: { name: string } };
type Context = Parameters<typeof form>[1];
type Values = Record<string, unknown>;
interface Start {
  first?: Values;
  rules?: Parameters<typeof form>[0]["rules"];
}
/** What the server found wrong with this form when a browser had sent it by itself: it wrote the page with it, and carried it here for the script. */
interface Fault {
  issues: Issue[];
  error: string | null;
  refill: string[];
  fields: [string, string[]][];
}

/** Taken, so that a form that is made anew later begins as new. Null: nothing was wrong, or it can't be read. */
function carried(name: string): Fault | null {
  const all = (globalThis as { __ui?: { carried?: Record<string, string> } }).__ui?.carried;
  const key = `velvet/rpc form ${name}`;
  if (!all || !Object.hasOwn(all, key)) return null;
  const text = all[key];
  delete all[key];
  try {
    return JSON.parse(text) as Fault;
  } catch {
    return null;
  }
}

/** A number as the server's reader takes one. */
const NUMBER = /^-?(0|[1-9]\d*)(\.\d+)?([eE][+-]?\d+)?$/;

/** The first values with what was sent in the fields that may be filled in again, each by the kind of its first value, as the server did by its type. */
function refilled(first: Values, { refill, fields }: Fault) {
  const sent = new Map(fields), values = { ...first }, texts: { field: string; text: string; says: string }[] = [];
  for (const name of refill) if (Object.hasOwn(first, name)) {
    const was = first[name], all = sent.get(name), text = (all?.[0] ?? "").trim();
    if (typeof was === "string") values[name] = all?.[0] ?? was;
    else if (typeof was === "boolean") values[name] = (all?.[0] ?? "false") !== "false";
    else if (Array.isArray(was)) values[name] = all ?? [];
    else if (typeof was === "number" && NUMBER.test(text)) values[name] = Number(text);
    else if (text !== "") texts.push({ field: name, text, says: "" });
  }
  return { values, texts };
}

/**
 * Where the form's function leads, as the server said it with the answer. Another page of this site: a whole new document in place of this one, as after a form
 * that the browser sent by itself: nothing of who was here before stays, and going back doesn't send again. The page it stands on stays. Anything else is nowhere.
 */
const led = (n: unknown) => {
  const to = typeof n === "string" ? ownPath(n) : null;
  if (to !== null && to !== location.pathname + location.search) location.replace(to);
};

/**
 * The form's address with the page it stands on in it, as the server writes it: a browser that sends the form by itself is led back there. A page that was
 * written again after a mistake stands at the function's own address, and says there where it stood.
 */
const actionOf = (action: string) => {
  if (typeof location === "undefined") return action;
  const { pathname, search } = location;
  const at = pathname.startsWith("/rpc/") ? new URLSearchParams(search).get("from") : pathname + search;
  const own = at === null ? null : ownPath(at);
  return own === null || own.startsWith("/rpc/") ? action : `${action}?from=${encodeURIComponent(own)}`;
};

export const useForm = (to: Line, context: Context, start: Start = {}) => {
  const fault = carried(to.route.name);
  const again = fault && start.first ? refilled(start.first, fault) : null;
  return form({ ...start, first: again?.values ?? start.first, send: (input: unknown) => to(input, { led }) }, context, {
    action: actionOf(to.action),
    issuesOf: (e) => (e instanceof InputError ? e.issues : null),
    issues: fault?.issues ?? null,
    error: fault?.error ?? null,
    texts: again?.texts ?? null,
  });
};
