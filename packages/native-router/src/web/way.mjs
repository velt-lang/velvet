// native/router, in a browser: where in the app the user is: `way-page.velt` calls these. (velvet/platform's platform.mjs says how a page takes such
// a module in, and what its two halves are.)
//
// An address of the app stands behind the page's "#", so that any server of files will do, or is the page's path where the app says what it lies
// under: the program knows which, and the page tells it both. The browser's list is the only one that counts: each of its places has its number
// in `history.state`, by which the program knows whether there is one before it, also after a reload.

/** What of the app stands behind a "#", as the program writes it (a browser gives other letters than A to Z as "%C3%A5"); "": nothing. */
const behind = (hash) => {
  const address = hash.slice(1);
  if (!address.startsWith("/")) return "";
  return address.replace(/(%[89A-F][0-9A-F])+/gi, (letters) => {
    try {
      return decodeURIComponent(letters);
    } catch {
      return letters;
    }
  });
};
/** Both readings of where a page is: of the app behind the "#", and the path with what stands behind it. */
const placeOf = ({ hash, pathname, search }) => [behind(hash), pathname, search + hash];

/** The program's half. */
export default function way(_, page, start) {
  // Where the page is, as far as the program has been told; places that it hasn't taken yet, and its wait for the next.
  let { where, at } = start;
  const [came, waits] = [[], []];
  const answer = () => {
    while (came.length > 0 && waits.length > 0) waits.shift()(came.shift());
  };
  page.told = {
    came(now, place, fresh) {
      [where, at] = [place, now];
      came.push([`${now} ${fresh ? 1 : 0}`, ...place].join("\n"));
      answer();
    },
  };
  const imports = {
    way_address: () => where[0],
    way_path: () => where[1],
    way_rest: () => where[2],
    way_at: () => at,
    way_put(to, now, instead) {
      // (As the page will have it: known here at once, for whoever asks before the page has said so.)
      [where, at] = [placeOf(new URL(to, `http://page${where[1]}${where[2].split("#")[0]}`)), now];
      page.tell("put", to, now, !!instead);
    },
    way_go: (by) => page.tell("go", by),
    way_came: () => new Promise((resolve) => (waits.push(resolve), answer())),
  };
  return imports;
}

/** The page's half. */
way.page = (_, program) => {
  const place = () => placeOf(location);
  const mark = (at) => history.replaceState({ ...history.state, velvet: at }, "");
  let at = history.state?.velvet;
  if (at === undefined) mark((at = 0));
  addEventListener("popstate", () => {
    const known = history.state?.velvet;
    // (The user wrote another address behind the "#", or a link of the page has one: that is a new place.)
    if (known === undefined) mark(at + 1);
    at = known ?? at + 1;
    program.tell("came", at, place(), known === undefined);
  });
  program.told = {
    put(to, now, instead) {
      at = now;
      history[instead ? "replaceState" : "pushState"]({ velvet: at }, "", to);
    },
    go: (by) => history.go(by),
  };
  return { where: place(), at };
};
