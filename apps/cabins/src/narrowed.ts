// cabins: the filters, one function for the page and for the server: what is free comes from the server, and which of those somebody wants is asked nobody.

import type { PageProps } from "velvet/router";
import type { Card } from "./lines";
import type { all } from "./routes";

/** What stands in the address of the list. */
export type Wanted = PageProps<typeof all>["query"];

export const PLACES: readonly string[] = [
  "Lake Orren",
  "Lake Ister",
  "Halla Valley",
  "Birk Ridge",
  "Mossfall",
];

/** Whether a cabin has each of these words somewhere in what its card says, however they are written. */
function says(card: Card, words: readonly string[]): boolean {
  const all = `${card.name} ${card.place} ${card.line}`.toLowerCase();
  return words.every((word) => all.includes(word));
}

function fits(card: Card, wanted: Wanted, words: readonly string[]): boolean {
  return (
    says(card, words) &&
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
  // (Two blanks make an empty word, which every text has.)
  const words = wanted.q.toLowerCase().split(" ");
  const found = cards.filter((card) => fits(card, wanted, words));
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
