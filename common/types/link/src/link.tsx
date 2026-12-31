// common-link: for a page and a server: its component and its tags come from one import, and nothing in it is of one alone. For tsc and Velt.

import { trimmed } from "velvet/core";
import { component, type UiEvent } from "velvet/web";

export const Link = component<{ to: string; label: string }>(({ props, signal }) => {
  const seen = signal(false);
  const name = signal("");
  return () => (
    <a
      href={props.to}
      class={seen.value ? "seen" : undefined}
      onClick={(e: UiEvent) => {
        e.preventDefault();
        seen.value = true;
      }}
    >
      {props.label} <input model={trimmed(name)} />
    </a>
  );
});
