// native/router, in a browser: where in the app the user is: `way-page.velt` calls these. (velvet/platform's platform.mjs says how a page takes such
// a module in, and what its two halves are.)
//
// An address of the app stands behind the page's "#", so that any server of files will do, or is the page's path where the app says what it lies
// under: the program knows which, and the page tells it both. The browser's list is the only one that counts: each of its places has its number
// in `history.state`, by which the program knows whether there is one before it, also after a reload.
//
// A canvas has no links. So it stands in an `<a>`, which has the address of the link that the pointer is on, and none beside one. All that happens is
// the canvas's as before; but a middle click, a click with Control, Command or Shift and the right button's menu find a link there, and are the
// browser's own: a new tab begins at that place. A plain click is the program's.

/**
 * What of the app stands behind a "#", as the program wrote it: a browser codes letters beyond A to Z and blanks, "%C3%A5" (`written` of
 * velvet/router says the same of a path); "": nothing.
 */
const behind = (hash) => {
  const address = hash.slice(1);
  if (!address.startsWith("/")) return "";
  try {
    return decodeURI(address);
  } catch {
    return address;
  }
};
/** Both readings of where a page is: of the app behind the "#", and the path with what stands behind it. */
const placeOf = ({ hash, pathname, search }) => [behind(hash), pathname, search + hash];

/** The program's half. */
export default function way(_, page, start) {
  // Where the page is, as far as the program has been told; places that it hasn't taken yet, and its wait for the next.
  let { where, at } = start;
  // How many places the program has written. The page says with each step which of them it had by then: a step from before the last one is
  // dropped, as the page then says where it is once it has that one.
  let puts = 0;
  const [came, waits] = [[], []];
  const answer = () => {
    while (came.length > 0 && waits.length > 0) waits.shift()(came.shift());
  };
  page.told = {
    came(now, place, fresh, had) {
      if (had < puts) return;
      [where, at] = [place, now];
      came.push(fresh ? "1" : "0");
      answer();
    },
  };
  const imports = {
    way_address: () => where[0],
    way_path: () => where[1],
    way_rest: () => where[2],
    way_at: () => at,
    way_put(to, instead) {
      // (As the page will have it: known here at once, for whoever asks before the page has said so.)
      [where, at] = [placeOf(new URL(to, `http://page${where[1]}${where[2].split("#")[0]}`)), instead ? at : at + 1];
      puts += 1;
      page.tell("put", to, at, !!instead, puts);
    },
    way_go: (by) => page.tell("go", by),
    way_under: (to) => page.tell("under", to),
    way_title: (title) => page.tell("title", title),
    way_came: () => new Promise((resolve) => (waits.push(resolve), answer())),
  };
  return imports;
}

/** So far (in points) may a press move and still be a click: what is dragged and let go on the same link opens nothing. */
const SLACK = 5;

/** The page's half. */
way.page = (page, program) => {
  const { canvas } = page;
  const a = document.createElement("a");
  a.style.display = "contents";
  a.rel = "noopener";
  // (Never one for screen readers: they have the app's own links, and this would be told around all of it.)
  a.setAttribute("role", "none");
  a.draggable = false;
  canvas.before(a);
  a.append(canvas);
  page.around = a;
  let pressed = null;
  a.addEventListener("pointerdown", (e) => (pressed = { to: a.getAttribute("href"), x: e.clientX, y: e.clientY }), { capture: true });
  for (const name of ["click", "auxclick"]) {
    a.addEventListener(name, (e) => {
      const plain = name === "click" && !(e.ctrlKey || e.metaKey || e.shiftKey || e.altKey);
      const still = pressed !== null && pressed.to === a.getAttribute("href") && Math.hypot(e.clientX - pressed.x, e.clientY - pressed.y) <= SLACK;
      if (plain || !still) e.preventDefault();
    });
  }
  const place = () => placeOf(location);
  const mark = (at) => history.replaceState({ ...history.state, velvet: at }, "");
  let at = history.state?.velvet;
  if (at === undefined) mark((at = 0));
  /** How many of the program's places the page has. */
  let had = 0;
  addEventListener("popstate", () => {
    const known = history.state?.velvet;
    // (The user wrote another address behind the "#", or a link of the page has one: that is a new place.)
    if (known === undefined) mark(at + 1);
    at = known ?? at + 1;
    program.tell("came", at, place(), known === undefined, had);
  });
  program.told = {
    put(to, believed, instead, count) {
      // The page counts. The program wrote this from where it believed it was; a step of the browser's may have come between, which it
      // hadn't heard of yet: then it is told where it is, as of a new place.
      const next = instead ? at : at + 1;
      had = count;
      // A browser takes only so many changes of its address in a while: Safari throws past 100 in 30 seconds, Chrome drops them past 200 in 10
      // without a word. Then the page is where it was, and the program is told so: what the app shows and the address agree again.
      let taken = false;
      try {
        history[instead ? "replaceState" : "pushState"]({ velvet: next }, "", to);
        taken = history.state?.velvet === next && new URL(to, location.href).href === location.href;
      } catch {
        // (Refused: as if it hadn't been asked.)
      }
      if (taken) at = next;
      if (!taken) program.tell("came", at, place(), false, had);
      else if (believed !== at) program.tell("came", at, place(), true, had);
    },
    go: (by) => history.go(by),
    title: (title) => void (document.title = title),
    under(to) {
      // (The program tells only a place of this app, which velvet/core's `ownPath` has let through; "": the pointer is on no link.)
      page.linkMenu = to !== "";
      // (Without an address it is no link for anybody: one that can take the focus would be told to screen readers, around all of the app.)
      for (const [name, value] of [["href", to], ["tabindex", -1]]) {
        if (to !== "") a.setAttribute(name, value);
        else a.removeAttribute(name);
      }
    },
  };
  return { where: place(), at };
};
