// core, in a browser: where in the app the user is, and the link that the pointer is on: `way-page.velt` calls these. (velvet-platform's platform.mjs
// says how a page takes such a module in, and what its two halves are.)
//
// An address of the app stands behind the page's "#", so that any server will do. The browser's list is the only one that counts: each of its places has
// its number, by which the program knows whether there is one before it.
//
// A canvas has no links. So it stands in an `<a>`, which has the address of the link that the pointer is on, and none beside one. All that happens is the
// canvas's as before, a scroll that begins on a link too; but a middle click, a click with Control or Command, the right button's menu and a long press
// find a link there, and are the browser's own. A plain click is the program's.

/** The program's half. */
export default function wayHost(_, page, start) {
  // Places that the program hasn't taken yet, and its wait for the next.
  const [came, waits] = [[], []];
  const answer = () => {
    while (came.length > 0 && waits.length > 0) waits.shift()(came.shift());
  };
  page.told = {
    came(at, address) {
      came.push(`${at} ${address}`);
      answer();
    },
  };
  const imports = {
    way_first: () => start.address,
    way_first_at: () => start.at,
    way_put: (address, at, instead) => page.tell("put", address, at, !!instead),
    way_go: (by) => page.tell("go", by),
    way_came: () => new Promise((resolve) => (waits.push(resolve), answer())),
    way_under: (address, menu) => page.tell("under", address, !!menu),
  };
  return imports;
}

/** So far (in points) may a press move and still be a click: what is dragged and let go on the same link opens nothing. */
const SLACK = 5;

/** The page's half. */
wayHost.page = (page, program) => {
  const { canvas } = page;
  /** What stands behind the "#", as the program writes it: a browser gives other letters than A to Z as "%C3%A5". */
  const here = () => {
    const address = location.hash.slice(1);
    if (!address.startsWith("/")) return "/";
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
    program.tell("came", at, here());
  });

  const a = document.createElement("a");
  a.style.display = "contents";
  a.rel = "noopener";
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

  program.told = {
    put(address, now, instead) {
      at = now;
      history[instead ? "replaceState" : "pushState"]({ velvet: at }, "", `#${address}`);
    },
    go: (by) => history.go(by),
    under(address, menu) {
      page.linkMenu = menu;
      // (Without an address it is no link for anybody: one that can take the focus would be told to screen readers, around all of the app.)
      for (const [name, value] of [["href", address.startsWith("/") ? `#${address}` : address], ["tabindex", -1]]) {
        if (address === "") a.removeAttribute(name);
        else a.setAttribute(name, value);
      }
    },
  };
  return { address: here(), at };
};
