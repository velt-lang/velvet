// The focus on the first field that a form calls wrong. Only a page that names it has this in its script.

import type { UiElement } from "./jsx-runtime";

/**
 * Puts the focus into the first field, in the order of the page, whose `name` the form has an issue for; false: there is none. `within`: only fields
 * in this element, such as the form's own, which a ref gives. (A form of velvet/use; any other that says `issue(name)` will do.)
 */
export function focusWrong(form: { issue(name: never): string | null }, within: UiElement | null = null): boolean {
  const all = ((within ?? document) as unknown as ParentNode).querySelectorAll<HTMLElement>("[name]"), { issue } = form as { issue(name: string): string | null };
  for (const field of all) {
    if (issue.call(form, field.getAttribute("name")!) !== null) {
      field.focus();
      return true;
    }
  }
  return false;
}
