// velvet/rpc, a page's half: a call goes to where the page came from. What it means is explained in src/ask.velt and src/network.velt.

import { refreshLoads } from "velvet/core";
import { readTrusted, write, WireError } from "velvet/core/wire";
import { InputError, OutOfDate, ServerFnError, Unreachable } from "./errors";
import type { Issue } from "./errors";

interface Told {
  kind: string;
  says: string;
  code: string;
  issues: Issue[];
}

/** The version of the app that wrote the page; "": it says none. */
const version = (): string => (globalThis as { __ui?: { version?: string } }).__ui?.version ?? "";

/** On each call, and on each answer. */
const OURS = "x-velvet-rpc";

/** In milliseconds. The server gives up after as long by itself, and says so. */
const PATIENCE = 35000;

/** `led`: hears where a form's function leads, "n" beside the answer, whatever stands there. */
export async function ask(name: string, input: unknown, signal?: AbortSignal, led?: (n: unknown) => void): Promise<unknown> {
  // (Before anything is sent: what can't be written is the caller's mistake and no network's.)
  const body = write(input);
  const late = AbortSignal.timeout(PATIENCE);
  let answer: Response, text: string;
  try {
    answer = await fetch(`/rpc/${name}`, {
      method: "POST",
      headers: { "content-type": "application/json", [OURS]: version() },
      body,
      credentials: "same-origin",
      redirect: "manual",
      signal: signal ? AbortSignal.any([signal, late]) : late,
    });
    text = await answer.text();
  } catch (e) {
    // (Whoever gave up themselves gets their own word back.)
    signal?.throwIfAborted();
    throw new Unreachable(late.aborted ? "No answer came in time." : "The server can't be reached.", { cause: e });
  }
  // (What stands before the server, or a network that wants one to sign in, answers with JSON as well: ours have a sign. A redirect has none.)
  const error = answer.headers.has(OURS) && (answer.ok || told(answer.status, text));
  if (error === true) {
    try {
      // (204: nothing was to be said.)
      const value = [204, 205].includes(answer.status) ? undefined : readTrusted(text);
      // (The keys of what is another now; a value's own field may be called so as well. A list, and of it the texts alone, as the program's reader takes them. Before
      // the caller goes on.)
      const k: unknown = text.includes('"k":') && JSON.parse(text).k;
      if (Array.isArray(k)) refreshLoads(k.filter((key) => typeof key === "string"));
      if (led && text.includes('"n":')) led(JSON.parse(text).n);
      return value;
    } catch (e) {
      if (!(e instanceof WireError)) throw e;
    }
  }
  throw error instanceof Error ? error : new Unreachable(`Something else than the app's server answered, with status ${answer.status}.`);
}

/** Null: it is broken. */
function told(status: number, text: string): ServerFnError | null {
  try {
    const { kind, says, code, issues } = (JSON.parse(text) as { e: Told }).e;
    if (status < 400 || !Array.isArray(issues)) return null;
    return kind === "input" ? new InputError(issues) : kind === "old" ? new OutOfDate() : new ServerFnError(status, says, code);
  } catch {
    return null;
  }
}
