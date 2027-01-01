// native/router, in a browser: where in the app the user is: `way-page.velt` calls these. (velvet/platform's platform.mjs says how a page takes such
// a module in, and what its two halves are.)
//
// An address of the app stands behind the page's "#", so that any server of files will do. The browser's list is the only one that counts: each of
// its places has its number in `history.state`, by which the program knows whether there is one before it, also after a reload.

/** The program's half. */
export default function way(_, page, start) {
  // Where the page is, as far as the program has been told; places that it hasn't taken yet, and its wait for the next.
  let { address, at } = start;
  const [came, waits] = [[], []];
  const answer = () => {
    while (came.length > 0 && waits.length > 0) waits.shift()(came.shift());
  };
  page.told = {
    came(now, where, fresh) {
      [address, at] = [where, now];
      came.push(`${now} ${fresh ? 1 : 0} ${where || "/"}`);
      answer();
    },
  };
  const imports = {
    way_address: () => address,
    way_at: () => at,
    way_put(where, now, instead) {
      [at, address] = [now, where];
      page.tell("put", where, now, !!instead);
    },
    way_go: (by) => page.tell("go", by),
    way_came: () => new Promise((resolve) => (waits.push(resolve), answer())),
  };
  return imports;
}

/** The page's half. */
way.page = (_, program) => {
  /** What stands behind the "#", as the program writes it (a browser gives other letters than A to Z as "%C3%A5"); "": nothing of the app. */
  const here = () => {
    const address = location.hash.slice(1);
    if (!address.startsWith("/")) return "";
    return address.replace(/(%[89A-F][0-9A-F])+/gi, (letters) => {
      try {
        return decodeURIComponent(letters);
      } catch {
        return letters;
      }
    });
  };
  const mark = (at) => history.replaceState({ ...history.state, velvet: at }, "");
  let at = history.state?.velvet;
  if (at === undefined) mark((at = 0));
  addEventListener("popstate", () => {
    const known = history.state?.velvet;
    // (The user wrote another address behind the "#", or a link of the page has one: that is a new place.)
    if (known === undefined) mark(at + 1);
    at = known ?? at + 1;
    program.tell("came", at, here(), known === undefined);
  });
  program.told = {
    put(address, now, instead) {
      at = now;
      history[instead ? "replaceState" : "pushState"]({ velvet: at }, "", `#${address}`);
    },
    go: (by) => history.go(by),
  };
  return { address: here(), at };
};
