// JSX of a render function as blocks: each JSX place is one template, made once, and an array of
// the values of its holes, in source order (jsx.ts has the form). A small stand-in for a compiler, on TypeScript's
// parser; esbuild calls it for .tsx. The library's side is block.ts.
import { createRequire } from "node:module";
import { readFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
const ts = createRequire(process.env.COMMON_NODE + "/")("typescript");

/** What a hole is: the library needs no look at the value to know how to write it. */
export const ANY = 0, TEXT = 1, ATTR = 2, HANDLER = 3, MODEL = 4, STYLE = 5, SPREAD = 6, REF = 8, MODAL = 12, HTML = 16;
/** What does the kinds above 3, by its name in jsx.ts: a template is given those that it has, so that a page has no more in its script. */
// What a text is in a <script> or a <style>: the rule that a server has, read from the one file of it. ($VELVET_ROOT: a copy with a break is tried from elsewhere.)
const { rawKind, RUNS } = await import(`data:text/javascript,${encodeURIComponent(ts.transpileModule(readFileSync(process.env.VELVET_ROOT ? `${process.env.VELVET_ROOT}/packages/web-html/src/raw.ts` : new URL("../../web-html/src/raw.ts", import.meta.url), "utf8"), { compilerOptions: { module: ts.ModuleKind.ESNext, target: ts.ScriptTarget.ES2022 } }).outputText)}`);
const MORE = { [MODEL]: "_m", [STYLE]: "_st", [SPREAD]: "_sp", [REF]: "_r", [MODAL]: "_d", [HTML]: "_h" };

export const blocks = {
  name: "blocks",
  setup(build) {
    build.onLoad({ filter: /\.tsx$/ }, (args) => ({ contents: transform(args.path, readFileSync(args.path, "utf8")), loader: "ts" }));
    // A file of an app or of a package that is no `.tsx` may still hand a context on and load through it: a `.ts`, or a script as a package that comes built has it.
    build.onLoad({ filter: /\.(?:ts|[cm]?jsx?)$/ }, (args) => {
      // (The page's half itself, in its three folders, takes it in by its own imports. These alone: an app may have a folder `browser` of its own.)
      if (HALF.includes(dirname(args.path))) return undefined;
      const text = readFileSync(args.path, "utf8");
      // (Nor is the framework's own file of a style's rules a script that writes the word: it comes with the code it would ask for.)
      const contents = /[\\/]web-html[\\/]src[\\/](?:style|raw)\.ts$/.test(args.path) ? text : withStyle(text, withData(text));
      return contents !== text ? { contents, loader: args.path.endsWith(".ts") ? "ts" : args.path.endsWith("x") ? "jsx" : "js" } : undefined;
    });
  },
};

/** (A path of this system, as esbuild's are: with \ on Windows.) */
const HERE = dirname(fileURLToPath(import.meta.url));
/** The page's half: the files beside this one, and its signals and core once they are in their packages (also where all of it is a copy). */
const HALF = [HERE, resolve(HERE, "../../core/browser"), resolve(HERE, "../../reactive/browser")];
/** A file that writes `useData` anywhere takes in what loads; no other does, so a page without data has none of its code. */
export const withData = (text) => (text.includes("useData") ? `import "ui/data";\n${text}` : text);
/**
 * A file that writes the word `style` takes in what does a style as an object out of a spread (styled.ts): an object with a style in it is written with that
 * word somewhere, in an app or in a package, so a spread that holds one finds the code; a page where nobody writes the word has none of it. `source`: the
 * file as it was written (what is made of a `.tsx` names `style` itself); `out`: what is built.
 */
export const withStyle = (source, out) => (/\bstyle\b/.test(source) ? `import "ui/style";\n${out}` : out);

export function transform(path, text) {
  const file = ts.createSourceFile(path, text, ts.ScriptTarget.ES2022, true, ts.ScriptKind.TSX);
  const templates = [];
  const isJsx = (n) => ts.isJsxElement(n) || ts.isJsxSelfClosingElement(n) || ts.isJsxFragment(n);

  /** The source of `node` with the JSX in it replaced. */
  function source(node) {
    if (isJsx(node)) return jsx(node);
    if (ts.isParenthesizedExpression(node) && isJsx(node.expression)) return jsx(node.expression);
    let out = "", at = node.getStart(file);
    ts.forEachChild(node, (c) => {
      const from = c.getStart(file);
      if (from < at) return;
      out += text.slice(at, from) + source(c);
      at = c.end;
    });
    return out + text.slice(at, node.end);
  }

  const parts = (n) => (ts.isJsxElement(n) ? n.openingElement : n);
  const isHost = (n) => !ts.isJsxFragment(n) && /^[a-z]/.test(parts(n).tagName.getText(file));

  function jsx(n) {
    if (!ts.isJsxFragment(n) && !isHost(n)) return component(n);
    const holes = [], kinds = [];
    const spec = ts.isJsxFragment(n) ? ["", {}, [], children(n, holes, kinds)] : host(n, holes, kinds);
    const name = `_t${templates.length}`;
    const more = Object.keys(MORE).filter((k) => kinds.includes(+k)).map((k) => `${k}: ${MORE[k]}`);
    templates.push(`const ${name} = _tpl(${JSON.stringify(spec)}, ${JSON.stringify(kinds)}${more.length > 0 ? `, { ${more.join(", ")} }` : ""});`);
    const key = keyOf(n);
    return holes.length === 0 && !key ? `${name}.still` : `_b(${name}, [${holes.join(", ")}]${key ? `, ${key}` : ""})`;
  }

  const attributes = (n) => (ts.isJsxFragment(n) ? [] : parts(n).attributes.properties);
  function keyOf(n) {
    const key = attributes(n).find((a) => a.name?.getText(file) === "key");
    return key && value(key);
  }
  const value = (a) => (a.initializer === undefined ? "true" : ts.isJsxExpression(a.initializer) ? source(a.initializer.expression) : JSON.stringify(decode(a.initializer.text)));

  function host(n, holes, kinds) {
    const fixed = {}, live = [], all = [], spreads = attributes(n).some((a) => ts.isJsxSpreadAttribute(a)), first = holes.length;
    // A `<dialog modal>`: its `open` isn't HTML's attribute but the browser's `showModal()`, also where it is written without a value.
    const modal = parts(n).tagName.getText(file) === "dialog" && attributes(n).some((a) => a.name?.getText(file) === "modal");
    // The first of its holes: a `type` or a `value` out of a spread is there before a `model` is bound to the input.
    if (spreads) {
      live.push(["...", first]);
      kinds.push(SPREAD);
      holes.push("");
    }
    for (const a of attributes(n)) {
      if (ts.isJsxSpreadAttribute(a)) {
        all.push(`..._s(${source(a.expression)})`);
        continue;
      }
      const name = a.name.getText(file);
      if (name === "key") continue;
      if (name === "html") {
        // What its author vouches for as HTML is the tag's whole content. (A hole of its own, also beside a spread: only what `trustedHtml` made is one.)
        if (ts.isJsxElement(n) && children(n, [], []).length > 0) throw new Error(`${path}: html: this <${parts(n).tagName.getText(file)}> has children as well; it is one or the other`);
        live.push([name, holes.length]);
        kinds.push(HTML);
        holes.push(value(a));
        continue;
      }
      if (modal && name === "open") {
        live.push([name, holes.length]);
        kinds.push(MODAL);
        holes.push(value(a));
        continue;
      }
      // Beside a spread what comes later wins, so they are one object.
      if (spreads && name !== "model" && name !== "ref") {
        all.push(`${JSON.stringify(name)}: ${value(a)}`);
        continue;
      }
      // (A bare `aria-…` is "true", as place.ts writes a truth there.)
      if (a.initializer === undefined) fixed[name] = /^aria-./i.test(name) ? "true" : "";
      else if (ts.isStringLiteral(a.initializer)) fixed[name] = decode(a.initializer.text);
      else {
        live.push([name, holes.length]);
        kinds.push(name === "model" ? MODEL : name === "ref" ? REF : name === "style" ? STYLE : /^on[A-Z]/.test(name) ? HANDLER : ATTR);
        holes.push(value(a));
      }
    }
    const tag = parts(n).tagName.getText(file);
    // (A type that a program works out, and every attribute beside a spread, is not among the fixed: such a script has no type here, and counts as one that runs.)
    const raw = rawKind(tag, fixed.type ?? null, true);
    // (Set once the children are known; they are written after it, so the order of the holes stays.)
    const kids = ts.isJsxSelfClosingElement(n) ? [] : children(n, holes, kinds, raw);
    // A tag with children takes no `html` out of its spread: it is one or the other, and the children stand in the source.
    if (spreads) holes[first] = `{ ${[...all, ...(kids.length > 0 ? ['"html": false'] : [])].join(", ")} }`;
    return [tag, fixed, live, kids];
  }

  /** Children of a template: texts, holes by number, elements. */
  function children(n, holes, kinds, raw = 0) {
    // In a script and a style a browser reads no HTML: a text there is written in the tag's own way (`_raw`), and left out of a script that runs; nothing but
    // a text can stand there. Said when the script is made, with the place.
    const leftOut = (c, why) => {
      const { line } = file.getLineAndCharacterOfPosition(c.getStart(file));
      console.warn(`velvet/web: ${path}:${line + 1}: <${parts(n).tagName.getText(file)}> was left out: ${why}`);
    };
    const out = [];
    for (const c of n.children) {
      if (ts.isJsxText(c)) {
        const s = clean(c.text);
        if (s !== "") out.push(s);
      } else if (ts.isJsxExpression(c)) {
        if (!c.expression) continue;
        if (ts.isStringLiteral(c.expression)) { out.push(c.expression.text); continue; }
        if (raw === RUNS) { leftOut(c, "a text that a program worked out, in a script that runs; data belongs in a script of a JSON type"); continue; }
        out.push(holes.length);
        kinds.push(raw || ts.isTemplateExpression(c.expression) ? TEXT : ANY);
        holes.push(raw ? `_raw(${raw}, ${source(c.expression)})` : source(c.expression));
      } else if (raw) leftOut(c, "an element, where only a text can stand");
      else if (isHost(c) && !keyOf(c)) out.push(host(c, holes, kinds));
      else if (ts.isJsxFragment(c)) out.push(...children(c, holes, kinds));
      else {
        out.push(holes.length);
        kinds.push(ANY);
        holes.push(jsx(c));
      }
    }
    return out;
  }

  function component(n) {
    const props = [];
    for (const a of attributes(n)) {
      if (ts.isJsxSpreadAttribute(a)) props.push(`..._s(${source(a.expression)})`);
      else if (a.name.getText(file) !== "key") props.push(`${JSON.stringify(a.name.getText(file))}: ${value(a)}`);
    }
    if (ts.isJsxElement(n)) {
      const kids = [];
      for (const c of n.children) {
        if (ts.isJsxText(c)) { const s = clean(c.text); if (s !== "") kids.push(JSON.stringify(s)); }
        else if (ts.isJsxExpression(c)) { if (c.expression) kids.push(source(c.expression)); }
        else kids.push(jsx(c));
      }
      if (kids.length > 0) props.push(`children: ${kids.length === 1 ? kids[0] : `_k([${kids.join(", ")}])`}`);
    }
    const key = keyOf(n);
    return `_c(${parts(n).tagName.getText(file)}, { ${props.join(", ")} }${key ? `, ${key}` : ""})`;
  }

  const body = source(file);
  const names = ["block as _b", "template as _tpl", "child as _c", "spread as _s", "model as _m", "style as _st", "attributes as _sp", "elementRef as _r", "modalDialog as _d", "raw as _raw", "rawHtml as _h", "written as _k"];
  return withStyle(text, withData(`import { ${names.join(", ")} } from "ui/jsx";\n${templates.join("\n")}\n${body}`));
}

/** JSX's rule for white space: lines are trimmed and joined with one space. */
function clean(s) {
  const lines = s.split(/\r\n|\n|\r/);
  if (lines.length === 1) return decode(s);
  const kept = lines.map((l, i) => { if (i > 0) l = l.replace(/^[ \t]+/, ""); if (i < lines.length - 1) l = l.replace(/[ \t]+$/, ""); return l; });
  return decode(kept.filter((l) => l !== "").join(" "));
}
const names = { amp: "&", lt: "<", gt: ">", quot: '"', nbsp: "\u00a0", apos: "'" };
const decode = (s) => s.replace(/&(?:#(\d+)|#x([\da-f]+)|(\w+));/gi, (all, d, x, n) => (d ? String.fromCodePoint(+d) : x ? String.fromCodePoint(parseInt(x, 16)) : names[n] ?? all));
