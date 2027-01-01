// Where something goes in the page, and while a page is taken over the server's node that is there.

import { make, put, shape } from "./nodes";
import type { N } from "./part";

const differs = (found: N, wanted: string): void => console.warn("hydration: the page has", found, "where the app makes", wanted);

/** A place: before `next` in `parent`. While a page is taken over (`hydrate`), `next` is the node to take. */
export class Cursor {
  constructor(readonly parent: N, public next: N, public hydrate: boolean) {}

  put(node: N): N {
    put(this.parent, node, this.next);
    return node;
  }

  private took(node: N): N {
    this.next = node.nextSibling;
    return node;
  }

  text(s: string): N {
    const { next } = this;
    if (this.hydrate && next instanceof Text && s !== "") {
      if (!next.data.startsWith(s)) {
        differs(next, s);
        next.data = s;
      } else if (next.length > s.length) next.splitText(s.length);
      return this.took(next);
    }
    return this.put(new Text(s));
  }

  element(tag: string): { el: N; found: boolean } {
    const { next } = this;
    if (this.hydrate) {
      if (next instanceof Element && next.localName === tag) return { el: this.took(next), found: true };
      differs(next, `<${tag}>`);
    }
    return { el: this.put(make(shape(tag), this.parent)), found: false };
  }

  /** The text of the server's mark that is next, else null. */
  get mark(): string | null {
    return this.hydrate && this.next instanceof Comment ? this.next.data : null;
  }
  /** Goes past the next node. */
  skip(): N {
    return this.took(this.next);
  }
}
