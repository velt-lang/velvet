// Puts what JSX gives into the page: which part it becomes.

import { Block, BlockPart } from "./block";
import { ChildPart } from "velvet/core/page/component";
import { ListPart } from "./list";
import { Child, Self, type Part, type Place } from "velvet/core/page/part";
import { removeNodes, TextPart, textOf } from "./text";
import { Cursor } from "./cursor";

/** Puts `v` into the page. */
export function part(v: unknown, at: Cursor): Part {
  if (v instanceof Block) return new BlockPart(v, at);
  if (v instanceof Child) return (v.c as any).part === undefined ? new ChildPart(v, at) : new (v.c as any).part(v, at);
  if (Array.isArray(v)) return new ListPart(v, at);
  if (v instanceof Self) return v.place(at);
  return new TextPart(at.text(textOf(v)), v);
}

/** `p` showing `v`, or another part in its place; where nothing was (`p` null), what shows it at `at`. */
export function patched(p: Part | null, v: unknown, at?: Place): Part {
  // (A page has no place that is no cursor.)
  if (p === null) return part(v, at as Cursor);
  if (p.patch(v)) return p;
  const { first } = p;
  // What goes ends before what comes begins.
  p.end();
  // (Something may have taken the old one out of the page: then nobody knows its place, and the new one is made beside the page, where nothing throws.)
  const made = part(v, new Cursor(first.parentNode ?? document.createDocumentFragment(), first.parentNode && first, false));
  removeNodes(p);
  return made;
}
