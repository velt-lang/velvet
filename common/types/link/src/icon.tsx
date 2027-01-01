// common-link: an icon, as a package of them makes it: one picture for a page and a server, and another app's own drawing in its frame.

import { component } from "velvet/web";
import type { Define } from "velvet/core";

export type IconProps = { size?: number; label?: string } & Define.Slot<"default">;

export const Icon = component<IconProps>(
  ({ props, slots }) => () => (
    <svg
      viewBox="0 0 24 24"
      width={props.size ?? 24}
      height={props.size ?? 24}
      fill="none"
      stroke="currentColor"
      stroke-width={2}
    >
      {props.label !== undefined && <title>{props.label}</title>}
      {slots.default?.()}
    </svg>
  ),
);

export const Kite = component<{ size?: number }>(
  ({ props }) => () => (
    <Icon size={props.size} label="Kite">
      <path d="M12 2l7 9-7 11-7-11z" stroke-linejoin="round" />
    </Icon>
  ),
);
