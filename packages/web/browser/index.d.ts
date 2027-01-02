// The names of velvet/core and velvet/web for the page's half, which is TypeScript: the same words and rules as
// core/src/*.velt, where they are explained. tests/ holds a file that both check.
import type { UiElement } from "./jsx-runtime";

export interface Model<T> { value: T; peek(): T }
/** `followed`: for files that a server runs too, where nothing is; a page follows every one. */
export declare class Signal<T> implements Model<T> { constructor(value: T, followed?: boolean); value: T; peek(): T }
export declare class Computed<T> { readonly value: T }
type Prim = string | number | boolean | bigint | symbol | null | undefined;
/**
 * An object literal as itself, followed at any depth; a list, a text, a number … in a `Signal`. An object of a class goes in
 * as a field, `signal({ cart })`: tsc can't tell its type from a literal's. The field is
 * followed, not what is in the cart: that is the cart's own signals.
 */
export type SignalOf<T> = [T] extends [Prim | readonly any[] | ((...a: any[]) => any) | Map<any, any> | Set<any> | Date] ? Signal<Wide<T>> : T;
type Wide<T> = T extends string ? string : T extends number ? number : T extends boolean ? boolean : T;

/** What JSX gives. */
export interface Part { readonly __part: true }
export type Child = Part | Child[] | string | number | boolean | null | undefined;
export type Key = string | number;
export type Hook = () => unknown;
export declare class Ref<T> { current: T | null }
export declare function ref<T>(): Ref<T>;
// (The class itself, and no second description of it: so that for tsc too only what `trustedHtml` made is one.)
export { TrustedHtml, trustedHtml } from "./trusted";

export declare namespace Define {
  type Slot<N extends string, V = void> = { __slots?: { [K in N]?: [V] extends [void] ? () => Child : (value: V) => Child } };
  type Expose<T> = { __exposed?: T };
  type Model<T> = { __model?: T };
}
export type SlotsOf<P> = P extends { __slots?: infer S } ? NonNullable<S> : {};
export type ExposedOf<P> = P extends { __exposed?: infer T } ? NonNullable<T> : never;
export type Bound<T> = Model<T> | (() => T);
type ModelIn<P> = P extends { __model?: infer T } ? Exclude<T, undefined> : never;
type Declares = "__slots" | "__exposed" | "__model";
type More<P> = { [K in keyof P as K extends Declares ? never : K]: P[K] } & ("__slots" extends keyof P ? { slots?: SlotsOf<P>; children?: Child } : {}) & ("__exposed" extends keyof P ? { ref?: Ref<ExposedOf<P>> } : {});
export type Tag<P> = Declares & keyof P extends never ? P : More<P> & ("__model" extends keyof P ? { model: Bound<ModelIn<P>> } : {});
export type Props<P> = Declares & keyof P extends never ? P : More<P> & ("__model" extends keyof P ? { model: Model<ModelIn<P>> } : {});
export type Slots<P> = { default?: () => Child } & SlotsOf<P>;

export type DataKey = string | (string | number | boolean | null)[] | null;
export type Keyed = DataKey | (() => DataKey);
export interface AsyncState<T> {
  readonly state: "idle" | "pending" | "ready" | "refreshing" | "errored";
  readonly value: T | undefined;
  readonly error: Error | null;
  refresh(): void;
  match<R = Child>(arms: { idle?: () => R; pending?: () => R; error?: (error: Error, retry: () => void) => R; ready: (value: T) => R }): R | undefined;
}
/** Each load that is shown and that one of `keys` covers asks anew: "books" covers "books" and ["books", 7], whose own text is its JSON. */
export declare function refreshLoads(keys: string[]): void;
export declare class Injectable<T> { readonly name: string }
export interface StoreContext {
  signal<T>(value: T): SignalOf<T>;
  computed<T>(make: () => T): Computed<T>;
  effect(run: (onCleanup: (end: () => void) => void) => void): void;
  watch<T>(source: () => T, run: (now: T, before: T) => void): void;
  inject<T>(what: Injectable<T>): T;
}
export declare function defineInjectable<T>(name: string, make?: (cx: StoreContext) => T): Injectable<T>;

/** Something begun and not shown yet; it is shown by being given in a render. The rules: packages/core/src/begun.velt. */
export interface Begun extends Part { readonly ready: boolean; end(): void }
/** What a component is given beside its names, for a package such as a router. */
export interface Out { begins(): (child: Child) => Begun }

export interface Context<P> extends StoreContext {
  readonly out: Out;
  readonly props: Props<P>;
  readonly slots: Slots<P>;
  onCreated(run: Hook): void;
  onMounted(run: Hook): void;
  onUpdated(run: Hook): void;
  onUnmounted(run: () => void): void;
  onSleep(run: () => void): void;
  onWake(run: () => void): void;
  provide<T>(what: Injectable<T>, value: T): void;
  errorScope(options: { fallback?: (error: Error, retry: () => void) => Child; onError?: (error: Error) => void }): void;
  useData<T>(key: Keyed, load: (context: { signal: AbortSignal }) => Promise<T>, options?: { late?: boolean; keepPrevious?: boolean }): AsyncState<T>;
  expose(api: ExposedOf<P>): void;
}
/** `velvet/web`'s own: the core's and the page. */
export interface WebContext<P> extends Context<P> { readonly root: HTMLElement }

export declare function component<P = {}>(setup: (context: Context<P>) => () => Child): (props: Tag<P>) => Part;
export declare function webComponent<P = {}>(setup: (context: WebContext<P>) => () => Child): (props: Tag<P>) => Part;
/**
 * `<Portal to="#layer">…</Portal>`: what is between the tags stands at the end of the element that `to` finds, a selector; without one, at the end of
 * the body. It lives and ends with the place where it is written, and its errors go to the scope around that. A server writes nothing for it.
 * The place is looked for once, when the portal is shown, and has to outlive what is put there: one that goes takes the content along, and one that
 * comes in its stead isn't asked for. Two portals to one place stand in the order in which they were made, not in which they are written.
 */
export declare function Portal(props: { to?: string; children?: Child }): Part;
/**
 * Puts the focus into the first field, in the order of the page, whose `name` the form has an issue for; false: there is none, and on a server always.
 * `within`: only fields in this element, such as the form's own, which a ref gives. For a form of velvet/use after a `send` that found something wrong.
 */
export declare function focusWrong(form: { issue(name: never): string | null }, within?: UiElement | null): boolean;
/** `address` itself when it is a path of this app, else null: for a `next`, a link, a Referer that somebody else wrote. */
export declare function ownPath(address: string): string | null;
export declare function untrack<T>(read: () => T): T;
/** Every field of `state`, an object that `signal` gave as itself, as in `next`, and none that `next` hasn't. A list, a `Map` or a `Set` is in a `Signal`: set its `.value`. */
export declare function replace<T extends object>(state: T, next: T): void;
/** `run` when what is made now ends. For a package such as a router, whose calls in a setup end with the component. */
export declare function onCleanup(run: () => void): void;
export declare function view<A, B>(of: Model<A>, get: (a: A) => B, set: (b: B, old: A) => A): Model<B>;
export declare function trimmed(of: Model<string>): Model<string>;
/** What is typed reaches the value when the field is left, or at Enter, not at each key: `model={whenLeft(name)}`. */
export declare function whenLeft<T>(of: Model<T>): Model<T>;
/** What is typed reaches the value `ms` milliseconds after the last key, and at once when the field is left: `model={debounce(query, 300)}`. */
export declare function debounce<T>(of: Model<T>, ms: number): Model<T>;
export declare function numeric(of: Model<number>): Model<string>;
/** A number that may be missing: an empty field is null. */
export declare function numberOrNull(of: Model<number | null>): Model<string>;
/** Takes over the server's page in `root`. */
export declare function hydrate(app: (props: {}) => Part, root: HTMLElement): void;
/** Shows `app` in an empty `root`; what is returned ends it. */
export declare function mount(app: (props: {}) => Part, root: HTMLElement): () => void;
