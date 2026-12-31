// core, in a browser: an app's settings in the page's localStorage: `kept-page.velt` calls these. (velvet-platform's platform.mjs says how a page
// takes such a module in.) The key has the page's path and the app's name. A browser keeps 5 MiB for each address; a private window
// forgets them when it is closed, and Safari forgets those of a page on which nobody pressed for seven days of its use.

const keyOf = (folder, what = "settings") => `velvet ${folder} ${what}`;

/** Gives what went wrong, in words that "they can't be written: …" goes on with; "": nothing. */
function put(key, text) {
  try {
    localStorage.setItem(key, text);
    return "";
  } catch (error) {
    return error.name === "QuotaExceededError" ? "the browser has no more room for this address"
      : `the browser lets this page keep nothing (${error.name})`;
  }
}

export default function kept() {
  const waits = new Map(); // by number: what ends the wait
  const hidden = () => document.visibilityState === "hidden";
  const imports = {
    kept_home: () => location.pathname.replace(/\/index\.html$/, "/").replace(/\/$/, ""),
    kept_read(folder) {
      try {
        return localStorage.getItem(keyOf(folder)) ?? "";
      } catch {
        return ""; // refused: the write says so
      }
    },
    kept_write: (folder, text) => put(keyOf(folder), text),
    kept_aside: (folder) => put(keyOf(folder, "broken"), localStorage.getItem(keyOf(folder))),
    kept_wait: (id, ms) => new Promise((resolve) => {
      if (hidden()) return resolve();
      const timer = setTimeout(over, ms);
      const left = () => hidden() && over();
      function over() {
        clearTimeout(timer);
        document.removeEventListener("visibilitychange", left);
        waits.delete(id);
        resolve();
      }
      document.addEventListener("visibilitychange", left);
      waits.set(id, over);
    }),
    kept_unset: (id) => waits.get(id)?.(),
    kept_hidden: hidden,
  };
  return imports;
}
