// cabins: days, and what a stay costs: one file for the page, which adds up while somebody picks days, and for the server, whose word counts.

import type { Card, Day, Span } from "./lines";

const DAY = 86400000;

/** The day as a number of days, for reckoning; NaN: the text is none. ("2027-02-30" is none either: a day is what comes out again as it went in.) */
function numberOf(day: Day): number {
  if (day.length !== 10 || day[4] !== "-" || day[7] !== "-") {
    return NaN;
  }
  const [year, month, date] = [
    Number(day.slice(0, 4)),
    Number(day.slice(5, 7)),
    Number(day.slice(8)),
  ];
  const at = Date.UTC(year, month - 1, date) / DAY;
  return dayOf(at) === day ? at : NaN;
}

function dayOf(at: number): Day {
  return Number.isNaN(at) ? "" : new Date(at * DAY).toISOString().slice(0, 10);
}

export function isDay(text: string): boolean {
  return !Number.isNaN(numberOf(text));
}

/** So many days later, or earlier. */
export function later(day: Day, by: number): Day {
  return dayOf(numberOf(day) + by);
}

/** 0 is a Monday, 6 a Sunday: as a week begins in the calendar. */
export function weekday(day: Day): number {
  // (The first day of 1970 was a Thursday.)
  return (((numberOf(day) + 3) % 7) + 7) % 7;
}

/** How many nights; 0 when one of the two is no day, or the second isn't after the first. */
export function nights({ from, to }: Span): number {
  const n = numberOf(to) - numberOf(from);
  return n > 0 ? n : 0;
}

/** Whether two stays want the same night. Who leaves on the day that another comes is in nobody's way. */
export function meet(a: Span, b: Span): boolean {
  return a.from < b.to && b.from < a.to;
}

/** What a stay comes to, in whole euros, with what it is made of. */
export interface Price {
  /** Nights from Friday and from Saturday, and all others; each so often its price. */
  weekend: number;
  other: number;
  /** All nights, without the cleaning. */
  stay: number;
  cleaning: number;
  all: number;
}

export function price(
  of: Pick<Card, "night" | "weekend"> & { cleaning: number },
  span: Span,
): Price {
  let weekend = 0;
  const n = nights(span);
  const first = n === 0 ? 0 : weekday(span.from);
  for (let i = 0; i < n; i++) {
    const day = (first + i) % 7;
    weekend += day === 4 || day === 5 ? 1 : 0;
  }
  const other = n - weekend;
  const stay = weekend * of.weekend + other * of.night;
  const cleaning = n === 0 ? 0 : of.cleaning;
  return { weekend, other, stay, cleaning, all: stay + cleaning };
}
