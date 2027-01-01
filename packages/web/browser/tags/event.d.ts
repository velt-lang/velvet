// Made from packages/web-html/src/event.velt by packages/web-html/for_tsc.py: change it there.

/** What a handler is given: the few things of an event that a file for both may use. A page's own has all of it. */
export interface UiEvent {
  readonly currentTarget: { value: string; checked: boolean };
  readonly key: string;
  preventDefault(): void;
  stopPropagation(): void;
}

/** What it throws, also after an `await`, is for the error scope around its component. */
export type Handler = (e: UiEvent) => void | Promise<void>;
export type Style = Record<string, string | number>;
