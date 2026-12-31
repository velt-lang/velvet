// common-link: what stands between the tags of a component for a page and a server, in its own tags.

import { Define } from "velvet/core";
import { component } from "velvet/web";

export const Frame = component<{
  title: string;
} & Define.Slot<"default"> & Define.Slot<"row", number>>(
  ({ props, slots }) => () => (
    <section title={props.title}>
      {slots.default?.() ?? <i>nothing</i>}
      {[1, 2].map((n) => (
        <b key={n}>{slots.row?.(n) ?? n}</b>
      ))}
    </section>
  ),
);
