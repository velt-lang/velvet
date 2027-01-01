// velvet/rpc for a page: the lines. index.d.ts has the types, src/line.velt the reasons. (A server's half, velvet/rpc/server, is for no page.)

import { ask } from "./ask";

export { InputError, OutOfDate, ServerFnError, Unreachable } from "./errors";
export type { Issue } from "./errors";
export { useForm } from "./form";

export interface CallOptions {
  signal?: AbortSignal;
}
/** What a form of this package adds for itself. */
interface More extends CallOptions {
  led?: (n: unknown) => void;
}

const line = (name: string, form: boolean) =>
  Object.assign((input?: unknown, options?: More) => ask(name, input, options?.signal, options?.led), { route: { name, form } });

export const serverFn = (name: string) => line(name, false);
export const serverForm = (name: string) => Object.assign(line(name, true), { action: `/rpc/${name}` });
