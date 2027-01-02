// Nodes of a page: made from what JSX says, and put into their place.

const SVG = "http://www.w3.org/2000/svg";

/** The part of JSX that never changes. A text is a string; `tag` is "" for several nodes without one around them. */
export interface Shape {
  readonly tag: string;
  readonly fixed: Record<string, string>;
  readonly children: (Shape | string)[];
  /** What was made of it once, to be copied: in HTML ("false"), and inside of an `<svg>` ("true"). */
  kept: Record<string, Node>;
}
export const shape = (tag: string, fixed: Record<string, string> = {}, children: (Shape | string)[] = []): Shape => ({ tag, fixed, children, kept: {} });

function built({ tag, fixed, children }: Shape, svg: boolean): Node {
  svg ||= tag === "svg";
  const el = tag === "" ? document.createDocumentFragment() : svg ? document.createElementNS(SVG, tag) : document.createElement(tag);
  for (const name in fixed) (el as Element).setAttribute(name, fixed[name]);
  for (const c of children) el.append(typeof c === "string" ? c : built(c, svg && tag !== "foreignObject"));
  return el;
}

/** New nodes for a place in `parent`: whether that is in an `<svg>` matters. */
export function make(shape: Shape, parent: Element): Node {
  const svg = parent.namespaceURI === SVG && parent.localName !== "foreignObject";
  return (shape.kept[svg + ""] ??= built(shape, svg)).cloneNode(true);
}

/**
 * Puts `node`, new or from elsewhere in `parent`, before `before` (null: last). One that only moves keeps its focus, its scrolling and its frames, where the browser can.
 * Safari can't: there the focus is given back, so that who types in a row goes on typing when the rows are sorted.
 */
export function put(parent: any, node: Node, before: Node | null): void {
  const had = document.activeElement as HTMLElement;
  ((node.parentNode === parent && parent.moveBefore) || parent.insertBefore).call(parent, node, before);
  // (It was in what moved, for nothing new has it; and it is lost, and not taken by something that wants it.)
  if (node.contains(had) && document.activeElement === document.body) had.focus({ preventScroll: true });
}
