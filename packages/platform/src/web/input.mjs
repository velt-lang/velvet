// platform, in a browser: what the user does with mouse, wheel, fingers and keys on the canvas, as the events of native/vui.h (the same
// promises: what was pressed is let go, a finger that began ends, focus is told last).

const [KEY, TEXT, MOVE, BUTTON, SCROLL, FOCUS, LEAVE, EDIT, PINCH, TOUCH] = [1, 2, 3, 4, 5, 7, 10, 23, 25, 28];
const [BEGIN, MOVED, END, CANCEL] = [1, 2, 3, 4];
/** Button of ours by the browser's: left, middle, right, back, forward. */
const BUTTONS = [0, 2, 1, 3, 4];
/** After so many ms without a step two fingers on a trackpad are said to be lifted: no browser tells. */
const PINCH_OVER = 200;

/** All of it is the page's half (platform.mjs says what that is). */
export default function inputHost() {
  // (A page has only the modules that its program calls: so each window asks for this one.)
  const imports = {
    input_open: () => {},
  };
  return imports;
}

/** Gives `page.listen`, for one window after another. */
inputHost.page = (page) => {
  page.listen = (say, mac, signal) => listen(page, say, mac, signal);
};

/** `say(event)`: an event happened. `signal`: ends it all. */
function listen(page, say, mac, signal) {
  const { canvas } = page;
  // In a program in which nothing is ever typed there is no typing.mjs, and no field: what the program means has the page's focus, or else the canvas.
  const take = () => (page.meant ?? canvas).focus({ preventScroll: true });
  page.typing ??= { on: false, field: null, open() {}, pressed: take, take };
  page.mine ??= (e) => e === canvas || (e !== null && page.heard?.contains(e) === true);
  const { typing } = page;
  const on = (target, name, fn) => target.addEventListener(name, fn, { signal, passive: false });
  const down = new Map(); // keys: the browser's code, and ours
  const pressed = new Map(); // buttons: the browser's number, and how it was told
  const fingers = []; // by our number: the browser's, and where it is
  const prints = new Map(); // by code: what it types alone and with Shift, as far as it was seen
  typing.open(say);
  // (hold.mjs and pads.mjs: not there in a program that never holds the pointer, or asks for no gamepads)
  page.hold?.open(say, signal);
  page.pads?.open(say, signal);
  const { field } = typing;
  /** Where the page's focus may be while the program has the keyboard. */
  const all = [canvas, field, page.heard].filter(Boolean);
  let [at, focused, pinching] = [{ x: 0, y: 0 }, false, 0];

  const modsOf = (e) => (e.shiftKey ? 1 : 0) | (e.ctrlKey ? 2 : 0) | (e.altKey ? 4 : 0) | (e.metaKey ? 8 : 0) |
    (e.getModifierState("CapsLock") ? 16 : 0) | (e.getModifierState("NumLock") ? 32 : 0);
  const place = (e) => (at = { x: e.offsetX, y: e.offsetY });
  const when = (e) => e.timeStamp / 1000;

  // The mouse, and a pen, which is one. (`mousedown` and not `pointerdown`: only it comes for each button, and counts clicks.)
  const letGo = (button, e) => {
    const told = pressed.get(button);
    if (told === undefined) return;
    pressed.delete(button);
    say({ kind: BUTTON, a: told.a, b: 0, c: e ? modsOf(e) : 0, d: told.d, ...at, z: e ? when(e) : performance.now() / 1000 });
  };
  on(canvas, "mousedown", (e) => {
    if (e.button < 3) e.preventDefault();
    typing.pressed(false);
    const a = mac && e.button === 0 && e.ctrlKey ? 1 : BUTTONS[e.button] ?? 0;
    pressed.set(e.button, { a, d: e.detail });
    say({ kind: BUTTON, a, b: 1, c: modsOf(e), d: e.detail, ...place(e), z: when(e) });
  });
  on(canvas, "mouseup", (e) => {
    place(e);
    letGo(e.button, e);
  });
  // (Once the pointer was held nothing catches it for the canvas any more: what goes down here may go up over anything in the page.)
  addEventListener("mouseup", (e) => {
    if (e.target === canvas || !pressed.has(e.button)) return;
    const { left, top } = canvas.getBoundingClientRect();
    at = { x: e.clientX - left, y: e.clientY - top };
    letGo(e.button, e);
  }, { signal, capture: true });
  on(canvas, "contextmenu", (e) => page.linkMenu || e.preventDefault()); // (velvet/native/router's way.mjs: that of a link is the browser's)

  // A finger has the lowest number that is free, until it is lifted.
  const touch = (e, b) => {
    let n = fingers.findIndex((f) => f?.id === e.pointerId);
    if (b === BEGIN) {
      n = fingers.findIndex((f) => !f);
      if (n < 0) n = fingers.length;
    }
    if (n < 0) return;
    const f = (fingers[n] = { id: e.pointerId, x: e.offsetX, y: e.offsetY, w: e.width > 1 ? e.width : 0 });
    if (b === END || b === CANCEL) fingers[n] = null;
    say({ kind: TOUCH, a: n, b, c: modsOf(e), x: f.x, y: f.y, w: f.w, z: when(e) });
  };
  on(canvas, "pointerdown", (e) => {
    if (!document.pointerLockElement) canvas.setPointerCapture(e.pointerId); // (one that is held can't be caught, and the browser would throw)
    if (e.pointerType !== "touch") return;
    e.preventDefault(); // else the browser makes a mouse of it
    if (document.activeElement !== field) canvas.focus({ preventScroll: true });
    touch(e, BEGIN);
  });
  on(canvas, "pointermove", (e) => {
    if (e.pointerType === "touch") return touch(e, MOVED);
    place(e);
    // A release that went elsewhere. (None does while the pointer is held, and WebKitGTK says "no button" of each of its movements then.)
    if (e.buttons === 0 && !document.pointerLockElement) for (const b of [...pressed.keys()]) letGo(b, e);
    if (e.button >= 0) return; // no movement: another button went down or up, which `mousedown` tells
    if (page.hold?.moved(e, modsOf(e))) return;
    say({ kind: MOVE, c: modsOf(e), ...at, z: when(e) });
  });
  on(canvas, "pointerup", (e) => e.pointerType === "touch" && touch(e, END));
  // (After `pointerup`, which the program knows by then: only here does a phone show its keyboard.)
  on(canvas, "touchend", (e) => {
    // Some versions of Safari on a phone and a tablet make a mouse's press of a tap, though its `pointerdown` was refused
    // (https://bugs.webkit.org/show_bug.cgi?id=313688): each tap would count twice. A pencil is a touch there too, and is heard by its mouse alone.
    if (e.cancelable && [...e.changedTouches].every((t) => t.touchType !== "stylus")) e.preventDefault();
    if (e.touches.length === 0) typing.pressed(true);
  });
  on(canvas, "pointercancel", (e) => {
    if (e.pointerType === "touch") return touch(e, CANCEL);
    for (const b of [...pressed.keys()]) letGo(b, e);
  });
  on(canvas, "pointerleave", (e) => e.pointerType !== "touch" && say({ kind: LEAVE }));

  const pinch = (e, by) => {
    const event = { kind: PINCH, c: modsOf(e) & ~2, at_x: e.offsetX, at_y: e.offsetY, z: when(e) };
    say({ ...event, b: pinching === 0 ? 2 : 3, x: by });
    clearTimeout(pinching);
    pinching = setTimeout(() => {
      pinching = 0;
      if (!signal.aborted) say({ ...event, b: 4, x: 0, z: performance.now() / 1000 });
    }, PINCH_OVER);
  };
  on(canvas, "wheel", (e) => {
    e.preventDefault();
    // Two fingers on a trackpad come as a wheel with a Control that nobody holds.
    if (e.ctrlKey && !down.has("ControlLeft") && !down.has("ControlRight")) return pinch(e, Math.exp(-e.deltaY / 100) - 1);
    const unit = e.deltaMode === 1 ? 16 : e.deltaMode === 2 ? canvas.clientHeight : 1;
    // A trackpad gives points, and its old measure (`wheelDelta`) is just three times that; a wheel's comes in steps of 120.
    const fine = e.deltaMode === 0 && Math.abs(e.wheelDeltaY + 3 * e.deltaY) < 1 && Math.abs(e.wheelDeltaX + 3 * e.deltaX) < 1;
    // (-0 would be told as such.)
    say({ kind: SCROLL, a: fine ? 1 : 0, c: modsOf(e), x: 0 - e.deltaX * unit, y: 0 - e.deltaY * unit, at_x: e.offsetX, at_y: e.offsetY,
      z: when(e) });
  });

  /** What the key types by itself and with Shift, as code points; 0: not seen yet. */
  const learn = (e, letter) => {
    const p = prints.get(e.code) ?? [0, 0];
    if (letter && e.key !== " ") {
      const [small, large] = [e.key.toLowerCase(), e.key.toUpperCase()];
      if (small !== large && [...large].length === 1) [p[0], p[1]] = [small.codePointAt(0), large.codePointAt(0)];
      else p[e.shiftKey ? 1 : 0] = e.key.codePointAt(0);
      prints.set(e.code, p);
    }
    return p;
  };
  const keyUp = (code, c) => {
    const a = down.get(code);
    if (a === undefined) return;
    down.delete(code);
    say({ kind: KEY, a, b: 0, c, d: numberOf(code) });
  };
  const keyDown = (e) => {
    // An input method's own, as are all keys of a phone's keyboard: they have no place. What they do is told by typing.mjs.
    // (A reader may send a key to what it is at.)
    if (page.heard?.contains(e.target) && e.target !== page.meant) page.wants(e.target);
    const takes = typing.on && e.target === field;
    if (takes && (e.isComposing || e.keyCode === 229 || e.key === "Dead" || e.key === "Process" || e.key === "Unidentified" || !e.code || e.code === "Unidentified")) return;
    if (e.key === "Tab" && !e.ctrlKey && !e.altKey && !e.metaKey) return tab(e);
    const letter = [...e.key].length === 1;
    const byAltGr = letter && e.getModifierState("AltGraph");
    const mods = byAltGr ? modsOf(e) & ~6 : modsOf(e);
    const shortcut = (mods & (mac ? 10 : 14)) !== 0;
    // (A letter goes on into the field, and comes from there.)
    const types = takes && letter && !shortcut;
    if (!types && !isBrowsers(e.code, mods)) e.preventDefault();
    const a = keyOf(e.code);
    down.set(e.code, a);
    const plain = letter && !byAltGr && !(mac && e.altKey);
    const [x, y] = byAltGr ? [e.key.codePointAt(0), e.key.codePointAt(0)] : learn(e, plain);
    const means = typing.on && !types ? editOf(e.key, mods, mac) : 0;
    say({ kind: KEY, a, b: e.repeat ? 2 : 1, c: mods, d: numberOf(e.code), x, y });
    if (means) say({ kind: EDIT, a: means });
    if (letter && !shortcut && !typing.on) say({ kind: TEXT, a: e.key.codePointAt(0) });
  };
  // Tab is the program's until it says that there is nothing further on: then it goes out of the app. To come in there are two stops that nobody sees, one
  // before the app and one behind it, as long as the focus is elsewhere: so it is known from where it came, also from the browser's own bar.
  const stops = ["before", "after"].map((where, i) => {
    const stop = document.createElement("div");
    stop.style.cssText = "position: absolute; width: 1px; height: 1px; outline: 0; overflow: hidden;";
    (i === 0 ? page.around ?? canvas : field ?? page.around ?? canvas)[where](stop);
    on(stop, "focus", () => {
      from = i + 1;
      canvas.focus({ preventScroll: true });
    });
    signal.addEventListener("abort", () => stop.remove());
    return stop;
  });
  const open = (on) => stops.forEach((stop) => (stop.tabIndex = on ? 0 : -1));
  /** `from`: 1, the focus came from before the app, 2: from behind it, 0: neither. `leaving`: while the program hears of a Tab, and what it said. */
  let [from, leaving] = [0, null];
  canvas.tabIndex = -1;
  open(true);
  const tab = (e) => {
    const a = keyOf("Tab");
    down.set(e.code, a);
    leaving = { out: false };
    const mods = modsOf(e);
    say({ kind: KEY, a, b: e.repeat ? 2 : 1, c: mods, d: numberOf(e.code), x: 0, y: 0 });
    if (typing.on && !leaving.out) say({ kind: EDIT, a: editOf("Tab", mods, mac) });
    if (!leaving.out) e.preventDefault(); // else the browser goes on from here
    leaving = null;
  };
  const tabOut = (back) => {
    if (leaving) return void (leaving.out = true);
    // Said later, by a program in a worker: the key is over. A script can go on to what is on the page; to the browser's bar only the next Tab goes.
    const every = [...document.querySelectorAll("a[href], button, input, select, textarea, iframe, summary, [tabindex], [contenteditable]")]
      .filter((one) => one === canvas || (one.tabIndex >= 0 && !one.disabled && one.getClientRects().length > 0));
    const next = every[every.indexOf(canvas) + (back ? -1 : 1)];
    if (next) return next.focus();
    document.activeElement.blur();
    open(false);
    const again = () => setTimeout(() => open(!focused));
    for (const name of ["keydown", "pointerdown"]) document.addEventListener(name, again, { signal, once: true });
  };
  for (const at of all) on(at, "keydown", keyDown);
  for (const at of all) on(at, "keyup", (e) => {
    keyUp(e.code, modsOf(e));
    // A Mac's browsers tell no release of what went up while Command was held.
    if (e.code.startsWith("Meta")) for (const code of [...down.keys()]) if (keyOf(code) < 340) keyUp(code, modsOf(e));
  });

  const cancel = () => fingers.forEach((f, a) => {
    if (!f) return;
    fingers[a] = null;
    say({ kind: TOUCH, a, b: CANCEL, x: f.x, y: f.y, z: performance.now() / 1000 });
  });
  const focus = (has) => {
    if (has === focused) return;
    focused = has;
    page.has = has;
    if (!has) [page.hold, page.pads].forEach((one) => one?.end());
    if (!has) for (const b of [...pressed.keys()]) letGo(b);
    if (!has) for (const code of [...down.keys()]) keyUp(code, 0);
    open(!has);
    say({ kind: FOCUS, a: has ? 1 : 0, b: has ? from : 0 });
    if (has) page.pads?.begin();
    from = 0;
  };
  for (const at of all) {
    on(at, "focusin", () => {
      focus(true);
      if (at === canvas && (typing.on || page.meant)) typing.take();
    });
    // (From one to the other it stays the program's.)
    on(at, "focusout", (e) => page.moving || page.mine(e.relatedTarget) || focus(false));
  }
  on(document, "visibilitychange", () => document.hidden && cancel());
  // (It may have the focus already.)
  return { tabOut, focused: () => focus(page.mine(document.activeElement) && document.hasFocus()) };
}

// What a key is called (velvet/platform's `Key`, GLFW's numbers), what it means to whoever edits text (vui.h's VUI_EDIT_…; as
// native/common/edit.c has it, and on a Mac as AppKit does), and which keys stay the browser's.

const PLACES = { Space: 32, Quote: 39, Comma: 44, Minus: 45, Period: 46, Slash: 47, Semicolon: 59, Equal: 61, BracketLeft: 91,
  Backslash: 92, BracketRight: 93, Backquote: 96, Escape: 256, Enter: 257, NumpadEnter: 257, Tab: 258, Backspace: 259, Insert: 260,
  Delete: 261, ArrowRight: 262, ArrowLeft: 263, ArrowDown: 264, ArrowUp: 265, PageUp: 266, PageDown: 267, Home: 268, End: 269,
  NumpadDecimal: 330, NumpadDivide: 331, NumpadMultiply: 332, NumpadSubtract: 333, NumpadAdd: 334, ShiftLeft: 340, ControlLeft: 341,
  AltLeft: 342, MetaLeft: 343, ShiftRight: 344, ControlRight: 345, AltRight: 346, MetaRight: 347 };

/** `code`: the browser's name for its place. -1: one that `Key` hasn't. */
function keyOf(code) {
  if (/^Key[A-Z]$/.test(code)) return code.charCodeAt(3);
  if (/^Digit\d$/.test(code)) return code.charCodeAt(5);
  if (/^F([1-9]|1[0-2])$/.test(code)) return 289 + Number(code.slice(1));
  if (/^Numpad\d$/.test(code)) return 320 + Number(code.slice(6));
  return PLACES[code] ?? -1;
}

const seen = [];
/** A number for the key itself, also for one that `Key` hasn't: by it a release finds its press (src/inbox.velt). From 1. */
function numberOf(code) {
  if (!seen.includes(code)) seen.push(code);
  return seen.indexOf(code) + 1;
}

const [SHIFT, CONTROL, ALT, SUPER] = [1, 2, 4, 8];
const SELECT = 32;
// Each: the key as the browser says it, what is held with it, what it means.
const BOTH = [["ArrowLeft", 0, 1], ["ArrowRight", 0, 2], ["ArrowUp", 0, 3], ["ArrowDown", 0, 4], ["PageUp", 0, 11], ["PageDown", 0, 12],
  ["Backspace", 0, 64], ["Backspace", SHIFT, 64], ["Delete", 0, 65], ["Enter", 0, 80], ["Enter", SHIFT, 80], ["Tab", 0, 81],
  ["Tab", SHIFT, 82], ["Escape", 0, 83]];
const letters = (held) => [["a", held, 101], ["c", held, 96], ["x", held, 97], ["v", held, 98], ["z", held, 99], ["z", held | SHIFT, 100]];
const OTHERS = [...BOTH, ...letters(CONTROL), ["y", CONTROL, 100], ["ArrowLeft", CONTROL, 5], ["ArrowRight", CONTROL, 6],
  ["ArrowUp", CONTROL, 9], ["ArrowDown", CONTROL, 10], ["Home", 0, 7], ["Home", CONTROL, 13], ["End", 0, 8], ["End", CONTROL, 14],
  ["Backspace", CONTROL, 66], ["Backspace", CONTROL | SHIFT, 68], ["Delete", SHIFT, 97], ["Delete", CONTROL, 67],
  ["Delete", CONTROL | SHIFT, 69], ["Insert", CONTROL, 96], ["Insert", SHIFT, 98]];
const MACS = [...BOTH, ...letters(SUPER), ["ArrowLeft", ALT, 5], ["ArrowRight", ALT, 6], ["ArrowLeft", SUPER, 7], ["ArrowRight", SUPER, 8],
  ["ArrowUp", ALT, 9], ["ArrowDown", ALT, 10], ["ArrowUp", SUPER, 13], ["ArrowDown", SUPER, 14], ["Home", 0, 13], ["End", 0, 14],
  ["Backspace", ALT, 66], ["Backspace", SUPER, 68], ["Delete", SHIFT, 65], ["Delete", ALT, 67]];

/** What `key` (the browser's, as printed in the user's layout) means with those `mods` held; 0: nothing. */
function editOf(key, mods, mac) {
  const name = key.length === 1 ? key.toLowerCase() : key;
  const held = mods & (SHIFT | CONTROL | ALT | SUPER);
  for (const [k, with_, means] of mac ? MACS : OTHERS) {
    if (k !== name) continue;
    if (with_ === held) return means;
    if (means < SELECT && (with_ | SHIFT) === held) return means + SELECT;
  }
  return 0;
}

const WINDOWS = new Set(["KeyT", "KeyN", "KeyW", "KeyR", "KeyL", "KeyQ", "Tab", "Minus", "Equal", "NumpadAdd", "NumpadSubtract"]);
/** Its own help, reload, full screen and tools; its tabs, address and zoom; and copy, cut and paste, or no `paste` would come. */
function isBrowsers(code, mods) {
  if (["F1", "F5", "F11", "F12"].includes(code)) return true;
  if (code === "Insert") return (mods & (SHIFT | CONTROL)) !== 0;
  return (mods & (CONTROL | SUPER)) !== 0 && (WINDOWS.has(code) || /^(Digit|Key[CXV]$)/.test(code));
}
