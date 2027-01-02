// platform, in a browser: holding the pointer (vui.h's `vui_window_lock_pointer`), by the browser's own pointer lock. It is a module of its own, which
// only the page of a program that asks for it has.
//
// A browser gives the pointer some time after it was asked, and only soon after a click or a key, and it takes it back by itself: at Escape, and when the
// user goes elsewhere. So the program is told of each change, and asks again at the next click. That it was refused is told to nobody: nothing changed.

const [LOCK, DELTA] = [15, 16];

export default function holdHost(host, page) {
  let held = false;
  page.told = { held: (on) => void (held = on) };
  const imports = {
    hold_pointer(on) {
      if (on === 0) held = false; // (the page may hear of it later)
      page.tell("hold", on !== 0);
      return held ? 1 : 0;
    },
  };
  return imports;
}

/** The page's half (platform.mjs says what that is): gives `page.hold`, which input.mjs asks. */
holdHost.page = (page, program) => {
  const { canvas } = page;
  let say = () => {};
  /** As the program knows it, what it asked for last, and that the browser hasn't answered yet. */
  let [held, wanted, busy] = [false, false, false];
  /** That we gave it back ourselves, after which a browser asks for no new click; and that the user did, after which none counts that came before. */
  let [gave, stopped] = [false, false];
  /** Without the system's acceleration, until the browser says that it can't. */
  let raw = { unadjustedMovement: true };
  /** That the browser says no by an event alone. */
  let silent = false;

  const has = () => document.pointerLockElement === canvas;
  const tell = (on) => {
    if (held === on) return;
    held = on;
    program.tell("held", on);
    say({ kind: LOCK, a: on ? 1 : 0 });
  };
  const refused = (error) => {
    if (raw && wanted && error?.name === "NotSupportedError") {
      raw = undefined;
      return request();
    }
    [busy, wanted] = [false, false];
  };
  const request = () => {
    busy = true;
    const answer = canvas.requestPointerLock(raw);
    // (Firefox, and Safari before 18.4, give no promise: there an event says no. Who gives one sends the event too.)
    silent = !answer;
    answer?.catch(refused);
  };
  const allowed = () => page.has && canvas.requestPointerLock && !stopped && (gave || navigator.userActivation?.isActive !== false);
  /** Goes on to what is wanted, when nothing is on its way. */
  const settle = () => {
    if (busy) return;
    if (wanted && !has()) {
      if (allowed()) request();
      else wanted = false;
    } else if (!wanted && has()) {
      [busy, gave] = [true, true];
      document.exitPointerLock();
    }
    tell(wanted && has());
  };
  const want = (on) => {
    wanted = on;
    settle();
  };

  document.addEventListener("pointerlockchange", () => {
    if (!has() && !busy) [wanted, gave, stopped] = [false, false, true];
    busy = false;
    settle();
  });
  document.addEventListener("pointerlockerror", () => silent && busy && refused());
  // (A second button while one is down is no `pointerdown`, but a `mousedown`.)
  for (const name of ["pointerdown", "mousedown", "keydown"]) document.addEventListener(name, (e) => e.key !== "Escape" && !e.repeat && (stopped = false), { capture: true });

  page.hold = {
    open(to, signal) {
      say = to;
      signal.addEventListener("abort", () => {
        say = () => {};
        want(false);
      });
    },
    /** The window has the keyboard no longer. */
    end: () => want(false),
    /** Whether a movement is one of a pointer that is held: then it is told here. */
    moved(e, c) {
      if (!has()) return false;
      const { movementX: x, movementY: y } = e;
      if (held && (x !== 0 || y !== 0)) say({ kind: DELTA, c, x, y, z: x, w: y });
      return true;
    },
  };
  program.told = { hold: want };
};
