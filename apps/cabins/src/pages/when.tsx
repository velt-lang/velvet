// cabins: two days in a search: our own calendar over the page where its script is, the browser's fields where it isn't (the stylesheet shows the one or the
// other). The fields are in the form either way, so it is sent the same.

import { component } from "velvet/web";
import { said, saidSpan, today } from "../days";
import type { Day } from "../lines";
import { Calendar } from "./calendar";

export const When = component<{ from: Day; to: Day; choose: (from: Day, to: Day) => void }>((
  { props, signal },
) => {
  const open = signal(false);
  return () => (
    <div class="when">
      <label class="plain">
        Arrive <input type="date" name="from" min={today()} value={props.from} />
      </label>
      <label class="plain">
        Leave <input type="date" name="to" min={today()} value={props.to} />
      </label>
      <button
        type="button"
        class="ours"
        aria-haspopup="dialog"
        aria-expanded={open.value}
        onClick={() => {
          open.value = !open.value;
        }}
      >
        <small>When</small>
        {props.from === ""
          ? "Any days"
          : props.to === "" ? `From ${said(props.from)}` : saidSpan(props.from, props.to)}
      </button>
      <dialog
        class="sheet"
        modal
        open={open.value}
        aria-label="Choose your days"
        onClose={() => {
          open.value = false;
        }}
        onClick={() => {
          // (Beside it: what is in the dialog keeps its presses to itself, and fills it to the edge.)
          open.value = false;
        }}
      >
        <div onClick={(e) => e.stopPropagation()}>
          <Calendar
            from={props.from}
            to={props.to}
            taken={[]}
            months={2}
            choose={(from, to) => {
              props.choose(from, to);
              if (to !== "") {
                open.value = false;
              }
            }}
          />
          {props.from !== "" && (
            <button
              type="button"
              class="more"
              onClick={() => {
                props.choose("", "");
                open.value = false;
              }}
            >
              Any days
            </button>
          )}
        </div>
      </dialog>
    </div>
  );
});
