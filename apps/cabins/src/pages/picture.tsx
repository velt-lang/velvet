// cabins: a picture of ours, in the size that its place needs. It has its width and height before it is there, so nothing moves when it comes.

import { component } from "velvet/web";
import { WIDTHS } from "../lines";
import type { Picture } from "../lines";

/** `sizes`: how wide its place is, as the browser asks it. `first`: it is seen at once, and isn't waited for until somebody scrolls there. */
export const Shown = component<{ of: Picture; sizes: string; first?: boolean; named?: boolean }>(
  ({ props }) => () => {
    const { file, seen } = props.of;
    const at = (width: number): string => `/pictures/${file}-${width}.webp`;
    return (
      <img
        src={at(960)}
        srcset={WIDTHS.map((width) => `${at(width)} ${width}w`).join(", ")}
        sizes={props.sizes}
        width={1600}
        height={1000}
        alt={props.named === false ? "" : seen}
        loading={props.first === true ? "eager" : "lazy"}
        fetchpriority={props.first === true ? "high" : "auto"}
        decoding={props.first === true ? "sync" : "async"}
      />
    );
  },
);
