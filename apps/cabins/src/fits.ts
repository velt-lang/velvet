// cabins: whether a stay suits a cabin, one function for the page, which says it while one chooses, and for the server, whose word counts. Whether the nights
// are free is asked apart: the page knows it from a moment ago, and the server when it writes the stay down.

import { isDay, later, nightsOf, today } from "./days";
import { LONGEST } from "./lines";
import type { Cabin, Day, Span } from "./lines";

/** So far ahead a stay may begin, in days. */
const AHEAD = 400;

export interface Stay extends Span {
  guests: number;
  dog: boolean;
}

export interface Against {
  field: "from" | "to" | "guests" | "dog";
  says: string;
}

function againstDays(of: Cabin, from: Day, to: Day): Against | null {
  if (!isDay(from) || !isDay(to) || to <= from) {
    return { field: "from", says: "Choose the day you come and the day you leave." };
  }
  if (from < today() || from > later(today(), AHEAD)) {
    return { field: "from", says: "We take bookings from today on, for a year ahead." };
  }
  if (nightsOf(from, to) > LONGEST) {
    return { field: "to", says: `${LONGEST} nights at most.` };
  }
  return nightsOf(from, to) < of.fewest
    ? { field: "to", says: `${of.fewest} nights at least, here.` }
    : null;
}

/** All that is against it; empty: it suits. */
export function against(of: Cabin, { from, to, guests, dog }: Stay): Against[] {
  const found: Against[] = [];
  const days = againstDays(of, from, to);
  if (days !== null) {
    found.push(days);
  }
  if (!Number.isInteger(guests) || guests < 1) {
    found.push({ field: "guests", says: "One guest at least." });
  } else if (guests > of.guests) {
    found.push({ field: "guests", says: `${of.name} sleeps ${of.guests}.` });
  }
  if (dog && !of.dogs) {
    found.push({ field: "dog", says: "No dogs here, sorry: the next guest may be allergic." });
  }
  return found;
}

/** Whether somebody has one of these nights. */
export function isTaken(taken: readonly Span[], from: Day, to: Day): boolean {
  return taken.some((span) => span.from < to && from < span.to);
}
