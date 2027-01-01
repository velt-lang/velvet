// Made from packages/web-html/src/forms.velt by packages/web-html/for_tsc.py: change it there.

import type { Bound } from "../index";
import type { UiElement, UiForm, UiInput, UiSelect, UiTextarea } from "./element";
import type { On, UiEvent, UiSubmitEvent } from "./event";
import type { Attributes, Enctype, Method } from "./global";

export interface FormTag<C> extends Attributes<UiForm> {
  action?: string;
  /** `get`, `post` or `dialog`. (A text still: `velvet/rpc` hands a form its method as one.) */
  method?: string;
  enctype?: Enctype;
  "accept-charset"?: "utf-8" | "UTF-8";
  autocomplete?: "on" | "off";
  novalidate?: boolean;
  target?: string;
  name?: string;
  rel?: string;
  onSubmit?: On<UiSubmitEvent<UiForm>>;
  onReset?: On<UiEvent<UiForm>>;
  children?: C;
}

export interface LabelTag<C> extends Attributes<UiElement> {
  for?: string;
  children?: C;
}

/** What a button that sends a form may say in the form's place, and what it opens. */
export interface Sends<E> extends Attributes<E> {
  form?: string;
  formaction?: string;
  formenctype?: Enctype;
  formmethod?: Method;
  formnovalidate?: boolean;
  formtarget?: string;
  popovertarget?: string;
  popovertargetaction?: "toggle" | "show" | "hide";
}

export interface ButtonTag<C> extends Sends<UiElement> {
  type?: "button" | "submit" | "reset";
  disabled?: boolean;
  name?: string;
  value?: string;
  /** `show-modal`, `close`, `request-close`, `show-popover`, `hide-popover`, `toggle-popover`, or one of the page's own that begins with `--`. */
  command?: string;
  commandfor?: string;
  children?: C;
}

/**
 * `model`: two ways between the input and a signal, or a view of one (`trimmed`, `numeric`). A number that may be null is refused as it is: an empty
 * field could mean null or nothing, and `numberOrNull(age)` says which. What was typed before the page came alive is kept.
 */
export interface InputTag extends Sends<UiInput> {
  type?: "hidden" | "text" | "search" | "tel" | "url" | "email" | "password" | "date" | "month" | "week" | "time" | "datetime-local" | "number" | "range" | "color" | "checkbox" | "radio" | "file" | "submit" | "image" | "reset" | "button";
  name?: string;
  /**
   * A text; for `type="number"` a number too (what is no number leaves it as it was); for a checkbox true or false, or the list of the
   * `value`s that are ticked. A function that reads one field, `() => form.name`, is that field.
   */
  model?: Bound<string> | Bound<number> | Bound<boolean> | Bound<string[]>;
  /**
   * What a form sends for it, also without a script: a hidden field's and a button's too. Of a radio button: the text that `model` has when it is
   * chosen. Of a checkbox for a list: its entry.
   */
  value?: string | number;
  checked?: boolean;
  disabled?: boolean;
  readonly?: boolean;
  required?: boolean;
  multiple?: boolean;
  placeholder?: string;
  /** A number, or for a date or a time its text. */
  min?: number | string;
  max?: number | string;
  step?: number | "any";
  minlength?: number;
  maxlength?: number;
  size?: number;
  pattern?: string;
  /** `on`, `off`, or what the field is for (`email`, `new-password`, `shipping street-address`). */
  autocomplete?: string;
  accept?: string;
  alt?: string;
  src?: string;
  width?: number;
  height?: number;
  list?: string;
  dirname?: string;
  alpha?: boolean;
  colorspace?: "limited-srgb" | "display-p3";
  /** It doesn't hold what it may, and was asked. */
  onInvalid?: On<UiEvent<UiInput>>;
  /** Some of its text was marked. */
  onSelect?: On<UiEvent<UiInput>>;
}

/** An input's attributes, under the name that they had for all three kinds of field. */
export type InputAttributes = InputTag;

/** `model`: as an input's; with `multiple` the list of the `value`s that are chosen. */
export interface SelectTag<C> extends Attributes<UiSelect> {
  name?: string;
  model?: Bound<string> | Bound<number> | Bound<string[]>;
  disabled?: boolean;
  required?: boolean;
  multiple?: boolean;
  size?: number;
  autocomplete?: string;
  form?: string;
  onInvalid?: On<UiEvent<UiSelect>>;
  children?: C;
}

/** `model`: as an input's. Its text is its `model`, and nothing stands between the tags. */
export interface TextareaTag extends Attributes<UiTextarea> {
  name?: string;
  model?: Bound<string>;
  disabled?: boolean;
  readonly?: boolean;
  required?: boolean;
  placeholder?: string;
  rows?: number;
  cols?: number;
  minlength?: number;
  maxlength?: number;
  wrap?: "soft" | "hard";
  autocomplete?: string;
  dirname?: string;
  form?: string;
  onInvalid?: On<UiEvent<UiTextarea>>;
  onSelect?: On<UiEvent<UiTextarea>>;
}

export interface OptgroupTag<C> extends Attributes<UiElement> {
  label?: string;
  disabled?: boolean;
  children?: C;
}

export interface OptionTag<C> extends Attributes<UiElement> {
  value?: string | number;
  label?: string;
  disabled?: boolean;
  selected?: boolean;
  children?: C;
}

export interface OutputTag<C> extends Attributes<UiElement> {
  for?: string;
  name?: string;
  form?: string;
  children?: C;
}

export interface ProgressTag<C> extends Attributes<UiElement> {
  value?: number;
  max?: number;
  children?: C;
}

export interface MeterTag<C> extends Attributes<UiElement> {
  value?: number;
  min?: number;
  max?: number;
  low?: number;
  high?: number;
  optimum?: number;
  children?: C;
}

export interface FieldsetTag<C> extends Attributes<UiElement> {
  disabled?: boolean;
  name?: string;
  form?: string;
  children?: C;
}
