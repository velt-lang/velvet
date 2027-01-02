// cabins: a calendar in which one chooses the day one comes and the day one leaves. What is taken can't be pressed, and no stay goes over it.

import { component } from "velvet/web";
import { later, monthAfter, monthName, monthOf, nightsOf, said, today, weeksOf } from "../days";
import { LONGEST } from "../lines";
import type { Day, Span } from "../lines";

/** `taken`: nights that somebody has. `choose` is told both days; `to` is "" while only the first is chosen. */
export const Calendar = component<{
  from: Day;
  to: Day;
  taken: readonly Span[];
  months: number;
  choose: (from: Day, to: Day) => void;
}>(({ props, signal }) => {
  const now = today();
  const month = signal(monthOf(props.from === "" ? now : props.from));
  const isTaken = (day: Day): boolean => props.taken.some(
    (span) => span.from <= day && day < span.to,
  );
  /** Whether each night from one day to the other is free. */
  const isFree = (from: Day, to: Day): boolean =>
    !props.taken.some((span) => span.from < to && from < span.to);
  const second = (): boolean => props.from !== "" && props.to === "";
  const may = (day: Day): boolean => {
    if (day < now) {
      return false;
    }
    // (One may leave on the day that somebody else comes.)
    if (second() && day > props.from) {
      return nightsOf(props.from, day) <= LONGEST && isFree(props.from, day);
    }
    return !isTaken(day);
  };
  const press = (day: Day): void => {
    if (second() && day > props.from) {
      props.choose(props.from, day);
    } else {
      props.choose(day, "");
    }
  };
  const looks = (day: Day): string => {
    const { from, to } = props;
    return day === from
      ? (to === "" ? "day from alone" : "day from")
      : day === to ? "day to" : from < day && day < to ? "day in" : "day";
  };
  return () => (
    <div class="calendar">
      <div class="months">
        {[...Array(props.months).keys()].map((n) => {
          const shown = monthAfter(month.value, n);
          return (
            <div class="month" key={n}>
              <h3>{monthName(shown)}</h3>
              <table>
                <thead>
                  <tr>
                    {["Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"].map((name) => (
                      <th key={name} scope="col">
                        {name}
                      </th>
                    ))}
                  </tr>
                </thead>
                <tbody>
                  {weeksOf(shown).map((week, i) => (
                    <tr key={`${i}`}>
                      {week.map((day, d) => (
                        <td key={`${d}`}>
                          {day !== "" && (
                            <button
                              type="button"
                              class={looks(day)}
                              disabled={!may(day)}
                              aria-label={said(day)}
                              aria-pressed={day === props.from || day === props.to}
                              onClick={() => press(day)}
                            >
                              {Number(day.slice(8))}
                            </button>
                          )}
                        </td>
                      ))}
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>
          );
        })}
      </div>
      <div class="turn">
        <button
          type="button"
          disabled={month.value <= now}
          onClick={() => {
            month.value = monthAfter(month.value, -1);
          }}
        >
          {monthName(monthAfter(month.value, -1), false)}
        </button>
        <span class="quiet" role="status">
          {props.from === ""
            ? "Choose the day you come"
            : props.to === ""
              ? "And the day you leave"
              : nightsSaid(nightsOf(props.from, props.to))}
        </span>
        <button
          type="button"
          disabled={month.value > later(now, 330)}
          onClick={() => {
            month.value = monthAfter(month.value, 1);
          }}
        >
          {/* (A phone shows one month of them: the stylesheet has the word that is right.) */}
          <span class="wide-only">{monthName(monthAfter(month.value, props.months), false)}</span>
          <span class="phone-only">{monthName(monthAfter(month.value, 1), false)}</span>
        </button>
      </div>
    </div>
  );
});

const WORDS: readonly string[] = [
  "No",
  "One",
  "Two",
  "Three",
  "Four",
  "Five",
  "Six",
  "Seven",
  "Eight",
  "Nine",
  "Ten",
];

/** "Three nights", "14 nights". */
export function nightsSaid(nights: number): string {
  const count = nights < WORDS.length ? WORDS[nights] : `${nights}`;
  return `${count} ${nights === 1 ? "night" : "nights"}`;
}
