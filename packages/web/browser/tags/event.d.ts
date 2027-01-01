// Made from packages/web-html/src/event.velt by packages/web-html/for_tsc.py: change it there.

import type { UiElement } from "./element";

/**
 * What every handler is given: the few things of an event that a file for a page and a server may name. `T`: the element whose handler it is, so
 * `e.currentTarget.value` is there in an input's handler and not in a `div`'s. In a browser it is the event itself.
 */
export interface UiEvent<T = UiElement> {
  readonly currentTarget: T;
  /** The event's name: `click`. */
  readonly type: string;
  readonly defaultPrevented: boolean;
  preventDefault(): void;
  stopPropagation(): void;
}

/** A press, a release or a move of a mouse: `onClick`, `onDblClick`, `onMouseDown`, `onContextMenu` … Where it is counts from the corner of what the page shows. */
export interface UiMouseEvent<T> extends UiEvent<T> {
  readonly clientX: number;
  readonly clientY: number;
  /** 0 the main button, 1 the middle one, 2 the other. */
  readonly button: number;
  /** All that are down, as bits: 1, 2 for the other, 4 for the middle one. */
  readonly buttons: number;
  /** How often it was pressed in a row. */
  readonly detail: number;
  readonly altKey: boolean;
  readonly ctrlKey: boolean;
  readonly metaKey: boolean;
  readonly shiftKey: boolean;
}

/** A mouse, a finger or a pen: `onPointerDown`, `onPointerMove` … */
export interface UiPointerEvent<T> extends UiMouseEvent<T> {
  readonly pointerId: number;
  /** `mouse`, `touch` or `pen`. */
  readonly pointerType: string;
  readonly isPrimary: boolean;
  readonly pressure: number;
}

/** `onWheel`. `deltaMode`: 0 pixels, 1 lines, 2 pages. */
export interface UiWheelEvent<T> extends UiMouseEvent<T> {
  readonly deltaX: number;
  readonly deltaY: number;
  readonly deltaMode: number;
}

/** `onKeyDown`, `onKeyUp`. `key`: what the key means (`a`, `Enter`); `code`: where it is on the keyboard (`KeyA`). */
export interface UiKeyEvent<T> extends UiEvent<T> {
  readonly key: string;
  readonly code: string;
  readonly repeat: boolean;
  /** Between the keys of a sign that takes several. */
  readonly isComposing: boolean;
  readonly altKey: boolean;
  readonly ctrlKey: boolean;
  readonly metaKey: boolean;
  readonly shiftKey: boolean;
}

/** `onInput`, `onBeforeInput`. `data`: what was typed, null where nothing was (a deletion). `inputType`: `insertText`, `deleteContentBackward` … */
export interface UiInputEvent<T> extends UiEvent<T> {
  readonly data: string | null;
  readonly inputType: string;
}

/** `onCompositionStart`, `onCompositionUpdate`, `onCompositionEnd`: a sign that takes several keys. */
export interface UiCompositionEvent<T> extends UiEvent<T> {
  readonly data: string;
}

/** `onSubmit`. `submitter`: the button that sent the form, null where a script did. */
export interface UiSubmitEvent<T> extends UiEvent<T> {
  readonly submitter: UiElement | null;
}

/** `onToggle`, `onBeforeToggle`, of a popover and of `<details>`: `open` or `closed`. */
export interface UiToggleEvent<T> extends UiEvent<T> {
  readonly newState: string;
  readonly oldState: string;
}

/** `onTransitionEnd` … `elapsedTime` in seconds. */
export interface UiTransitionEvent<T> extends UiEvent<T> {
  readonly propertyName: string;
  readonly elapsedTime: number;
}

/** `onAnimationEnd` … `elapsedTime` in seconds. */
export interface UiAnimationEvent<T> extends UiEvent<T> {
  readonly animationName: string;
  readonly elapsedTime: number;
}

/** A handler of events `E`. What it throws, also after an `await`, is for the error scope around its component. */
export type On<E> = (e: E) => void | Promise<void>;
/** A handler of any event of any element. */
export type Handler = On<UiEvent>;
export type Style = Record<string, string | number>;
