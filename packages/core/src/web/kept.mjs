// core, in a browser: an app's settings in the page's localStorage: `kept-page.velt` calls these. (velvet-platform's platform.mjs says how a page
// takes such a module in.) The key has the page's path and the app's name. A browser keeps 5 MiB for each address; a private window
// forgets them when it is closed, and Safari forgets those of a page on which nobody pressed for seven days of its use.
//
// The page's half has the storage. It gives the program all there is at the start, and what another tab writes, so that the program reads without
// asking. A browser may tell of that late, as while the page lies in the cache for Back or a phone has stopped it. So a write names the text
// that it was made of. Where another one stands by now nothing is written, the program gets that text, and does its change to it.

/**
 * A program in a worker waits no longer than this before it writes (ms): when the page is left for good a worker is stopped before it hears of it, and what
 * it hasn't told by then is lost.
 */
const HURRIES = 30;

/** What a write gives then, in place of what went wrong. */
const AGAIN = "again";

const keyOf = (folder, what = "settings") => `velvet ${folder} ${what}`;

/** The program's half (velvet-platform's platform.mjs says what that is). */
export default function kept(host, page, start) {
  let texts = new Map(start.texts); // as they stand in the page's storage
  const waits = new Map(); // by number: what ends the wait
  let { hidden } = start;
  // The writes that the page hasn't answered yet, what went wrong with one, and who waits for that.
  let [open, wrong, asks] = [0, "", []];
  const answer = () => {
    if (open > 0 || asks.length === 0) return;
    for (const ask of asks.splice(0)) ask(wrong);
    wrong = "";
  };
  page.told = {
    text: (key, text) => void texts.set(key, text),
    all: (now) => void (texts = new Map(now)),
    wrote(refused) {
      open--;
      wrong ||= refused;
      answer();
    },
    hidden(is) {
      hidden = is;
      if (hidden) for (const over of [...waits.values()]) over();
    },
  };
  const imports = {
    kept_home: () => start.home,
    kept_read: (folder) => texts.get(keyOf(folder)) ?? "",
    kept_write(folder, text) {
      open++;
      const key = keyOf(folder);
      page.tell("write", key, text, texts.get(key) ?? "");
    },
    kept_aside(folder) {
      open++;
      page.tell("aside", keyOf(folder, "broken"), texts.get(keyOf(folder)) ?? "");
    },
    kept_wrote: () => new Promise((resolve) => (asks.push(resolve), answer())),
    kept_wait: (id, ms) => new Promise((resolve) => {
      if (hidden) return resolve();
      const over = () => {
        clearTimeout(timer);
        waits.delete(id);
        resolve();
      };
      const timer = setTimeout(over, globalThis.document ? ms : Math.min(ms, HURRIES));
      waits.set(id, over);
    }),
    kept_unset: (id) => waits.get(id)?.(),
    // (Beside a worker nothing says that it is time.)
    kept_hidden: () => hidden || !globalThis.document,
  };
  return imports;
}

/** The page's half. */
kept.page = (_, program) => {
  const hidden = () => document.visibilityState === "hidden";
  const stands = (key) => {
    try {
      return localStorage.getItem(key) ?? "";
    } catch {
      return "";
    }
  };
  /** Gives what went wrong, in words that "they can't be written: …" goes on with; "": nothing. */
  const put = (key, text) => {
    try {
      localStorage.setItem(key, text);
      return "";
    } catch (error) {
      return error.name === "QuotaExceededError" ? "the browser has no more room for this address"
        : `the browser lets this page keep nothing (${error.name})`;
    }
  };
  const all = () => {
    try {
      return Object.entries(localStorage).filter(([key]) => key.startsWith("velvet "));
    } catch {
      return []; // refused: the write says so
    }
  };
  const anew = () => program.tell("all", all());
  addEventListener("storage", anew);
  // The page is back, and nobody told it what others wrote meanwhile.
  addEventListener("pageshow", (e) => e.persisted && anew());
  document.addEventListener("resume", anew);
  document.addEventListener("visibilitychange", () => {
    if (!hidden()) anew();
    program.tell("hidden", hidden());
  });

  /** Why a broken text couldn't be put aside: then nothing takes its place. */
  let stuck = "";
  program.told = {
    aside(to, was) {
      stuck = put(to, was);
      program.tell("wrote", stuck);
    },
    write(key, text, was) {
      const wrong = stuck || (stands(key) === was ? put(key, text) : AGAIN);
      stuck = "";
      program.tell("text", key, stands(key));
      program.tell("wrote", wrong);
    },
  };
  return { home: location.pathname.replace(/\/index\.html$/, "/").replace(/\/$/, ""), texts: all(), hidden: hidden() };
};
