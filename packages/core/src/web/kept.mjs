// core, in a browser: an app's settings in the page's localStorage: `kept-page.velt` calls these. (velvet-platform's platform.mjs says how a page
// takes such a module in.) The key has the page's path and the app's name. A browser keeps 5 MiB for each address; a private window
// forgets them when it is closed, and Safari forgets those of a page on which nobody pressed for seven days of its use.
//
// The page's half has the storage. It gives the program all there is at the start, and what another tab writes, so that the program reads without
// asking.

const keyOf = (folder, what = "settings") => `velvet ${folder} ${what}`;

/** The program's half (velvet-platform's platform.mjs says what that is). */
export default function kept(host, page, start) {
  const texts = new Map(start.texts); // as they stand in the page's storage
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
    cleared: () => texts.clear(),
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
      texts.set(keyOf(folder), text);
      page.tell("write", keyOf(folder), text);
    },
    kept_aside(folder) {
      open++;
      page.tell("aside", keyOf(folder), keyOf(folder, "broken"));
    },
    kept_wrote: () => new Promise((resolve) => (asks.push(resolve), answer())),
    kept_wait: (id, ms) => new Promise((resolve) => {
      if (hidden) return resolve();
      const over = () => {
        clearTimeout(timer);
        waits.delete(id);
        resolve();
      };
      const timer = setTimeout(over, ms);
      waits.set(id, over);
    }),
    kept_unset: (id) => waits.get(id)?.(),
    kept_hidden: () => hidden,
  };
  return imports;
}

/** The page's half. */
kept.page = (_, program) => {
  const hidden = () => document.visibilityState === "hidden";
  document.addEventListener("visibilitychange", () => program.tell("hidden", hidden()));
  addEventListener("storage", ({ key, newValue }) => {
    if (key === null) program.tell("cleared");
    else program.tell("text", key, newValue ?? "");
  });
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
  /** Why a broken text couldn't be put aside: then nothing takes its place. */
  let stuck = "";
  program.told = {
    aside(key, to) {
      program.tell("wrote", (stuck = put(to, stands(key))));
    },
    write(key, text) {
      const wrong = stuck || put(key, text);
      stuck = "";
      if (wrong !== "") program.tell("text", key, stands(key));
      program.tell("wrote", wrong);
    },
  };
  return { home: location.pathname.replace(/\/index\.html$/, "/").replace(/\/$/, ""), texts: all(), hidden: hidden() };
};
