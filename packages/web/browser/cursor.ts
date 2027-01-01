// Where something goes in the page, and while a page is taken over the server's node that is there.

import { make, put, shape } from "./nodes";
import type { N } from "./part";

/** Whether it was said that a page isn't what the app makes: one line is enough, as one thing that is wrong brings others. */
export const said = { once: false };
export function differs(found: N, wanted: string): void {
  if (!said.once) console.warn("takeover: the page has", found, "where the app makes", wanted);
  said.once = true;
}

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
    if (this.hydrate && s !== "") {
      if (next instanceof Text) {
        const { data } = next;
        if (data !== s) {
          // (Texts that stand side by side are one in a page that was read.)
          if (data.startsWith(s)) next.splitText(s.length);
          else {
            differs(next, s);
            next.data = s;
          }
        }
        return this.took(next);
      }
      differs(next, s);
    }
    return this.put(new Text(s));
  }

  element(tag: string): { el: N; found: boolean } {
    if (this.hydrate) {
      // What somebody put in front goes, if the element follows; else it is for the next one to look at. (A comment may be a mark of the server's.)
      let n = this.next;
      while (n !== null && n.localName !== tag && !(n instanceof Comment)) n = n.nextSibling;
      if (n !== this.next || n === null) differs(this.next, `<${tag}>`);
      if (n !== null && n.localName === tag) {
        this.rest(n);
        return { el: this.took(n), found: true };
      }
    }
    return { el: this.put(make(shape(tag), this.parent)), found: false };
  }

  /** Takes away what stands from here to `end`, which the app knows nothing of. */
  rest(end: N): void {
    while (this.hydrate && this.next !== end) {
      const { next } = this;
      differs(next, "nothing");
      this.took(next).remove();
    }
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
