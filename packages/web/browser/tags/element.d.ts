// Made from packages/web-html/src/element.velt by packages/web-html/for_tsc.py: change it there.

/**
 * What a `ref` on a tag has once the page shows it. In a browser it is the element itself, and a file for a page alone may take all of
 * it (`ref<HTMLInputElement>()`). On a server a ref stays empty.
 */
export interface UiElement {
  readonly tagName: string;
  focus(): void;
  blur(): void;
  scrollIntoView(): void;
}

/** What says whether a field holds what it may. */
export interface UiChecked extends UiElement {
  readonly validationMessage: string;
  checkValidity(): boolean;
  reportValidity(): boolean;
  /** "": nothing is wrong with it. */
  setCustomValidity(wrong: string): void;
}

export interface UiInput extends UiChecked {
  value: string;
  checked: boolean;
  /** Marks all of its text. */
  select(): void;
}

export interface UiTextarea extends UiChecked {
  value: string;
  select(): void;
}

export interface UiSelect extends UiChecked {
  value: string;
}

export interface UiForm extends UiElement {
  checkValidity(): boolean;
  reportValidity(): boolean;
  /** As a press on its button: checked first, and its `onSubmit` runs. */
  requestSubmit(): void;
  reset(): void;
}

/** A film or a sound. Times are in seconds. */
export interface UiMedia extends UiElement {
  currentTime: number;
  readonly duration: number;
  readonly paused: boolean;
  readonly ended: boolean;
  muted: boolean;
  /** From 0 to 1. */
  volume: number;
  play(): Promise<void>;
  pause(): void;
}

export interface UiDialog extends UiElement {
  readonly open: boolean;
  /** What `close` was given. */
  returnValue: string;
  show(): void;
  /** Above all else on the page, which can't be used until it is closed. */
  showModal(): void;
  close(returnValue?: string): void;
}
