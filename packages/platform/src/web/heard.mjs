// platform, in a browser: what a screen reader hears of the window (vui.h's `vui_window_heard`). A canvas says nothing to one. So beside it stands the
// program's tree once more, as elements that nobody sees, each where its thing is drawn, with the web's own words for what it is: velvet/a11y's are
// the same. A reader finds them, and what it presses there is told to the program.
//
// No browser tells whether there is a reader. So the program is asked for its tree always, once the browser has nothing else to do after the window
// opened; the first picture doesn't wait for it.

const [HEARD, ASK] = [31, 32];
/** Most have no reader, and pay for one: while things go on changing the program tells of them only so often (seconds). */
const EVERY = 0.2;
/** What may be asked for (VUI_ASK_...). */
const [PRESS, FOCUS, STEP, SET_NUMBER, OPEN, CLOSE, SHOW, MENU] = [1, 2, 4, 8, 64, 128, 256, 1024];
/** velvet/a11y's format (packages/a11y/src/bytes.velt), and its roles in their order (role.velt). */
const VERSION = 4;
const ROLES = ("alert alertdialog application article button cell checkbox columnheader combobox dialog document form grid gridcell group heading img " +
  "link list listbox listitem log main menu menubar menuitem menuitemcheckbox menuitemradio meter navigation none option paragraph progressbar radio " +
  "radiogroup region row rowgroup rowheader scrollbar search searchbox separator slider spinbutton status switch tab table tablist tabpanel text " +
  "textbox timer toolbar tooltip tree treegrid treeitem window").split(" ");
const [LIVES, POPUPS] = [["off", "polite", "assertive"], ["", "menu", "listbox", "dialog", "tree", "grid"]];
const [SORTS, TURNS] = [["", "ascending", "descending"], ["", "horizontal", "vertical"]];
/** The web has no word for these: a text is one by itself, and the window is the page. */
const NO_ROLE = new Set(["text", "window"]);

/** The program's half (platform.mjs says what that is). */
export default function heardHost(_, page) {
  const imports = {
    heard_take: (bytes) => page.tell("take", bytes.slice()),
    heard_announce: (text, urgent) => page.tell("announce", text, urgent !== 0),
  };
  return imports;
}

/** The page's half: `page.hears(say, signal)` begins, for one window after another. */
heardHost.page = (page, program) => {
  const { canvas } = page;
  const box = (more) => {
    const e = document.createElement("div");
    e.style.cssText = `position: absolute; margin: 0; overflow: hidden; pointer-events: none; ${more}`;
    return e;
  };
  // (Seen through, and not hidden: what is hidden no reader finds.)
  const all = box("filter: opacity(0%); white-space: nowrap;");
  const spoken = ["polite", "assertive"].map((live) => {
    const e = box("filter: opacity(0%); width: 1px; height: 1px;");
    e.setAttribute("aria-live", live);
    return e;
  });
  (page.around ?? canvas).after(all, ...spoken);
  page.heard = all;

  /** Its element: one that can be set to a number is a slider of the browser's, as each reader knows how to move that. */
  const made = (it) => {
    if (!(it.can & (STEP | SET_NUMBER))) return box("");
    const e = document.createElement("input");
    e.style.cssText = box("").style.cssText;
    e.type = "range";
    return e;
  };

  let say = () => {};
  /** By their numbers: `e`, its element; `it`, what was told of it last; `says`, its attributes. */
  const nodes = new Map();
  let root = 0n;

  const show = (id, node) => {
    const says = saysOf(node.it, (ids) => ids.map(idOf).join(" "));
    for (const name of Object.keys(node.says ?? {})) if (says[name] === undefined) node.e.removeAttribute(name);
    for (const [name, value] of Object.entries(says)) if (value !== undefined && node.says?.[name] !== value) node.e.setAttribute(name, value);
    node.says = says;
    node.e.id = idOf(id);
    if (node.it.can & FOCUS || node.e === page.meant) node.e.tabIndex = -1;
    else node.e.removeAttribute("tabindex");
    if (node.e.type === "range") return range(node.e, node.it);
    // (What a combobox shows is what is in it, for the web.)
    const text = node.it.role === "combobox" ? node.it.valueText ?? "" : node.it.text;
    if (node.it.children.length === 0 && node.e.textContent !== text) node.e.textContent = text;
  };
  const place = ({ e, it }, x, y) => {
    const style = { left: `${it.x - x}px`, top: `${it.y - y}px`, width: `${it.width}px`, height: `${it.height}px` };
    for (const [name, value] of Object.entries(style)) if (e.style[name] !== value) e.style[name] = value;
  };
  /** Those in it, in their order and where they are. (One that isn't in it any more is told as gone, or is in another by now.) */
  const fill = ({ e, it }) => {
    if (it.children.length > 0 && e.firstChild?.nodeType === Node.TEXT_NODE) e.firstChild.remove(); // it had a text before
    it.children.forEach((id, i) => {
      const child = nodes.get(id);
      if (!child) return;
      if (e.childNodes[i] !== child.e) e.insertBefore(child.e, e.childNodes[i] ?? null);
      place(child, it.scrollX, it.scrollY);
      if (it.count !== undefined && child.it.index !== undefined) child.e.setAttribute("aria-setsize", it.count);
    });
  };

  /**
   * A reader hears where the program's focus is, as the page's own goes there with it; the keys pressed there are the program's as on the canvas. (With
   * `aria-activedescendant` it could stay on the canvas, but VoiceOver in Safari often says nothing then: https://bugs.webkit.org/show_bug.cgi?id=269026.)
   * In a field for text it is on the page's field for typing, which then has that one's name.
   */
  const focus = (id) => {
    const node = nodes.get(id);
    const types = ["textbox", "searchbox", "combobox"].includes(node?.it.role);
    // (In a list the one in question.)
    page.meant = node && !types ? (nodes.get(node.it.active) ?? node).e : null;
    if (page.meant) page.meant.tabIndex = -1;
    // (WebKit scrolls to a slider that gets the focus before it was laid out, though it is told not to: it would be taken for a reader's wish.)
    if (page.has && page.meant && page.meant !== document.activeElement) void page.meant.offsetWidth;
    if (page.has) page.typing.take();
    const { field } = page.typing ?? {};
    if (!field) return;
    const plain = { "aria-label": canvas.getAttribute("aria-label") ?? undefined };
    for (const name of NAMED) {
      const value = (types ? node.says : plain)[name];
      if (value === undefined) field.removeAttribute(name);
      else if (field.getAttribute(name) !== value) field.setAttribute(name, value);
    }
  };

  const clear = () => {
    nodes.clear();
    focus(0n);
    all.replaceChildren();
    for (const e of spoken) e.textContent = "";
  };
  program.told = {
    take(bytes) {
      const update = read(bytes);
      if (update === null) return void console.error("velvet: what screen readers are to hear is of another version of velvet/a11y");
      for (const [id, it] of update.nodes) {
        const old = nodes.get(id);
        const e = made(it);
        const same = old?.e.localName === e.localName;
        if (old && !same) old.e.remove();
        nodes.set(id, same ? { ...old, it } : { e, it });
      }
      // (What has the focus may go now, or move in the tree, which takes the focus from it: that is no matter of the program's.)
      page.moving = true;
      for (const id of update.gone) {
        nodes.get(id)?.e.remove();
        nodes.delete(id);
      }
      for (const [id] of update.nodes) if (nodes.has(id)) show(id, nodes.get(id));
      for (const [id] of update.nodes) if (nodes.has(id)) fill(nodes.get(id));
      root = update.root;
      const top = nodes.get(root);
      if (top && all.firstChild !== top.e) all.replaceChildren(top.e);
      if (top) place(top, 0, 0);
      page.moving = false;
      focus(update.focus);
      const rect = { left: `${canvas.offsetLeft}px`, top: `${canvas.offsetTop}px`, width: `${canvas.clientWidth}px`, height: `${canvas.clientHeight}px` };
      Object.assign(all.style, rect);
    },
    announce(text, urgent) {
      const e = spoken[urgent ? 1 : 0];
      // (The same once more is no change, and wouldn't be said.)
      e.textContent = e.textContent === text ? `${text}\u00a0` : text;
    },
  };

  // What a reader does with the elements is asked of the program. (One that touches the screen there instead touches the canvas.)
  /** The number of what `e` stands for, if that can one of these and isn't disabled; of a text or a picture that can't: of what has it as its name. */
  const idAt = (e, can) => {
    for (; e && e !== all; e = e.parentNode) {
      const [id, node] = [...nodes].find(([, node]) => node.e === e) ?? [];
      if (id === undefined) continue;
      if (node.it.can & can) return isOff(node.it) ? undefined : id;
      if (!["text", "paragraph", "img"].includes(node.it.role)) return undefined;
    }
  };
  const ask = (id, a, more) => say({ kind: ASK, a, c: Number(BigInt.asIntN(32, id)), d: Number(id >> 32n), ...more });
  all.addEventListener("click", (event) => {
    const id = idAt(event.target, PRESS | OPEN | CLOSE);
    if (id === undefined) return;
    const { can } = nodes.get(id).it;
    ask(id, [PRESS, OPEN, CLOSE].find((one) => can & one));
  });
  all.addEventListener("contextmenu", (event) => {
    event.preventDefault();
    const id = idAt(event.target, MENU);
    if (id !== undefined) ask(id, MENU);
  });
  all.addEventListener("focusin", ({ target }) => {
    if (target !== page.meant) page.wants(target);
  });
  /** A reader is at `e`, and the program's focus elsewhere: it is to go there. */
  page.wants = (e) => {
    const id = idAt(e, FOCUS);
    if (id !== undefined) ask(id, FOCUS);
  };
  all.addEventListener("input", ({ target }) => {
    const id = idAt(target, SET_NUMBER | STEP);
    if (id === undefined) return;
    const { it } = nodes.get(id);
    if (sets(it)) ask(id, SET_NUMBER, { x: Number(target.value) });
    else ask(id, STEP, { b: Number(target.value) > 1 ? 1 : -1 });
    range(target, it); // until the program says what it is now
  });
  // A reader brings what it comes to into view, by which the box around it scrolls here. That is the program's to do: it hears of the one that was meant.
  all.addEventListener("scroll", ({ target: e }) => {
    const [x, y] = [e.scrollLeft, e.scrollTop];
    if (x === 0 && y === 0) return;
    [e.scrollLeft, e.scrollTop] = [0, 0];
    const around = e.getBoundingClientRect();
    /** How far from where a browser puts one: at the edge that it came over, or in the middle. */
    const off = (one) => {
      const r = one.getBoundingClientRect();
      const [left, top] = [r.left - around.left - x, r.top - around.top - y];
      const way = (at, size, all, by) => (by === 0 ? 0 : Math.min(Math.abs(by > 0 ? at + size - all : at), Math.abs(at + size / 2 - all / 2)));
      return way(left, r.width, around.width, x) + way(top, r.height, around.height, y);
    };
    const within = [...nodes].filter(([, node]) => node.it.can & SHOW && node.e !== e && e.contains(node.e));
    const [id] = within.reduce((best, [id, node]) => (off(node.e) < best[1] ? [id, off(node.e)] : best), [undefined, Infinity]);
    if (id !== undefined) ask(id, SHOW);
  }, { capture: true });

  page.hears = (tell, signal) => {
    say = tell;
    const idle = globalThis.requestIdleCallback ?? ((f) => setTimeout(f, 200));
    // (After the next picture, with which the window's first size is told. Firefox has a moment to spare before it.)
    requestAnimationFrame(() => idle(() => signal.aborted || say({ kind: HEARD, a: 1, x: EVERY })));
    signal.addEventListener("abort", clear);
  };
};

const idOf = (id) => `velvet-${id}`;
const isOff = ({ states }) => ((states >> 7) & 1) === 1;

/** What the page's field for typing takes over from the field of the app. */
const NAMED = ["role", "aria-label", "aria-labelledby", "aria-description", "aria-describedby", "aria-placeholder", "aria-invalid", "aria-required",
  "aria-readonly", "aria-expanded", "aria-haspopup", "aria-activedescendant"];

/** It can be set to a number, and not only made more or less. */
const sets = (it) => (it.can & SET_NUMBER) !== 0 && it.min !== undefined && it.max !== undefined && it.value !== undefined;
/** The browser's slider as the program has it; where that only knows more and less it stands in the middle of three. */
function range(e, it) {
  const [min, max, step, value] = sets(it) ? [it.min, it.max, it.step ?? "any", it.value] : [0, 2, 1, 1];
  Object.assign(e, { min, max, step });
  e.value = value;
  if (!sets(it) && !it.valueText && it.value !== undefined) e.setAttribute("aria-valuetext", it.value);
  // (Else a browser says that it lies.)
  Object.assign(e.style, (it.states >> 22) & 2 ? { writingMode: "vertical-lr", direction: "rtl" } : { writingMode: "", direction: "" });
}

/** The attributes of a node; undefined: it has none of that name. */
function saysOf(it, named) {
  const yes = (bit) => ((it.states >> bit) & 1 ? "true" : undefined);
  const two = (bit) => [undefined, "false", "true", "mixed"][(it.states >> bit) & 3];
  const word = (words, bit) => words[(it.states >> bit) & (words.length > 4 ? 7 : 3)] || undefined;
  const some = (text) => text || undefined;
  const live = word(LIVES, 15);
  return {
    role: NO_ROLE.has(it.role) ? undefined : it.role,
    "aria-label": some(it.label),
    "aria-description": some(it.description),
    "aria-placeholder": some(it.placeholder),
    "aria-valuetext": some(it.valueText),
    "aria-valuenow": it.value,
    "aria-valuemin": it.min,
    "aria-valuemax": it.max,
    "aria-level": it.level,
    "aria-posinset": it.index === undefined ? undefined : it.index + 1,
    "aria-checked": two(0),
    "aria-expanded": two(2),
    "aria-selected": two(4),
    "aria-busy": yes(6),
    "aria-disabled": yes(7),
    "aria-invalid": yes(8),
    "aria-required": yes(9),
    "aria-readonly": yes(10),
    "aria-modal": yes(11),
    "aria-multiselectable": yes(12),
    "aria-multiline": yes(13),
    "aria-live": live === "off" ? undefined : live,
    "aria-haspopup": word(POPUPS, 17),
    "aria-sort": word(SORTS, 20),
    "aria-orientation": word(TURNS, 22),
    "aria-keyshortcuts": some(it.keys),
    "aria-activedescendant": it.active === undefined ? undefined : named([it.active]),
    "aria-labelledby": some(named(it.labelledBy)),
    "aria-describedby": some(named(it.describedBy)),
  };
}

/** An update as velvet/a11y writes it; null: of another version. */
function read(bytes) {
  const data = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  let at = 0;
  const u32 = () => data.getUint32((at += 4) - 4, true);
  const i32 = () => data.getInt32((at += 4) - 4, true);
  const f32 = () => data.getFloat32((at += 4) - 4, true);
  const f64 = () => data.getFloat64((at += 8) - 8, true);
  const id = () => data.getBigInt64((at += 8) - 8, true);
  const on = () => (at = (at + 7) & ~7);
  const text = () => {
    const size = u32();
    const words = new TextDecoder().decode(bytes.subarray(at, at + size));
    at += size + 1;
    on();
    return words;
  };
  const list = (item) => {
    const items = Array.from({ length: u32() }, (_, i) => (i === 0 ? (u32(), item()) : item()));
    on();
    return items;
  };
  const whole = () => {
    const v = i32();
    at += 4;
    return v;
  };
  if (u32() !== VERSION) return null;
  const [count, gone] = [u32(), u32()];
  at += 4; // its number: for what is put into a text
  const update = { nodes: [], gone: [], root: id(), focus: id() };
  for (let n = 0; n < count; n++) {
    const end = at + u32();
    const role = ROLES[u32()];
    const which = id();
    const [states, parts, can] = [u32(), u32(), i32()];
    at += 4;
    const it = { role, states, can, x: f32(), y: f32(), width: f32(), height: f32(), scrollX: 0, scrollY: 0, text: "", children: [], labelledBy: [], describedBy: [] };
    // The parts in the order of their bits.
    const part = (bit, take) => parts & (1 << bit) && take();
    part(0, () => ([it.scrollX, it.scrollY] = [f32(), f32(), f32(), f32()]));
    part(1, () => (it.label = text()));
    part(2, () => (it.description = text()));
    part(3, () => (it.placeholder = text()));
    part(4, () => (it.valueText = text()));
    part(5, () => (it.value = f64()));
    part(6, () => (it.min = f64()));
    part(7, () => (it.max = f64()));
    part(8, () => (it.step = f64()));
    part(9, () => (it.level = whole()));
    part(10, () => (it.count = whole()));
    part(11, () => (it.index = whole()));
    part(12, () => list(text));
    part(13, () => (it.children = list(id)));
    part(14, () => (it.labelledBy = list(id)));
    part(15, () => (it.describedBy = list(id)));
    part(16, () => (it.active = id()));
    part(17, () => (at += 24)); // the selection
    part(18, () => (it.text = text()));
    for (const bit of [19, 20, 21, 22, 23]) part(bit, () => list(i32)); // where its letters, words and lines are
    part(24, () => (it.keys = text()));
    if (at !== end) throw new Error(`velvet: a node for screen readers has ${end - at} bytes left`);
    update.nodes.push([which, it]);
  }
  for (let n = 0; n < gone; n++) update.gone.push(id());
  return update;
}
