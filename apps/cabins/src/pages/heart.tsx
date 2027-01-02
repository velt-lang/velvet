// cabins: a heart. It answers at once and asks afterwards: when the server says no it goes back, and says so.

import { component } from "velvet/web";
import { hearts } from "../lines";

const Sign = component<{}>(
  () => () => (
    <svg viewBox="0 0 24 24" aria-hidden="true">
      <path d="M12 20.3 4.7 13a4.9 4.9 0 0 1 7-6.9l.3.3.3-.3a4.9 4.9 0 0 1 7 6.9z" />
    </svg>
  ),
);

/** `words`: with "Keep" and "Kept" beside it, as on the cabin's own page. */
export const Heart = component<{ cabin: string; name: string; words?: boolean }>((c) => {
  const { props } = c;
  const kept = c.useData("hearts", () => hearts.all());
  // What was pressed here and the server hasn't said yet; null: what it says.
  const wanted = c.signal<boolean | null>(null);
  const wrong = c.signal(false);
  const on = (): boolean => wanted.value ?? (kept.value ?? []).includes(props.cabin);
  let asking = false;
  const press = async (): Promise<void> => {
    wanted.value = !on();
    wrong.value = false;
    if (asking) {
      return;
    }
    asking = true;
    try {
      // (Somebody may press again meanwhile: the last one counts.)
      let sent = !on();
      while (on() !== sent) {
        sent = on();
        await hearts.set({ cabin: props.cabin, on: sent });
      }
    } catch {
      wrong.value = true;
      wanted.value = null;
    }
    asking = false;
  };
  return () => (
    <form
      class="hold"
      action={hearts.set.action}
      method="post"
      onSubmit={(e) => {
        e.preventDefault();
        void press();
      }}
    >
      <input type="hidden" name="cabin" value={props.cabin} />
      <input type="hidden" name="on" value={on() ? "false" : "true"} />
      <button
        class={props.words === true ? "keep" : "heart"}
        aria-pressed={on()}
        aria-label={props.words === true ? undefined : `Keep ${props.name}`}
      >
        <Sign />
        {props.words === true && (on() ? " Kept" : " Keep")}
      </button>
      <span class="oops" role="status">
        {wrong.value ? "That didn't reach us. Try again?" : ""}
      </span>
    </form>
  );
});
