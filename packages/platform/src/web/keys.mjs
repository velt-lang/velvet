// platform, in a browser: what a key is called (velvet-platform's `Key`, GLFW's numbers), what it means to whoever edits text (vui.h's
// VUI_EDIT_…; as native/common/edit.c has it, and on a Mac as AppKit does), and which keys stay the browser's.

const PLACES = { Space: 32, Quote: 39, Comma: 44, Minus: 45, Period: 46, Slash: 47, Semicolon: 59, Equal: 61, BracketLeft: 91,
  Backslash: 92, BracketRight: 93, Backquote: 96, Escape: 256, Enter: 257, NumpadEnter: 257, Tab: 258, Backspace: 259, Insert: 260,
  Delete: 261, ArrowRight: 262, ArrowLeft: 263, ArrowDown: 264, ArrowUp: 265, PageUp: 266, PageDown: 267, Home: 268, End: 269,
  NumpadDecimal: 330, NumpadDivide: 331, NumpadMultiply: 332, NumpadSubtract: 333, NumpadAdd: 334, ShiftLeft: 340, ControlLeft: 341,
  AltLeft: 342, MetaLeft: 343, ShiftRight: 344, ControlRight: 345, AltRight: 346, MetaRight: 347 };

/** `code`: the browser's name for its place. -1: one that `Key` hasn't. */
export function keyOf(code) {
  if (/^Key[A-Z]$/.test(code)) return code.charCodeAt(3);
  if (/^Digit\d$/.test(code)) return code.charCodeAt(5);
  if (/^F([1-9]|1[0-2])$/.test(code)) return 289 + Number(code.slice(1));
  if (/^Numpad\d$/.test(code)) return 320 + Number(code.slice(6));
  return PLACES[code] ?? -1;
}

const seen = [];
/** A number for the key itself, also for one that `Key` hasn't: by it a release finds its press (src/inbox.velt). From 1. */
export function numberOf(code) {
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
export function editOf(key, mods, mac) {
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
export function isBrowsers(code, mods) {
  if (["F1", "F5", "F11", "F12"].includes(code)) return true;
  if (code === "Insert") return (mods & (SHIFT | CONTROL)) !== 0;
  return (mods & (CONTROL | SUPER)) !== 0 && (WINDOWS.has(code) || /^(Digit|Key[CXV]$)/.test(code));
}
