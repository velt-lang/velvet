// common: reads a .steps file (README.md has its form) and says what must be seen after each step.

const VERBS = new Set(["start", "end", "press", "type", "pick", "enter", "leave", "answer", "refuse", "mark", "kept"]);

/** One thing to do: `{ verb, id, text }`. */
function deed(words, where) {
  const m = /^(\w+)(?: (#[\w-]+|[\w-]+))?(?: (".*"))?$/.exec(words);
  if (!m || !VERBS.has(m[1])) throw new Error(`${where}: what is "${words}"?`);
  return { verb: m[1], id: m[2]?.replace(/^#/, ""), text: m[3] === undefined ? undefined : JSON.parse(m[3]) };
}

/** `press #a, type #b "x, y"` in its parts: a comma in a text is none. */
const split = (s) => s.match(/(?:"(?:[^"\\]|\\.)*"|[^,"])+/g).map((x) => x.trim());

const depth = (line) => /^ */.exec(line)[0].length;
/** The id in an element's line; a text has none. */
const idOf = (line) => /^ *[a-z][\w-]*#([\w-]+)/.exec(line)?.[1];

/** `tree` with the elements of `block` in place of those with the same id; one without an id is the whole tree. */
function changed(tree, block, where) {
  let all = [...tree];
  for (let i = 0; i < block.length;) {
    let end = i + 1;
    while (end < block.length && depth(block[end]) > 0) end++;
    const part = block.slice(i, end), id = idOf(part[0]);
    if (all.length === 0 || id === undefined || id === idOf(all[0])) all = part;
    else {
      const at = all.findIndex((l) => idOf(l) === id);
      if (at < 0) throw new Error(`${where}: there was no #${id} before: give the element around it`);
      let to = at + 1;
      while (to < all.length && depth(all[to]) > depth(all[at])) to++;
      all.splice(at, to - at, ...part.map((l) => " ".repeat(depth(all[at])) + l));
    }
    i = end;
  }
  return all;
}

/**
 * The steps of `text`: `{ at, words, deeds, tree, said, last }`. `tree`: all that must be seen after it, null when the step asks for
 * nothing. `said`: `{ sign, line }` in order; `last`: only the last line said has to be this one.
 */
export function steps(text, file) {
  const all = [];
  let tree = [];
  let now = null, block = [];
  const close = () => {
    if (now === null) return;
    if (block.length > 0) now.tree = tree = changed(now.deeds[0].verb === "start" ? [] : tree, block, `${file}:${now.at}`);
    else if (now.same) now.tree = tree;
    all.push(now);
    now = null;
    block = [];
  };
  text.split(/\r?\n/).forEach((line, i) => {
    const where = `${file}:${i + 1}`;
    if (line.startsWith("//") || line.trim() === "") return;
    if (!line.startsWith("  ")) {
      close();
      const quick = line.startsWith("quickly ");
      const words = quick ? line.slice(8) : line;
      now = { at: i + 1, words: line, deeds: (quick ? split(words) : [words]).map((w) => deed(w, where)), tree: null, same: false, said: [], last: null };
      return;
    }
    if (now === null) throw new Error(`${where}: before the first step`);
    const rest = line.slice(2), sign = /^([>+?~*&]) (.*)$/.exec(rest);
    if (sign?.[1] === "*") now.last = sign[2];
    else if (sign) now.said.push({ sign: sign[1], line: sign[2] });
    else if (rest === "=") now.same = true;
    else if (rest === "nothing") { now.same = true; tree = []; }
    else block.push(rest);
  });
  close();
  return all;
}

/** What is different, as lines to print; none when `seen` is what the step wants. `signs`: which said lines this target has. */
export function faults(step, seen, said, signs) {
  const out = [];
  const want = step.tree ?? seen;
  if (want.join("\n") !== seen.join("\n")) out.push(...differing(want, seen));
  const wanted = step.said.filter((s) => signs.includes(s.sign)), lines = wanted.map((s) => s.line);
  if (step.last !== null) {
    if (said.at(-1) !== step.last) out.push(`    said last: ${said.at(-1) ?? "nothing"}`, `    wanted:    ${step.last}`);
  } else if (step.tree !== null && eitherWay(wanted, lines).join("\n") !== eitherWay(wanted, said).join("\n")) {
    out.push(`    said:   ${said.join(" / ") || "nothing"}`, `    wanted: ${lines.join(" / ") || "nothing"}`);
  }
  return out;
}

/** `lines` with each stretch sorted where the wanted ones side by side have `&`: those may be said in either order. */
export function eitherWay(wanted, lines) {
  const out = lines.slice();
  for (let i = 0; i < wanted.length; i++) {
    let j = i;
    while (j < wanted.length && wanted[j].sign === "&") j++;
    if (j > i + 1 && j <= out.length) out.splice(i, j - i, ...out.slice(i, j).sort());
    i = Math.max(i, j - 1);
  }
  return out;
}

/** The two trees, with - what is missing and + what is too much, and one line around each. */
function differing(want, seen) {
  const n = want.length, m = seen.length;
  const same = Array.from({ length: n + 1 }, () => new Array(m + 1).fill(0));
  for (let i = n - 1; i >= 0; i--) for (let j = m - 1; j >= 0; j--) same[i][j] = want[i] === seen[j] ? same[i + 1][j + 1] + 1 : Math.max(same[i + 1][j], same[i][j + 1]);
  const rows = [];
  let i = 0, j = 0;
  while (i < n || j < m) {
    if (i < n && j < m && want[i] === seen[j]) { rows.push(["  ", want[i]]); i++; j++; }
    else if (i < n && (j === m || same[i + 1][j] >= same[i][j + 1])) rows.push(["- ", want[i++]]);
    else rows.push(["+ ", seen[j++]]);
  }
  const near = (k) => rows.slice(Math.max(0, k - 1), k + 2).some(([mark]) => mark !== "  ");
  return ["    - wanted, + seen", ...rows.filter((_, k) => near(k)).map(([mark, line]) => `    ${mark}${line}`)];
}
