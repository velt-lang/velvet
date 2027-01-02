// web: `Link`, an `<a href>` that changes the page here. It works without any script, and whatever a click asks of the browser the browser does.

import { router } from "velvet/router/page";
import type { Router } from "velvet/router/page";
import { block, template } from "./block";
import type { Context } from "velvet/core/page/cx";

/** The attributes in their order, and what stands between the tags. */
const A = template(["a", {}, [["href", 0], ["class", 1], ["id", 2], ["title", 3], ["aria-current", 4], ["onClick", 5]], [6]], [2, 2, 2, 2, 2, 3, 0]);

const setup = ({ props, slots, inject }: Context) => {
  const r: Router = inject(router as any);
  const click = (e: MouseEvent): void => {
    // (Another button, a new tab, a download, or somebody has taken it already.)
    if (e.defaultPrevented || e.button !== 0 || e.metaKey || e.ctrlKey || e.shiftKey || e.altKey) return;
    e.preventDefault();
    r.go(props.to, props.replace === true, props.scroll === false);
  };
  return () => {
    const { to, within, class: name, id, title } = props;
    return block(A, [r.moves.history.href(to.href), name, id, title, r.isAt(to, within === true) ? "page" : null, click, slots.default?.()]);
  };
};
export const Link: any = Object.assign(() => null, { setup });
