// platform, in a browser: what the user does with mouse, wheel, fingers and keys on the canvas, as the events of native/vui.h (the same
// promises: what was pressed is let go, a finger that began ends, focus is told last).
import { editOf, isBrowsers, keyOf, numberOf } from "./keys.mjs";

const [KEY, TEXT, MOVE, BUTTON, SCROLL, FOCUS, LEAVE, COMMIT, EDIT, PINCH, TOUCH] = [1, 2, 3, 4, 5, 7, 10, 12, 23, 25, 28];
const [BEGIN, MOVED, END, CANCEL] = [1, 2, 3, 4];
/** Button of ours by the browser's: left, middle, right, back, forward. */
const BUTTONS = [0, 2, 1, 3, 4];
/** After so many ms without a step two fingers on a trackpad are said to be lifted: no browser tells. */
const PINCH_OVER = 200;

/** `say(event)`: an event happened. `typing()`: the program takes text. `signal`: ends it all. */
export function listen(canvas, say, typing, mac, signal) {
  const on = (target, name, fn) => target.addEventListener(name, fn, { signal, passive: false });
  const down = new Map(); // keys: the browser's code, and ours
  const pressed = new Map(); // buttons: the browser's number, and how it was told
  const fingers = []; // by our number: the browser's, and where it is
  const prints = new Map(); // by code: what it types alone and with Shift, as far as it was seen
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
    canvas.focus({ preventScroll: true });
    const a = mac && e.button === 0 && e.ctrlKey ? 1 : BUTTONS[e.button] ?? 0;
    pressed.set(e.button, { a, d: e.detail });
    say({ kind: BUTTON, a, b: 1, c: modsOf(e), d: e.detail, ...place(e), z: when(e) });
  });
  on(canvas, "mouseup", (e) => {
    place(e);
    letGo(e.button, e);
  });
  on(canvas, "contextmenu", (e) => e.preventDefault());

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
    canvas.setPointerCapture(e.pointerId);
    if (e.pointerType !== "touch") return;
    e.preventDefault(); // else the browser makes a mouse of it
    canvas.focus({ preventScroll: true });
    touch(e, BEGIN);
  });
  on(canvas, "pointermove", (e) => {
    if (e.pointerType === "touch") return touch(e, MOVED);
    place(e);
    if (e.buttons === 0) for (const b of [...pressed.keys()]) letGo(b, e); // a release that went elsewhere
    if (e.button >= 0) return; // no movement: another button went down or up, which `mousedown` tells
    say({ kind: MOVE, c: modsOf(e), ...at, z: when(e) });
  });
  on(canvas, "pointerup", (e) => e.pointerType === "touch" && touch(e, END));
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
  on(canvas, "keydown", (e) => {
    if (e.isComposing) return;
    const letter = [...e.key].length === 1;
    const byAltGr = letter && e.getModifierState("AltGraph");
    const mods = byAltGr ? modsOf(e) & ~6 : modsOf(e);
    if (!isBrowsers(e.code, mods)) e.preventDefault();
    const a = keyOf(e.code);
    down.set(e.code, a);
    const plain = letter && !byAltGr && !(mac && e.altKey);
    const [x, y] = byAltGr ? [e.key.codePointAt(0), e.key.codePointAt(0)] : learn(e, plain);
    say({ kind: KEY, a, b: e.repeat ? 2 : 1, c: mods, d: numberOf(e.code), x, y });
    const shortcut = (mods & (mac ? 10 : 14)) !== 0;
    const means = typing() && !(letter && !shortcut) ? editOf(e.key, mods, mac) : 0;
    if (means) say({ kind: EDIT, a: means });
    if (!letter || shortcut) return;
    if (typing()) say({ kind: COMMIT, c: -1, d: -1, text: e.key });
    else say({ kind: TEXT, a: e.key.codePointAt(0) });
  });
  on(canvas, "keyup", (e) => {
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
    if (!has) for (const code of [...down.keys()]) keyUp(code, 0);
    say({ kind: FOCUS, a: has ? 1 : 0 });
  };
  on(canvas, "focus", () => focus(true));
  on(canvas, "blur", () => focus(false));
  on(document, "visibilitychange", () => document.hidden && cancel());
  // (It may have the focus already.)
  return { focused: () => focus(document.activeElement === canvas && document.hasFocus()) };
}
