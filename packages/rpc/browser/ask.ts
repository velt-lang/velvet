// velvet/rpc, a page's half: a call goes to where the page came from. What it means is explained in src/ask.velt and src/network.velt.

import { readTrusted, write, WireError } from "../../core/browser/wire";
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

/** In milliseconds. The server gives up after as long by itself, and says so. */
const PATIENCE = 35000;

export async function ask(name: string, input: unknown, signal?: AbortSignal): Promise<unknown> {
  // (Before anything is sent: what can't be written is the caller's mistake and no network's.)
  const body = write(input);
  const late = AbortSignal.timeout(PATIENCE);
  let answer: Response, text: string;
  try {
    answer = await fetch(`/rpc/${name}`, {
      method: "POST",
      headers: { "content-type": "application/json", "x-velvet-rpc": version() },
      body,
      credentials: "same-origin",
      redirect: "error",
      signal: signal ? AbortSignal.any([signal, late]) : late,
    });
    text = await answer.text();
  } catch (e) {
    // (Whoever gave up themselves gets their own word back.)
    signal?.throwIfAborted();
    throw new Unreachable(late.aborted ? "No answer came in time." : "The server can't be reached.", { cause: e });
  }
  const strange = (): Unreachable => new Unreachable(`Something else than the app's server answered, with status ${answer.status}.`);
  // (Nothing was to be said.)
  if (answer.status === 204 || answer.status === 205) return undefined;
  if (!text.startsWith("{")) throw strange();
  if (answer.ok) {
    try {
      return readTrusted(text);
    } catch (e) {
      throw e instanceof WireError ? strange() : e;
    }
  }
  throw told(answer.status, text) ?? strange();
}

function told(status: number, text: string): ServerFnError | null {
  let e: Told | undefined;
  try {
    ({ e } = JSON.parse(text));
  } catch {
    return null;
  }
  if (!e) return null;
  return e.kind === "input" ? new InputError(e.issues) : e.kind === "old" ? new OutOfDate() : new ServerFnError(status, e.says, e.code);
}
