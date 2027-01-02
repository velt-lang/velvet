// cabins: the filters, one function for the page and for the server: what is free comes from the server, and which of those somebody wants is asked nobody.

import type { Card } from "./lines";
import type { Sort } from "./routes";

export interface Wanted {
  place: string;
  guests: number;
  most: number;
  beds: number;
  lake: boolean;
  sauna: boolean;
  dogs: boolean;
  sort: Sort;
}

export const PLACES: readonly string[] = [
  "Lake Orren",
  "Lake Ister",
  "Halla Valley",
  "Birk Ridge",
  "Mossfall",
];

function fits(card: Card, wanted: Wanted): boolean {
  return (
    card.place.startsWith(wanted.place) &&
    card.guests >= wanted.guests &&
    (wanted.most <= 0 || card.night <= wanted.most) &&
    card.beds >= wanted.beds &&
    (!wanted.lake || card.lake) &&
    (!wanted.sauna || card.sauna) &&
    (!wanted.dogs || card.dogs)
  );
}

/** A new list; those that are alike stay in our own order. */
export function narrowed(cards: readonly Card[], wanted: Wanted): Card[] {
  const found = cards.filter((card) => fits(card, wanted));
  switch (wanted.sort) {
    case "price":
      return found.sort((a, b) => a.night - b.night);
    case "stars":
      return found.sort((a, b) => b.stars - a.stars);
    case "guests":
      return found.sort((a, b) => b.guests - a.guests);
    default:
      return found;
  }
}
