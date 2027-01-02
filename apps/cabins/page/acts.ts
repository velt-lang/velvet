// cabins (the page's script alone): what a page does with the browser beside showing things.

import type { Acts } from "../src/acts";

const YEAR = 31536000;

export const browser: Acts = {
  turnLook() {
    const { dataset } = document.documentElement;
    const dark = dataset.look === undefined ? matchMedia("(prefers-color-scheme: dark)").matches : dataset.look === "dark";
    dataset.look = dark ? "light" : "dark";
    // (The server writes it into the next page, so that none comes light first and then turns dark.)
    document.cookie = `look=${dataset.look}; path=/; max-age=${YEAR}; samesite=lax`;
  },
  show(id) {
    const still = matchMedia("(prefers-reduced-motion: reduce)").matches;
    document.getElementById(id)?.scrollIntoView({ behavior: still ? "auto" : "smooth", block: "start" });
  },
  slideTo(id, n) {
    const row = document.getElementById(id);
    row?.scrollTo({ left: n * row.clientWidth, behavior: "instant" });
  },
  slideOf(id) {
    const row = document.getElementById(id);
    return row === null ? 0 : Math.round(row.scrollLeft / Math.max(1, row.clientWidth));
  },
};
