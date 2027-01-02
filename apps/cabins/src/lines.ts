// cabins: the lines, for everybody: the server, its pages and their script have this file. Types, lines and rules; nothing of a server.

import { serverFn, serverForm } from "velvet/rpc";
import type { Rules } from "velvet/use";

/** A day, "2027-05-14": as it stands in an address, sorts as a text, and is the same day everywhere. */
export type Day = string;

/** Nights from the day one comes to the day one leaves, which is the next guest's. */
export interface Span {
  from: Day;
  to: Day;
}

/** One of our pictures: `/pictures/<file>-<width>.webp`, in the widths of `WIDTHS`, each 16 to 9. `seen`: what is on it, for who doesn't see it. */
export interface Picture {
  file: string;
  seen: string;
}

export const WIDTHS: readonly number[] = [480, 960, 1600];

/** What a card shows of a cabin, and what the filters look at. */
export interface Card {
  /** Its name in an address and of its pictures: "heron-point". */
  slug: string;
  name: string;
  /** Where it is, as one says it: "Lake Orren, north shore". */
  place: string;
  /** One sentence. */
  line: string;
  /** Euros for a night, whole ones; from Friday and from Saturday to the next day it is `weekend`. */
  night: number;
  weekend: number;
  guests: number;
  beds: number;
  lake: boolean;
  sauna: boolean;
  dogs: boolean;
  /** Out of five, in tenths: 4.8; and of how many reviews. */
  stars: number;
  reviews: number;
  picture: Picture;
}

export interface Review {
  by: string;
  /** "May 2026" */
  when: string;
  stars: number;
  says: string;
}

export interface Cabin extends Card {
  /** Paragraphs. */
  about: string[];
  /** What is there, as short words: "Wood stove", "Rowing boat". */
  has: string[];
  /** Once for a stay, in euros. */
  cleaning: number;
  /** The fewest nights. */
  fewest: number;
  /** The card's first. */
  pictures: Picture[];
  said: Review[];
}

export interface Booking {
  cabin: string;
  from: Day;
  to: Day;
  guests: number;
  dog: boolean;
  name: string;
  email: string;
  /** What the host should know; may be empty. */
  note: string;
}

export interface Trip extends Span {
  id: number;
  cabin: string;
  /** The cabin's name, as the list shows it. */
  name: string;
  place: string;
  guests: number;
  /** All of it, as it was when it was booked. */
  euros: number;
  cancelled: boolean;
}

export const cabins = {
  /** Those that are free in all of these nights; with "" for both days all there are. The other filters are the page's (narrowed.ts). */
  free: serverFn<Span, Card[]>("cabins/free"),
  /** Three for the front page. */
  chosen: serverFn<void, Card[]>("cabins/chosen"),
  /** 404 for a name that none has. */
  one: serverFn<string, Cabin>("cabins/one"),
  /** The nights from today on that somebody has. */
  taken: serverFn<string, Span[]>("cabins/taken"),
};

export const hearts = {
  /** The slugs, of who asks: a browser that nobody has signed in with has hearts as well. */
  all: serverFn<void, string[]>("hearts/all"),
  set: serverForm<{ cabin: string; on: boolean }, void>("hearts/set"),
};

export const trips = {
  /** Its error says so when somebody else was first. */
  book: serverForm<Booking, Trip>("trips/book"),
  all: serverFn<void, Trip[]>("trips/all"),
  one: serverFn<number, Trip>("trips/one"),
  cancel: serverForm<{ trip: number }, void>("trips/cancel"),
};

export interface SignIn {
  email: string;
  password: string;
}

export interface Joining extends SignIn {
  name: string;
}

export const people = {
  /** The name of whoever asks; "" for a stranger. */
  me: serverFn<void, string>("people/me"),
  signIn: serverForm<SignIn, void>("people/sign-in"),
  join: serverForm<Joining, void>("people/join"),
  signOut: serverForm<void, void>("people/sign-out"),
};

/** The longest stay that is taken. */
export const LONGEST = 28;

/** The shortest password that is taken. */
export const SHORTEST = 8;

/** Something, an @, something. Whether letters arrive there only a letter tells. */
function isAddress(email: string): boolean {
  const text = email.trim();
  const at = text.indexOf("@");
  return at > 0 && at < text.length - 1;
}

export const joinRules: Rules<Joining> = (who, issues) => {
  if (who.name.trim() === "") {
    issues.wrong("name", "What shall we call you?");
  }
  if (!isAddress(who.email)) {
    issues.wrong("email", "An address, with an @ in it.");
  }
  if (who.password.length < SHORTEST) {
    issues.wrong("password", `${SHORTEST} letters at least.`);
  }
};

/** What the type can't say and needs nothing but what was typed. Whether the nights are free, and the cabin big enough, the server knows alone. */
export const bookingRules: Rules<Booking> = (booking, issues) => {
  if (booking.from === "" || booking.to === "" || booking.to <= booking.from) {
    issues.wrong("from", "Choose the day you come and the day you leave.");
  }
  if (booking.name.trim() === "") {
    issues.wrong("name", "Who shall we expect?");
  }
  if (!isAddress(booking.email)) {
    issues.wrong("email", "An address that we can write to.");
  }
  if (!Number.isInteger(booking.guests) || booking.guests < 1) {
    issues.wrong("guests", "One guest at least.");
  }
  if (booking.note.length > 1000) {
    issues.wrong("note", "A thousand letters at most.");
  }
};
