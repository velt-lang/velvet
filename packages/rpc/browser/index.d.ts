// velvet/rpc for tsc: the same names and rules as src/*.velt, where they are explained.
import type { Injectable, SignalOf } from "velvet/core";

export interface CallOptions { signal?: AbortSignal }
export interface Route { readonly name: string; readonly form: boolean }
export interface ServerFn<I, O> { (input: I, options?: CallOptions): Promise<O>; readonly route: Route }
export interface ServerForm<I, O> extends ServerFn<I, O> { readonly action: string }
export declare function serverFn<I, O>(name: string): ServerFn<I, O>;
export declare function serverForm<I, O>(name: string): ServerForm<I, O>;

export interface Issue { field: string; says: string }
export declare class ServerFnError extends Error {
  constructor(status: number, says: string, code?: string);
  readonly status: number;
  readonly code: string;
}
export declare class InputError extends ServerFnError { constructor(issues: Issue[]); readonly issues: Issue[] }
export declare class OutOfDate extends ServerFnError { constructor() }
export declare class Unreachable extends Error {}

export interface FormContext { signal: <V>(value: V) => SignalOf<V>; inject: <V>(what: Injectable<V>) => V }
export interface FormProps { action: string; method: string; onSubmit: (event: { preventDefault(): void }) => Promise<void> }
export interface FieldProps { name: string; value: string; "aria-invalid": boolean }
export interface FormState<I, O> {
  readonly to: ServerForm<I, O>;
  readonly form: FormProps;
  field(name: keyof I & string): FieldProps;
  issue(name: keyof I & string): string | null;
  readonly error: Error | null;
  readonly pending: boolean;
  readonly result: O | undefined;
  send(input: I): Promise<void>;
}
export declare function useForm<I, O>(to: ServerForm<I, O>, context: FormContext): FormState<I, O>;
