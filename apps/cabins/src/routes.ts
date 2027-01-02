// cabins: the site's addresses. Each choice that somebody makes on a page stands in its address, so a link to it shows the same.

import { flag, number, oneOf, route, text } from "velvet/router";

export type Sort = "ours" | "price" | "stars" | "guests";

export const home = route("/");
/** `q`: words that its name, its place or its sentence has. `place`: the beginning of a cabin's place. `most`: euros a night, 0 for any; `guests`, `beds`: as many at least. */
export const all = route("/cabins", {
  query: {
    q: text(),
    place: text(),
    from: text(),
    to: text(),
    guests: number(0),
    most: number(0),
    beds: number(0),
    lake: flag(),
    sauna: flag(),
    dogs: flag(),
    sort: oneOf<Sort>("ours", "price", "stars", "guests"),
  },
});
export const cabin = route("/cabins/:slug", {
  query: { from: text(), to: text(), guests: number(2) },
});
/** `who`: the second step, who comes. */
export const booking = route("/book/:slug", {
  query: { from: text(), to: text(), guests: number(2), dog: flag(), who: flag() },
});
export const trips = route("/trips");
/** `thanks`: just booked. */
export const trip = route("/trips/:id", { query: { thanks: flag() } });
export const signIn = route("/sign-in");
export const join = route("/join");
