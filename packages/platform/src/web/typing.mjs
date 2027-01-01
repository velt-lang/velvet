// platform, in a browser: typing with an input method and with the keyboard of a phone (vui.h's `vui_window_set_text_input`). Both talk only to a field
// of the page. So there is one, which nobody sees, where the program's caret is, and in it stands the program's text around the caret:
// a keyboard reads there what it corrects.
//
// What the user does to that field is told as events, and the program's answer is what stands in the field next. An answer may come late, when the
// user has typed on: so what is typed has numbers, and each answer goes with the last one that the program had taken. An older one doesn't touch the
// field, or a letter would be gone from it that the program is about to get.
//
// A phone shows its keyboard only for a field that gets the focus while a finger is lifted, before the program could say whether there is
// anything to type. So after each tap the field has the focus, and `inputmode` says whether there is a keyboard.

const [COMPOSE, COMMIT, EDIT] = [11, 12, 23];
/** Of vui.h's VUI_EDIT_…: delete back, a new line, undo and redo. */
const [BACK, NEWLINE, UNDO, REDO] = [64, 80, 99, 100];
const MEANS = { insertLineBreak: NEWLINE, insertParagraph: NEWLINE, historyUndo: UNDO, historyRedo: REDO };
/** Done by the program, by its keys and the clipboard's events; or there is nothing of the kind. */
const NOT_OURS = /^(insertFromPaste|insertFromDrop|insertFromYank|deleteByCut|deleteByDrag|format)/;
/** So long may the program take to say what it made of a text, once it has taken it (ms); after it the field has again what it said last. */
const ANSWER = 500;
/** A sentence's first letter, corrections: only where the program tells its text. A password has none. */
const HELPS = { autocapitalize: ["off", "sentences"], autocorrect: ["off", "on"], spellcheck: ["false", "true"] };

export default function typingHost(host, page) {
  let taken = 0;
  host.typed = (n) => {
    taken = n;
    page.tell("taken", n);
  };
  const imports = {
    typing_set: (...given) => page.tell("set", taken, ...given),
  };
  return imports;
}

/** The page's half (platform.mjs says what that is): gives `page.typing`. */
typingHost.page = (page, program) => {
  const { canvas } = page;
  const field = document.createElement("textarea");
  field.tabIndex = -1;
  field.setAttribute("aria-label", canvas.getAttribute("aria-label") ?? "");
  field.autocomplete = "off";
  // (With letters under 16 px a phone zooms in on it.)
  field.style.cssText = "position: absolute; left: 0; top: 0; width: 1px; height: 20px; margin: 0; padding: 0; border: 0; outline: 0; opacity: 0; " +
    "color: transparent; background: transparent; caret-color: transparent; resize: none; overflow: hidden; white-space: pre; font-size: 16px; pointer-events: none";
  (page.around ?? canvas).after(field);

  let [tell, typing, byFinger] = [() => {}, false, false];
  /** How often something was typed. */
  let sent = 0;
  const say = (event) => tell({ ...event, typed: ++sent });
  /**
   * What the program said last, and what stands in the field with what the user did since. `lead`: 1 when a line break stands before the text: a keyboard says
   * nothing of a deletion where there is nothing to delete, but in the program there may be something. `start`: where `value` begins in the program's text;
   * -1: it doesn't say.
   */
  let agreed = { value: "", from: 0, to: 0, start: -1, lead: 0 };
  let now = agreed;
  let answer = 0;
  /** While something is composed: the field without it. */
  let base = null;

  const write = (it) => {
    now = it;
    if (field.value !== it.value) field.value = it.value;
    if (field.selectionStart !== it.from || field.selectionEnd !== it.to) field.setSelectionRange(it.from, it.to);
  };
  /** What to replace, as the program counts; none when it is what is selected anyhow. */
  const places = (from, to, was) => (was.start < 0 || (from === was.from && to === was.to) ? { c: -1, d: -1 } : { c: was.start + from, d: was.start + to });

  /** Which part of `was` gave way, and to what: `from` to `to`, and `text`. The caret stands behind what is new. */
  const changed = (was) => {
    const [value, caret] = [field.value, field.selectionEnd];
    let after = 0;
    const most = Math.min(value.length - caret, was.value.length);
    while (after < most && value.at(-1 - after) === was.value.at(-1 - after)) after++;
    let from = 0;
    const end = Math.min(value.length, was.value.length) - after;
    while (from < end && value[from] === was.value[from]) from++;
    return { from, to: was.value.length - after, text: value.slice(from, value.length - after) };
  };

  /** Text came, or went. */
  const typed = () => {
    const was = now;
    const { from, to, text } = changed(was);
    if (from === to && text === "") return void (now = { ...now, from: field.selectionStart, to: field.selectionEnd });
    // (A line break that no `beforeinput` told.)
    const means = from < was.lead ? BACK : text === "\n" ? NEWLINE : 0;
    if (means) {
      write(was);
      return say({ kind: EDIT, a: means });
    }
    now = { ...was, value: field.value, from: field.selectionStart, to: field.selectionEnd };
    if (was.start < 0 && text === "") return say({ kind: EDIT, a: BACK });
    say({ kind: COMMIT, text, ...places(from, to, was) });
  };

  /** What is composed, all of it each time. What it takes of the text before it is gone from there at once. */
  const composes = () => {
    const { from, to } = changed(base);
    // (What stood before the caret and was selected goes with the first letter, as it does in the program.)
    const [first, last] = [Math.min(from, base.from), Math.max(to, base.to)];
    const whole = field.value.slice(first, field.value.length - (base.value.length - last));
    const { c, d } = places(first, last, base);
    const selected = [field.selectionStart - first, field.selectionEnd - first].map((at) => Math.min(Math.max(at, 0), whole.length));
    base = { ...base, value: base.value.slice(0, first) + base.value.slice(last), from: first, to: first };
    say({ kind: COMPOSE, a: selected[0], b: selected[1], c, d, x: -1, y: -1, text: whole });
  };
  const composed = () => {
    if (base === null) return;
    const { from, text } = changed(base);
    const first = Math.min(from, base.from);
    const whole = first === from ? text : field.value.slice(first, field.value.length - (base.value.length - base.to));
    now = { ...base, value: field.value, from: field.selectionStart, to: field.selectionEnd };
    base = null;
    say({ kind: COMPOSE, a: 0, b: 0, c: -1, d: -1, x: -1, y: -1, text: "" });
    if (whole !== "") say({ kind: COMMIT, c: -1, d: -1, text: whole });
  };

  field.addEventListener("beforeinput", (e) => {
    const means = MEANS[e.inputType];
    if (!typing || means || NOT_OURS.test(e.inputType)) e.preventDefault();
    if (typing && means) say({ kind: EDIT, a: means });
  });
  field.addEventListener("compositionstart", () => {
    if (typing) base = now;
  });
  // (Not `compositionupdate`: the field hasn't the text yet then.)
  field.addEventListener("input", () => {
    if (!typing) return;
    if (base === null) typed();
    else composes();
  });
  field.addEventListener("compositionend", composed);
  // The program copies, cuts and pastes; what stands here is only a part of its text.
  for (const name of ["copy", "cut", "paste"]) field.addEventListener(name, (e) => e.preventDefault());

  /** A screen reader finds the field only while there is something to type. */
  const types = (on) => {
    typing = on;
    field.ariaHidden = on ? null : "true";
  };
  types(false);

  /** Who has the focus: the field while there is something to type, and on a phone always; else what the program means, or the canvas. */
  const take = () => {
    field.inputMode = typing ? "text" : "none";
    (typing || byFinger ? field : page.meant ?? canvas).focus({ preventScroll: true });
  };
  /** Whether `e` is one of those that stand for the app. */
  page.mine = (e) => e === canvas || e === field || (e !== null && page.heard?.contains(e) === true);
  const has = () => page.mine(document.activeElement);

  page.typing = {
    field,
    /** `say(event)`: for one window after another. */
    open(say) {
      [tell, byFinger, base] = [say, false, null];
      types(false);
    },
    get on() {
      return typing;
    },
    take,
    /** A finger was lifted, or (not) a mouse pressed: the page's focus is here from now on. */
    pressed(finger) {
      byFinger = finger;
      // The keyboard may be gone with the field still in focus: then only a new focus brings it back.
      if (finger && typing && document.activeElement === field && innerHeight - (visualViewport?.height ?? innerHeight) < 100) canvas.focus({ preventScroll: true });
      take();
    },
  };

  program.told = {
    /** The program has all up to the n-th, and says what it made of it, or nothing. */
    taken(n) {
      clearTimeout(answer);
      if (n === sent) answer = setTimeout(() => base === null && write(agreed), ANSWER);
    },
    /** `n`: the last that it knew of. */
    set(n, on, x, y, width, height, text, start, from, to) {
      const was = typing;
      types(on !== 0);
      if (!typing) {
        clearTimeout(answer);
        base = null; // what was composed is forgotten: its end is told to nobody
        [now, agreed] = [agreed, { value: "", from: 0, to: 0, start: -1, lead: 0 }];
        write(agreed);
        if (was && has()) take();
        return;
      }
      const lead = start === 0 ? 0 : 1;
      const tells = start >= 0 ? 1 : 0;
      agreed = { value: (lead ? "\n" : "") + text, from: from - Math.max(start, 0) + lead, to: to - Math.max(start, 0) + lead, start: tells ? start - lead : -1, lead };
      for (const [name, values] of Object.entries(HELPS)) if (field.getAttribute(name) !== values[tells]) field.setAttribute(name, values[tells]);
      const style = { left: `${canvas.offsetLeft + x}px`, top: `${canvas.offsetTop + y}px`, height: `${Math.max(height, 1)}px`, lineHeight: `${Math.max(height, 1)}px` };
      for (const [name, value] of Object.entries(style)) if (field.style[name] !== value) field.style[name] = value;
      // (What was typed into a window before this one nobody takes any more.)
      if (!was) sent = n;
      if (base === null && n === sent) {
        clearTimeout(answer);
        write(agreed);
      }
      if (!was && has()) take();
    },
  };
};
