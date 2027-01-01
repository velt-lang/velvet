// velvet/rpc, a page's half: `useForm`, the form of velvet/use over a server's function. Explained in src/form.velt, whose names and rules these are.

import { useForm as form } from "velvet/use";
import { InputError } from "./errors";

type Line = ((input: unknown) => Promise<unknown>) & { action: string };
type Context = Parameters<typeof form>[1];
interface Start {
  first?: Record<string, unknown>;
  rules?: Parameters<typeof form>[0]["rules"];
}

export const useForm = (to: Line, context: Context, start: Start = {}) =>
  form({ ...start, send: to }, context, {
    action: to.action,
    issuesOf: (e) => (e instanceof InputError ? e.issues : null),
    issues: null,
    error: null,
    texts: null,
  });
