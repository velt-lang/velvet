// velvet/rpc for tsc: the same names and rules as src/*.velt, where they are explained.
import type { FieldProps, Form, FormProps, Issue, Rules, Setup } from "velvet/use";

export type { FieldProps, FormProps, Issue, Setup } from "velvet/use";

export interface CallOptions { signal?: AbortSignal }
export interface Route { readonly name: string; readonly form: boolean }
export interface ServerFn<I, O> { (input: I, options?: CallOptions): Promise<O>; readonly route: Route }
export interface ServerForm<I, O> extends ServerFn<I, O> { readonly action: string }
export declare function serverFn<I, O>(name: string): ServerFn<I, O>;
export declare function serverForm<I, O>(name: string): ServerForm<I, O>;

export declare class ServerFnError extends Error {
  constructor(status: number, says: string, code?: string);
  readonly status: number;
  readonly code: string;
}
export declare class InputError extends ServerFnError { constructor(issues: Issue[]); readonly issues: Issue[] }
export declare class OutOfDate extends ServerFnError { constructor() }
export declare class Unreachable extends Error {}

export type FormState<I, O> = Form<I, O>;
export interface FormStart<I> { first?: I; rules?: Rules<I>; onNext?: (path: string) => void }
export declare function useForm<I, O>(c: Setup, to: ServerForm<I, O>, start?: FormStart<I>): Form<I, O>;
