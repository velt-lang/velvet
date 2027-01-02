// cabins: a field of a form with its name over it and what is wrong under it. The field itself stands between the tags, and names `<of>-wrong` as what describes it.

import type { Define } from "velvet/core";
import { component } from "velvet/web";

export const Line = component<{
  of: string;
  label: string;
  says: string | null;
} & Define.Slot<"default">>(
  ({ props, slots }) => () => (
    <div class="line">
      <label>
        <span>{props.label}</span>
        {slots.default?.()}
      </label>
      <p class="wrong" id={`${props.of}-wrong`} role="status">
        {props.says ?? ""}
      </p>
    </div>
  ),
);
