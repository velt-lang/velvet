// cabins: what a stay costs, one function for the page that adds up while one chooses and for the server whose sum counts.

import { countOf, dayOf, nightsOf, weekdayOf } from "./days";
import type { Cabin, Day } from "./lines";

export interface Price {
  /** Nights from Friday and from Saturday to the next day. */
  weekend: number;
  other: number;
  cleaning: number;
  /** All of it, in euros. */
  euros: number;
}

export function priceOf(cabin: Cabin, from: Day, to: Day): Price {
  const nights = nightsOf(from, to);
  let weekend = 0;
  for (let n = 0; n < nights; n += 1) {
    const day = weekdayOf(dayOf(countOf(from) + n));
    weekend += day === 4 || day === 5 ? 1 : 0;
  }
  const other = nights - weekend;
  const cleaning = nights === 0 ? 0 : cabin.cleaning;
  return {
    weekend,
    other,
    cleaning,
    euros: weekend * cabin.weekend + other * cabin.night + cleaning,
  };
}
