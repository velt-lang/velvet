// velvet/rpc/call for tsc. (A page's server is the one that it came from: no `connectTo`.)
import type { ServerFn, ServerForm } from "./index";

export declare function call<I, O>(name: string): ServerFn<I, O>;
export declare function callForm<I, O>(name: string): ServerForm<I, O>;
