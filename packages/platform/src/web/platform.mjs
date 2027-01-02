// platform, in a browser: what native/vui.h asks of a system, answered by the page: `native_web.velt` calls these. (Plan:
// docs/epics/E33-web.md.)
//
// Its default export is what `hostModules` of package.velt names: a function that makes the module's functions of `host`, which the page
// gives and all of Velvet's modules share:
//
//     canvas, memory()    the page's canvas, and the program's memory, asked anew each time, as a view of it dies when it grows
//     home                the address of the folder with the app's files, with a "/" at its end
//     Deferred            of Velt's glue (velt_web.mjs)
//     starts              functions called with the runtime before the program starts
//     surface()           the number by which the GPU's side knows the canvas (gpu's gpu.mjs)
//     typed(n)            the program took what was typed as the n-th (typing.mjs)
//     drawn()             called for the first picture that is handed over: the page's own words go then
//     full()              the card has as many pictures as it may (gpu's gpu.mjs; not there in a program without it): the program is asked for none
//     free()              called when it has room again
//     fault()             what the page says when the program has ended by an error, where a module knows better than the page (gpu's gpu.mjs)
//
// A program may run where there is no document, in a worker. So a module that needs the document has two halves. `make.page(page, program)`
// is the other one, made first, on the page; what it gives is how things stand at the start, and `make(host, page, start)` gets that. The two only
// tell each other: `page.tell("title", "Hello")` calls `title` of what the other put into `told`. Nobody gets an answer, as it would come later;
// what is told are numbers, texts, lists and objects of these. What the pages' halves share, `page`:
//
//     canvas              the element
//     listen              what the user does on it (input.mjs)
//     typing              what the user types by way of a field of the page (typing.mjs)
//     hears               asks for what screen readers hear (heard.mjs)
//     hold                whether the pointer is held, and how it moves then (hold.mjs)
//     pads                the gamepads (pads.mjs)
//     has                 whether the program has the keyboard (input.mjs)
//     around, linkMenu    what the canvas stands in, and that the pointer is on a link that has the browser's own menu (velvet/native/router's way.mjs)
//
// The window is the page's canvas, one at a time. What happens is queued, and the program is called for it at once, in the browser's own
// event (`turn`): so what it draws for a new size is on the screen with that size.

const [RESIZE, CLOSE, FRAME, LESS_MOTION, CLIPBOARD, DARK, TEXT_SCALE, LESS_TRANSPARENCY, MORE_CONTRAST] = [6, 8, 9, 20, 24, 26, 40, 41, 42];
const PAGE = 65536;
/** An event for the program: so many numbers, then its text. */
const [FIELDS, TEXT] = [13, 104];
/** A page that nobody sees gets no pictures from the browser: one asked for comes this late then (ms), as on the desktops. */
const LATE = 250;
/** The clipboard's answer comes within this (ms), or there is none; and so long is a `paste` waited for after its key. */
const [ANSWER, PASTE] = [2000, 100];
const MOST = 64 << 20;
/** A variant's name (native/vui.h: vui_is_variant_name). */
const NAME = /^[A-Za-z0-9_-]{1,64}$/;
/** What the app said yes to (native/vui.h: vui_app_allows). */
const NAMES = /^[A-Za-z ]{1,255}$/;
/** In place of names: all, as the page says while somebody works on the app (velvet/wasm's index.html). */
const ALL = "*";
/** (Coarse: what one points with first here is a finger, as on a tablet; with a mouse at it some browsers say it is fine.) */
const [DARKER, STILLER, COARSE] = ["prefers-color-scheme: dark", "prefers-reduced-motion: reduce", "pointer: coarse"];
/** (A browser that doesn't know the first says no. Colours that the user chose for every page, as Windows' contrast themes, count as contrast.) */
// (Colours of the user's own count as the wish for more contrast, though somebody may pick some with less: until the colours themselves are followed.)
const [PLAINER, STRONGER] = ["prefers-reduced-transparency: reduce", "prefers-contrast: more) or (forced-colors: active"];
/**
 * An element as wide as the text size that the person chose in the browser, or, on Android, in the system. Not the root's size: a page's own sheet
 * sets that, and here nothing of a sheet wins over `!important` in the element. ("medium" is smaller with a font of one width.)
 */
const CHOSEN = { all: "initial", position: "fixed", visibility: "hidden", font: "medium serif", width: "calc(1em * env(preferred-text-scale, 1))", height: "1px" };
/** That size where nobody chose one (px), and the least and the most that `vui_text_scale` says. */
const [USUAL, LEAST, LARGEST] = [16, 0.5, 3.5];

const mac = () => /Mac|iPhone|iPad/.test(navigator.platform);

const told = new Set();
/** Once for each: the console says what a browser doesn't do. */
function cannot(what) {
  if (told.has(what)) return;
  told.add(what);
  console.warn(`velvet: ${what}`);
}

/** The program's half. `start`: what the page's gave. */
export default function platformHost(host, page, start) {
  const { Deferred } = host;
  let { size: [width, height, scale], seen, dark, still, plain, strong, touched, times } = start;
  const { variant, allows } = start;
  const queue = [];
  let [rt, window, windows] = [null, 0, 0];
  let [shown, resizing] = [false, false];

  // The turns. The program's loop waits for one of these two: that there is something to do (`woken`), or that all else that was ready
  // has run (`settled`). Both are answered from here, on the browser's own stack.
  const waits = { woken: null, settled: null };
  const answer = (name) => {
    const wait = waits[name];
    waits[name] = null;
    if (wait) wait.resolve();
    return wait !== null;
  };
  const wait = (name) => () => (waits[name] = new Deferred());
  /** After every call into the program, whoever made it: a timer, an answer from the network, or `turn`. */
  let turning = false;
  const turn = (begins) => {
    if (turning || rt === null || rt.depth > 0) return;
    turning = true;
    try {
      for (let due = begins; ;) {
        if (answer("settled")) continue;
        if (!due && queue.length === 0) return;
        due = false;
        if (!answer("woken")) return;
      }
    } finally {
      turning = false;
    }
  };
  const say = (event) => {
    if (window === 0) return;
    queue.push(event);
    turn(false);
  };

  // A piece of the module's own memory, which Velt's allocator never had, for the event taken last.
  let [at, most, nothing] = [0, 0, 0];
  const room = (bytes) => {
    if (bytes > most) {
      // (At least twice as much as before: memory only grows, and the old piece stays unused.)
      const pages = Math.ceil(Math.max(bytes, most * 2) / PAGE);
      [at, most] = [rt.memory.grow(pages) * PAGE, pages * PAGE];
    }
    return at;
  };
  const next = () => {
    const e = queue.shift();
    if (e === undefined) return 0;
    if (e.typed) host.typed(e.typed);
    const text = e.text === undefined ? null : new TextEncoder().encode(e.text);
    const to = room(TEXT + (text?.length ?? 0) + 1);
    const fields = [e.kind, e.a, e.b, e.c, e.d, e.x, e.y, e.z, e.at_x, e.at_y, e.w, text === null ? 0 : to + TEXT, window];
    new Float64Array(rt.memory.buffer, to, FIELDS).set(fields.map((v) => v ?? 0));
    if (text !== null) {
      const at = new Uint8Array(rt.memory.buffer, to + TEXT, text.length + 1);
      at.set(text);
      at[text.length] = 0;
    }
    return to;
  };

  // The clock of pictures: one for each that was asked for.
  let [asked, held, picture, timer, last, gaps, shows] = [false, false, 0, 0, 0, [], 0];
  const interval = () => (gaps.length === 0 ? 1 / 60 : gaps.toSorted((a, b) => a - b)[gaps.length >> 1]);
  const frame = (ms, late = false) => {
    held = host.full?.() ?? false;
    if (held) return;
    asked = false;
    const gap = (ms - last) / 1000;
    last = ms;
    if (gap > 0.001 && gap < 0.1) gaps = [...gaps.slice(-8), gap];
    // (Never back: where pictures come closer together than before, the one before was thought to be shown later than it was.)
    shows = Math.max(ms / 1000 + interval(), shows + 0.001);
    // (One that comes without the screen says so by its interval, as on the desktops.)
    say({ kind: FRAME, x: shows, y: late ? LATE / 1000 : interval() });
  };
  const due = () => {
    cancelAnimationFrame(picture);
    clearTimeout(timer);
    held = false;
    if (!asked) return;
    if (!seen) timer = setTimeout(() => frame(performance.now(), true), LATE);
    else picture = requestAnimationFrame((ms) => frame(ms));
  };
  const ask = () => {
    if (asked) return;
    asked = true;
    due();
  };

  host.free = () => held && due();

  page.told = {
    /** What the user did. (In a window that is closed by now it means nothing.) */
    event: (of, event) => of === window && say(event),
    size(...now) {
      [width, height, scale] = now;
      resizing = true;
      say({ kind: RESIZE, a: 0, x: width, y: height, z: scale });
      resizing = false;
    },
    seen(is) {
      seen = is;
      if (window === 0) return;
      if (seen) asked = true; // one that nobody asked for, as it comes into sight
      due();
    },
    dark: (on) => say({ kind: DARK, a: (dark = on) }),
    still: (on) => say({ kind: LESS_MOTION, a: (still = on) }),
    plain: (on) => say({ kind: LESS_TRANSPARENCY, a: (plain = on) }),
    strong: (on) => say({ kind: MORE_CONTRAST, a: (strong = on) }),
    touched: (on) => void (touched = on),
    times: (now) => say({ kind: TEXT_SCALE, x: (times = now) }),
  };

  const open = (title) => {
    window = ++windows;
    page.tell("open", window, title);
    return window;
  };
  const close = () => {
    [window, asked, shown, shows] = [0, false, false, 0];
    queue.length = 0;
    due();
    page.tell("close");
  };
  const show = (on) => {
    shown = on !== 0;
    page.tell("show", shown);
  };

  // Behind the empty text, where nothing else is: the copy's name, and what the app said yes to, each in its own place. (Their letters are a byte each.)
  const put = (after, text) => {
    const to = imports.no_text() + after;
    new Uint8Array(rt.memory.buffer, to, text.length + 1).set(new TextEncoder().encode(`${text}\0`));
    return to;
  };
  const imports = {
    woken: wait("woken"),
    settled: wait("settled"),
    next_event: next,
    no_text: () => (nothing ||= rt.memory.grow(1) * PAGE),
    cannot,
    variant_wrong: () => (variant !== null && !NAME.test(variant) ? 1 : 0),
    variant_text: () => (variant !== null && NAME.test(variant) ? put(1, variant) : 0),
    // (A page always says something: where it says nothing that is a no, whatever its copy is called.)
    allows_text: () => put(100, allows === ALL || NAMES.test(allows) ? allows : ""),
    now: () => performance.now() / 1000,
    less_motion: () => still,
    less_transparency: () => plain,
    more_contrast: () => strong,
    dark: () => dark,
    types_on_screen: () => touched,
    text_scale: () => times,
    main_modifier: () => (mac() ? 8 : 2),
    window_open: (title) => (window === 0 ? open(title) : 0),
    window_close: close,
    window_title: (title) => page.tell("title", title),
    window_show: show,
    window_visible: () => (shown && seen ? 1 : 0),
    window_focus() {
      show(1);
      page.tell("focus");
    },
    window_width: () => width,
    window_height: () => height,
    window_scale: () => scale,
    window_resizing: () => (resizing ? 1 : 0),
    window_cursor: (name) => page.tell("cursor", name),
    window_tab_out: (back) => page.tell("tabOut", back !== 0),
    window_frame: ask,
    window_surface: () => host.surface(),
    window_answers: (kind, a) => say({ kind, a }),
    clipboard_set: (text) => page.tell("copy", text),
    clipboard_ask: () => page.tell("paste"),
    link_out: (url) => page.tell("follow", url),
  };
  // From its start on each call into the program, also one of its timers, is followed by the end of a turn.
  host.starts.push((program) => {
    rt = program;
    const enter = rt.enter;
    rt.enter = (f) => {
      const outermost = rt.depth === 0;
      enter(f);
      if (outermost && !turning) turn(true);
    };
  });
  return imports;
}

/** The page's half. */
platformHost.page = (page, program) => {
  const { canvas } = page;
  let [window, ending, input] = [0, null, null];
  const say = (event) => program.tell("event", window, event);

  const wants = (what) => matchMedia(`(${what})`);
  const wish = (what) => (wants(what).matches ? 1 : 0);
  const size = () => [canvas.clientWidth, canvas.clientHeight, devicePixelRatio];
  const sized = () => program.tell("size", ...size());
  const observer = new ResizeObserver(sized);
  observer.observe(canvas);
  const density = () => wants(`resolution: ${devicePixelRatio}dppx`).addEventListener("change", () => (sized(), density()), { once: true });
  density();
  for (const [what, name] of [[DARKER, "dark"], [STILLER, "still"], [PLAINER, "plain"], [STRONGER, "strong"], [COARSE, "touched"]]) {
    wants(what).addEventListener("change", (e) => program.tell(name, e.matches ? 1 : 0));
  }
  const chosen = document.createElement("div");
  for (const [name, value] of Object.entries(CHOSEN)) chosen.style.setProperty(name, value, "important");
  chosen.ariaHidden = "true";
  document.documentElement.append(chosen);
  const sizeOf = () => Math.min(Math.max((parseFloat(getComputedStyle(chosen).width) || USUAL) / USUAL, LEAST), LARGEST);
  let times = sizeOf();
  // (Not where it is the same: as it is looked at first, and past what is the most.)
  new ResizeObserver(() => times !== (times = sizeOf()) && program.tell("times", times)).observe(chosen);
  document.addEventListener("visibilitychange", () => program.tell("seen", !document.hidden));

  // The clipboard. After the keys for it the browser gives the text by itself (`paste`), without asking the user; else it is asked.
  let [pasted, pasting, awaited] = [null, false, null];
  const askClipboard = () => {
    const of = window; // it may be closed by the time there is an answer, and another be open
    const over = setTimeout(() => done(null), ANSWER);
    const done = (text) => {
      if (text === null) cannot("the clipboard: not in a browser, or it refused");
      clearTimeout(over);
      if (awaited === done) awaited = null;
      done.gave ??= (program.tell("event", of, text === null || text.length > MOST ? { kind: CLIPBOARD, a: 0 }
        : { kind: CLIPBOARD, a: 1, text: text.replaceAll("\r\n", "\n").replaceAll("\0", "") }), true);
    };
    const read = () => {
      if (done.gave) return;
      if (!navigator.clipboard?.readText) return done(null);
      navigator.clipboard.readText().then(done, () => done(null));
    };
    if (pasted !== null) return done(pasted);
    if (!pasting) return read();
    awaited = done;
    setTimeout(read, PASTE);
  };
  const listenToClipboard = (signal) => {
    const on = (target, name, fn, more) => target.addEventListener(name, fn, { signal, ...more });
    const anew = (e) => {
      pasted = null;
      pasting = (e.code === "KeyV" && (mac() ? e.metaKey : e.ctrlKey)) || (e.code === "Insert" && e.shiftKey);
    };
    on(document, "keydown", anew, { capture: true });
    on(document, "pointerdown", anew, { capture: true });
    on(document, "paste", (e) => {
      pasted = e.clipboardData?.getData("text/plain") ?? null;
      if (pasted !== null) awaited?.(pasted);
    });
  };

  program.told = {
    open(id, title) {
      ending = new AbortController();
      [pasted, pasting, awaited] = [null, false, null];
      const { signal } = ending;
      document.title = title;
      window = id;
      canvas.style.visibility = "hidden";
      input = page.listen(say, mac(), signal);
      listenToClipboard(signal);
      page.hears?.(say, signal); // (not there in a program that tells nothing)
      // (Anew, as it tells the size then too, before the first picture.)
      observer.disconnect();
      observer.observe(canvas);
      // The page goes for good. (One that is kept may come back, and goes on then.)
      addEventListener("pagehide", (e) => e.persisted || say({ kind: CLOSE, a: 1 }), { signal });
    },
    close() {
      ending?.abort();
      canvas.style.cursor = "";
    },
    title: (title) => void (document.title = title),
    show: (on) => void (canvas.style.visibility = on ? "" : "hidden"),
    focus() {
      canvas.focus({ preventScroll: true });
      input.focused();
    },
    tabOut: (back) => input.tabOut(back),
    cursor: (name) => void (canvas.style.cursor = name),
    copy(text) {
      const refused = () => cannot("the clipboard: not in a browser, or it refused");
      if (!navigator.clipboard?.writeText) return refused();
      navigator.clipboard.writeText(text).catch(refused);
    },
    paste: askClipboard,
    follow: (url) => location.assign(url),
  };
  // Which copy of the app this is, as the packer wrote it into the page.
  const variant = document.querySelector('meta[name="velvet.variant"]')?.content ?? null;
  const allows = document.querySelector('meta[name="velvet.allows"]')?.content ?? "";
  return { size: size(), seen: !document.hidden, dark: wish(DARKER), still: wish(STILLER), plain: wish(PLAINER), strong: wish(STRONGER), touched: wish(COARSE), times, variant, allows };
};
