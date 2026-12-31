// text, in a browser: letters by the browser's own canvas: `native_web.velt` calls these. (docs/epics/E33-web.md; what it can't do stands in
// native_web.velt.)
//
// Its default export is what `hostModules` of package.velt names. Of `host` (velvet-platform's platform.mjs) it takes `memory`, the program's.
// A "glyph" is a grapheme, numbered in the order they come.

/** Widths are measured at this size and taken in proportion: nothing is hinted. */
const SIZE = 100;
const PAGE = 65536;
const [GRAPHEME, SEGMENT, WORD] = [1, 2, 4];
const NEWLINE = /^(\r\n|[\n\r\v\f\u0085\u2028\u2029])$/;
const SPACE = /^[ \t\u1680\u2000-\u2006\u2008-\u200a\u205f\u3000]$/;
/** Between two of these a line may break: they have no spaces. */
const WIDE = /[\u2e80-\u9fff\uac00-\ud7af\uf900-\ufaff]/;
const COLOUR = /\p{Emoji_Presentation}|\ufe0f/u;
const KINDS = { "": "system-ui, sans-serif", emoji: "sans-serif" };

export default function textHost({ memory }, page, start) {
  const board = new OffscreenCanvas(8, 8);
  const pen = board.getContext("2d", { willReadFrequently: true });
  const graphemes = new Intl.Segmenter(undefined, { granularity: "grapheme" });
  const words = new Intl.Segmenter(undefined, { granularity: "word" });

  const [faces, byName] = [[], new Map()];
  const [letters, byLetter] = [[], new Map()];
  const things = new Map();
  let next = 0;
  const keep = (thing) => (things.set(++next, thing), next);

  const face = (families, weight, italic) => {
    const name = `${italic ? "italic " : ""}${weight} SIZEpx ${KINDS[families] ?? (families || KINDS[""])}`;
    let n = byName.get(name);
    if (n === undefined) {
      n = faces.push({ name, widths: new Map(), metrics: null }) - 1;
      byName.set(name, n);
    }
    return n;
  };
  face("", 400, 0);
  const faceOf = (n) => faces[n] ?? faces[0];
  /** Chromium keeps what a font's text once meant in a worker, also when a font of that name comes: then the text gets another end, a name that nobody has. */
  let [come, end] = [0, ""];
  const use = (f, size) => (pen.font = f.name.replace("SIZE", size) + end);
  const widthOf = (n, letter) => {
    const f = faceOf(n);
    let w = f.widths.get(letter);
    if (w === undefined) {
      use(f, SIZE);
      w = pen.measureText(letter).width / SIZE;
      f.widths.set(letter, w);
    }
    return w;
  };
  // A font of the page's own styles may come after the first text: what is laid out from then on is measured with it.
  const forget = () => {
    if (!globalThis.document) end = `, "none ${++come}"`;
    for (const f of faces) {
      f.widths.clear();
      f.metrics = null;
    }
  };
  // A worker has none of the page's fonts: it makes its own of the page's rules for them.
  const has = new Set();
  const bring = (rules) => {
    for (const { family, source, more } of rules) {
      const key = JSON.stringify([family, source, more]);
      if (has.has(key)) continue;
      has.add(key);
      const one = new FontFace(family, source, more);
      fonts.add(one);
      one.load().then(forget, () => console.warn(`text: the page's font ${family} can't be loaded`));
    }
  };
  page.told = { fonts: globalThis.document ? forget : bring };
  if (!globalThis.document) bring(start);
  const numberOf = (letter) => {
    let n = byLetter.get(letter);
    if (n === undefined) {
      n = letters.push(letter) - 1;
      byLetter.set(letter, n);
    }
    return n;
  };
  // A piece of the module's own memory, which Velt's allocator never had, for the numbers of one call.
  let [at, size] = [0, 0];
  const give = (all) => {
    if (all.length * 8 > size) {
      const pages = Math.ceil(Math.max(all.length * 8, size * 2) / PAGE);
      [at, size] = [memory().grow(pages) * PAGE, pages * PAGE];
    }
    new Float64Array(memory().buffer, at, all.length).set(all);
    return at;
  };

  /** Each grapheme with its place, its width, and whether a line may break before it. */
  const shape = (text, runs, tab) => {
    const all = [];
    let [r, until] = [0, runs[0][0]];
    let last = null;
    for (const { segment, index } of graphemes.segment(text)) {
      while (index >= until && r + 1 < runs.length) until += runs[++r][0];
      const [, face, size, spacing] = runs[r];
      const [newline, space] = [NEWLINE.test(segment), SPACE.test(segment)];
      const hidden = segment === "\u00ad" || segment === "\u200b";
      const breaks = last !== null && !space && !newline &&
        (last.space || last.letter === "-" || last.letter === "\u200b" || last.letter === "\u2013" || last.letter === "\u2014" ||
          (WIDE.test(segment) && WIDE.test(last.letter)));
      last = {
        letter: segment, index, length: segment.length, face, size, newline, space, breaks, hidden, tab: segment === "\t",
        // (As the program keeps it: a line is as wide as the sum of these.)
        width: newline || hidden ? 0 : Math.fround(widthOf(face, segment === "\t" ? " " : segment) * size + spacing),
      };
      all.push(last);
    }
    return { text, all, tab, runs };
  };

  /** The parts of `all` that are a line each: [from, to, ends with a newline]. */
  const parted = ({ all, tab }, width, wrap) => {
    const parts = [];
    let [from, x, may] = [0, 0, -1];
    for (let i = 0; i < all.length; i++) {
      const g = all[i];
      if (g.newline) {
        parts.push([from, i, true]);
        [from, x, may] = [i + 1, 0, -1];
        continue;
      }
      if (g.breaks) may = i;
      const w = g.tab ? Math.fround(tab - (x % tab)) : g.width;
      if (wrap && width > 0 && !g.space && i > from && x + w > width + 1e-3) {
        const at = may > from ? may : i;
        parts.push([from, at, false]);
        [from, may] = [at, -1];
        x = 0;
        for (let k = at; k < i; k++) x += all[k].width;
      }
      x += w;
    }
    parts.push([from, all.length, false]);
    return parts;
  };

  const lines = (id, width, wrap, most, lastLine) => {
    const kept = things.get(id);
    const { all, text, tab } = kept;
    let parts = parted(kept, width, wrap);
    if (!lastLine && parts.length > 1 && parts.at(-1)[0] === all.length) parts.pop();
    const rest = most > 0 && parts.length > most ? all.slice(parts[most][0]).some((g) => !g.space && !g.newline) : false;
    if (most > 0) parts = parts.slice(0, most);
    const [glyphs, rows] = [[], []];
    const placeOf = (i) => (i < all.length ? all[i].index : text.length);
    parts.forEach(([from, to, newline], n) => {
      let [x, count] = [0, 0];
      const put = (g, letter, cluster, w) => {
        glyphs.push(g.face, g.size, numberOf(letter), cluster, x, w, 0, 0);
        x += w;
        count += 1;
      };
      let whole = 0;
      for (let i = from; i < to; i++) whole += all[i].width;
      const cuts = (rest && n === parts.length - 1) || (!wrap && most > 0 && width > 0 && whole > width + 1e-3);
      const g0 = all[from] ?? { face: kept.runs[0][1], size: kept.runs[0][2] };
      const dots = cuts ? Math.fround(widthOf(g0.face, "\u2026") * g0.size) : 0;
      let end = to;
      if (cuts) {
        let w = 0;
        for (end = from; end < to && w + all[end].width + dots <= width + 1e-3; end++) w += all[end].width;
        while (end > from && all[end - 1].space) end -= 1;
      }
      for (let i = from; i < end; i++) {
        const g = all[i];
        if (!g.hidden) put(g, g.tab ? " " : g.letter, g.index, g.tab ? Math.fround(tab - (x % tab)) : g.width);
      }
      if (cuts) put(all[Math.min(end, all.length - 1)] ?? g0, "\u2026", placeOf(end), dots);
      const last = placeOf(to);
      rows.push(placeOf(from), last, newline ? last + all[to].length : last, cuts ? placeOf(end) : -1, count, 0);
    });
    return keep({ glyphs, rows });
  };

  /** The picture that was asked for last. */
  let shown = null;
  const picture = (n, size, glyph, scale, quarter) => {
    const letter = letters[glyph] ?? "";
    const [f, px] = [faceOf(n), size * scale];
    shown = null;
    if (letter.trim() === "" || !(px > 0 && px < 4096)) return give([0, 0, 0, 0, 0]);
    use(f, px);
    const m = pen.measureText(letter);
    const color = COLOUR.test(letter);
    const shift = color ? 0 : quarter / 4;
    // One clear pixel more on each side.
    const left = Math.floor(shift - m.actualBoundingBoxLeft) - 1;
    const right = Math.ceil(shift + m.actualBoundingBoxRight) + 1;
    const top = Math.floor(-m.actualBoundingBoxAscent) - 1;
    const bottom = Math.ceil(m.actualBoundingBoxDescent) + 1;
    const [width, height] = [right - left, bottom - top];
    if (width <= 2 || height <= 2) return give([0, 0, 0, 0, 0]);
    if (board.width < width || board.height < height) {
      [board.width, board.height] = [Math.max(board.width, width), Math.max(board.height, height)];
    }
    pen.clearRect(0, 0, width, height);
    use(f, px);
    pen.fillStyle = "#000";
    pen.fillText(letter, shift - left, -top);
    const { data } = pen.getImageData(0, 0, width, height);
    let all = new Uint8Array(width * height * (color ? 4 : 1));
    if (color) {
      for (let i = 0; i < data.length; i += 4) {
        for (let c = 0; c < 3; c++) all[i + c] = (data[i + c] * data[i + 3] + 127) / 255;
        all[i + 3] = data[i + 3];
      }
    } else {
      for (let i = 0; i < all.length; i++) all[i] = data[i * 4 + 3];
    }
    shown = all;
    return give([width, height, left, top, color ? 1 : 0]);
  };

  const imports = {
    face,
    metrics(n, size) {
      const f = faceOf(n);
      if (f.metrics === null) {
        use(f, SIZE);
        const [m, x] = [pen.measureText("Hg"), pen.measureText("x")];
        f.metrics = [m.fontBoundingBoxAscent, m.fontBoundingBoxDescent, 0, 10, 5, x.actualBoundingBoxAscent, pen.measureText(" ").width]
          .map((v) => v / SIZE);
      }
      return give(f.metrics.map((v) => v * size));
    },
    keep: (text, runs, tab) => keep(shape(text, runs.split(";").map((r) => r.split(",").map(Number)), tab)),
    lines_of: lines,
    narrowest(id, wrap) {
      const { all, ...rest } = things.get(id);
      let [most, x, blank] = [0, 0, 0];
      for (const g of all) {
        if (g.newline || (wrap && g.breaks)) [x, blank] = [0, 0];
        if (g.newline) continue;
        x += g.width;
        blank = g.space ? blank + g.width : 0;
        most = Math.max(most, x - blank);
      }
      return most;
    },
    weight: (id) => things.get(id).all.length * 100,
    free: (id) => void things.delete(id),
    glyphs_of: (id) => things.get(id).glyphs.length / 8,
    rows: (id) => things.get(id).rows.length / 6,
    numbers(id) {
      const { glyphs, rows } = things.get(id);
      return give([...glyphs, ...rows]);
    },
    breaks(text, into) {
      for (const { index } of graphemes.segment(text)) into[index] |= GRAPHEME;
      for (const { index, segment, isWordLike } of words.segment(text)) {
        into[index] |= SEGMENT | (isWordLike ? WORD : 0);
      }
      into[text.length] |= GRAPHEME | SEGMENT;
    },
    picture,
    pixels(into) {
      if (shown === null) return 0;
      into.set(shown);
      return 1;
    },
  };
  return imports;
}

/** What a rule says of a font besides its name and where it is, and what `FontFace` calls that. */
const SAYS = { "font-weight": "weight", "font-style": "style", "font-stretch": "stretch", "unicode-range": "unicodeRange", "font-feature-settings": "featureSettings" };

/** The rules for fonts in `sheet` and what it brings in. One of another address may refuse to be read: its fonts aren't there in a worker. */
function rulesOf(sheet) {
  let rules = [];
  try {
    rules = [...sheet.cssRules];
  } catch {
    console.warn(`text: ${sheet.href} can't be read: an app in a worker has none of its fonts`);
  }
  return rules.flatMap((rule) => {
    if (rule.styleSheet || rule.cssRules) return rulesOf(rule.styleSheet ?? rule);
    if (!(rule instanceof CSSFontFaceRule)) return [];
    const base = rule.parentStyleSheet.href ?? document.baseURI;
    const says = (name) => rule.style.getPropertyValue(name).trim();
    const source = says("src").replace(/url\((["']?)(.*?)\1\)/g, (_, __, address) => `url("${new URL(address, base).href}")`);
    const more = Object.fromEntries(Object.entries(SAYS).map(([name, called]) => [called, says(name)]).filter(([, value]) => value));
    return [{ family: says("font-family").replace(/^(["'])(.*)\1$/, "$2"), source, more }];
  });
}

/** The page's half (platform.mjs says what that is). */
textHost.page = (_, program) => {
  const rules = () => [...document.styleSheets].flatMap(rulesOf);
  document.fonts.addEventListener("loadingdone", () => program.tell("fonts", rules()));
  return rules();
};
