// velvet/use for tsc: the same names and rules as src/*.velt, where they are explained.
import type { Injectable, Model, SignalOf } from "velvet/core";

export interface Issue { field: string; says: string }
export declare class Issues<I> {
  readonly all: Issue[];
  wrong(field: keyof I & string, says: string): void;
  whole(says: string): void;
}
export type Rules<I> = (values: I, issues: Issues<I>) => void;

export interface FormContext { signal: <V>(value: V) => SignalOf<V>; inject: <V>(what: Injectable<V>) => V }
export interface FormProps { action?: string; method?: "post"; onSubmit: (event: { preventDefault(): void }) => Promise<void> }
export interface FieldProps<V> { name: string; model: Model<V> & Unread; "aria-invalid": boolean; onBlur: () => void }
export interface FormOptions<I, O> { first?: I; rules?: Rules<I>; send: (values: I) => Promise<O> }
export interface Over {
  readonly action: string;
  readonly issuesOf: (error: unknown) => Issue[] | null;
  readonly issues: readonly Issue[] | null;
  readonly error: string | null;
  readonly texts: readonly Typed[] | null;
}
export interface Typed { field: string; text: string; says: string }
export interface Unread { unread(text: string | null, says?: string): void }
export interface Form<I, O> {
  readonly values: I;
  model<K extends keyof I>(name: K): Model<I[K]> & Unread;
  field<K extends keyof I>(name: K): FieldProps<I[K]>;
  issue(name: keyof I & string): string | null;
  shown(name: keyof I & string): string | null;
  text(name: keyof I & string): string | null;
  touched(name: keyof I & string): boolean;
  readonly valid: boolean;
  readonly dirty: boolean;
  readonly tried: boolean;
  readonly pending: boolean;
  readonly error: Error | null;
  /** An answer is here: it went well. No more at the next try to send, also one that the rules stop, or when it is begun again. */
  readonly done: boolean;
  readonly result: O | undefined;
  readonly form: FormProps;
  send(input?: I): Promise<void>;
  reset(first?: I): void;
}
export declare function useForm<I, O>(options: FormOptions<I, O>, context: FormContext, over?: Over | null): Form<I, O>;
