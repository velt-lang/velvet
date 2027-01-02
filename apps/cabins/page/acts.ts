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
  changes(show, { to, from }) {
    const [there, here] = [to.href, from?.href ?? ""].map((href) => href.split(/[?#]/)[0]);
    // (Another query is the same page. A browser without transitions has no such function.)
    if (there === here || !document.startViewTransition || matchMedia("(prefers-reduced-motion: reduce)").matches) {
      show();
      return;
    }
    const slug = [there, here].find((path) => path.startsWith("/cabins/"))?.slice(8);
    /** The card of that cabin, on the page that is there now: its picture is the one that grows. */
    const card = (name: string): void => {
      if (slug !== undefined) {
        document.querySelector<HTMLElement>(`.card[data-cabin="${CSS.escape(slug)}"] figure`)?.style.setProperty("view-transition-name", name);
      }
    };
    card("shown");
    const goes = document.startViewTransition(async () => {
      card("none");
      show();
      // (What that changes stands on the page in the same turn, and no sooner.)
      await null;
      card("shown");
    });
    // (Skipped, as somebody has gone on already, it is over as well.)
    void goes.finished.finally(() => card("none")).catch(() => {});
  },
};
