// cabins: days as texts, "2027-05-14", and how they are counted and said. In UTC throughout: a day here is a square of a calendar and no moment.

import type { Day } from "./lines";

const MONTHS: readonly string[] = [
  "January",
  "February",
  "March",
  "April",
  "May",
  "June",
  "July",
  "August",
  "September",
  "October",
  "November",
  "December",
];
const WEEK: readonly string[] = ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"];
const LONG = 86400000;

const two = (n: number): string => (n < 10 ? `0${n}` : `${n}`);

/** Days since 1970; NaN for a text that is no day. */
export function countOf(day: Day): number {
  const parts = day.split("-");
  if (parts.length !== 3) {
    return NaN;
  }
  const [year, month, date] = parts.map((part) => Number(part));
  const count = Date.UTC(year, month - 1, date) / LONG;
  return dayOf(count) === day ? count : NaN;
}

export function dayOf(count: number): Day {
  if (!Number.isFinite(count)) {
    return "";
  }
  const at = new Date(count * LONG);
  return `${at.getUTCFullYear()}-${two(at.getUTCMonth() + 1)}-${two(at.getUTCDate())}`;
}

export function isDay(text: string): boolean {
  return text.length === 10 && Number.isFinite(countOf(text));
}

export function today(): Day {
  return dayOf(Math.floor(Date.now() / LONG));
}

export function later(day: Day, by: number): Day {
  return dayOf(countOf(day) + by);
}

/** How many; 0 when one of them is missing or they are the wrong way round. */
export function nightsOf(from: Day, to: Day): number {
  return isDay(from) && isDay(to) && from < to ? countOf(to) - countOf(from) : 0;
}

/**
 * Two days out of an address, where anything may stand: the second is "" when it isn't after the first, and both are when the first is no day. (What only
 * says a day, `said` and the like, takes none that hasn't been looked at.)
 */
export function daysOf(from: string, to: string): [Day, Day] {
  return isDay(from) ? [from, isDay(to) && from < to ? to : ""] : ["", ""];
}

/** 0 for Monday. */
export function weekdayOf(day: Day): number {
  return (((countOf(day) + 3) % 7) + 7) % 7;
}

/** "Fri 14 May": the one way in which this site writes a day. */
export function said(day: Day): string {
  const [, month, date] = day.split("-").map((part) => Number(part));
  return `${WEEK[weekdayOf(day)]} ${date} ${MONTHS[month - 1].slice(0, 3)}`;
}

/** "14 to 17 May", "30 May to 2 June". */
export function saidSpan(from: Day, to: Day): string {
  const [, a, b] = from.split("-").map((part) => Number(part));
  const [, c, d] = to.split("-").map((part) => Number(part));
  return a === c
    ? `${b} to ${d} ${MONTHS[a - 1]}`
    : `${b} ${MONTHS[a - 1]} to ${d} ${MONTHS[c - 1]}`;
}

/** A month is its first day. */
export function monthOf(day: Day): Day {
  return `${day.slice(0, 8)}01`;
}

export function monthAfter(month: Day, by: number): Day {
  const [year, at] = month.split("-").map((part) => Number(part));
  const all = year * 12 + at - 1 + by;
  return `${Math.floor(all / 12)}-${two((all % 12) + 1)}-01`;
}

export function monthName(month: Day, withYear: boolean = true): string {
  const [year, at] = month.split("-").map((part) => Number(part));
  return withYear ? `${MONTHS[at - 1]} ${year}` : MONTHS[at - 1];
}

/** The weeks of a month from Monday on; "" where a day is another month's. */
export function weeksOf(month: Day): Day[][] {
  const first = countOf(month);
  const days = countOf(monthAfter(month, 1)) - first;
  const before = weekdayOf(month);
  const weeks: Day[][] = [];
  for (let at = -before; at < days; at += 7) {
    weeks.push(
      [0, 1, 2, 3, 4, 5, 6].map(
        (i): Day => (at + i < 0 || at + i >= days ? "" : dayOf(first + at + i)),
      ),
    );
  }
  return weeks;
}
