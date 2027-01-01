// A child of a <script> of data or of a <style>, as a page shows it: the text that a server writes there (velvet/web/html/raw has the rule for both). transform.mjs
// says of which kind the tag is, and leaves a script that runs without such a child.

import { rawText } from "velvet/web/html/raw";

/** A text or a number, or a list of them; whatever else is nothing there, as only a text can stand in such a tag. */
export const raw = (kind: number, v: unknown): string =>
  Array.isArray(v) ? v.map((one) => raw(kind, one)).join("") : typeof v === "string" || typeof v === "number" ? rawText(kind, `${v}`) : "";
