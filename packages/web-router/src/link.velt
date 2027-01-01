// web/router: `Link`. In a page it is packages/web/browser/link.ts; this one is written by a server, where nobody clicks.

import { router } from "velvet/router";
import type { LinkProps as Common } from "velvet/router";
import { component } from "velvet/web";

export type LinkProps = Common & { class?: string; id?: string; title?: string };

/**
 * An `<a href>`, as it works without any script. A plain click with the main button changes the page here. One with a modifier key or another button is
 * the browser's, and so is one that somebody else has taken (`preventDefault`). On the page it leads to it has `aria-current="page"`: that is what a menu's style
 * asks for.
 */
export const Link = component<LinkProps>(({ props, slots, inject }) => {
  const r = inject(router);
  return () => (
    <a
      href={r.moves.history.href(props.to.href)}
      class={props.class}
      id={props.id}
      title={props.title}
      aria-current={r.isAt(props.to, props.within ?? false) ? "page" : undefined}
    >
      {slots.default?.()}
    </a>
  );
});
