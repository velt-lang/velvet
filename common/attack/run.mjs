// common: a server's HTML attacked: each sign that means something, and random rows of them, in every place where a text can stand (places.tsx), read by a
// browser; each place has to hold the text and nothing else, and nothing of it may run (look.mjs).
// usage: node run.mjs <the program of main.velt> [seed] [so many random texts]
// $BROWSER: the Chromium to use. No network.

import { spawnSync } from "node:child_process";
import { fileURLToPath, pathToFileURL } from "node:url";
import { look } from "./look.mjs";
import { texts } from "./texts.mjs";

// (A copy with a break in it is tried from the repository's folder.)
const root = process.env.VELVET_ROOT ?? fileURLToPath(new URL("../../", import.meta.url));
const { withBrowser } = await import(pathToFileURL(`${root}/scripts/web/browser.mjs`));
const [program, seed = "7", many = "1500"] = process.argv.slice(2);
if (!program) {
  console.error("usage: node run.mjs <the program of main.velt> [seed] [so many random texts]");
  process.exit(2);
}

// ($ATTACK_NONCE: the program writes its pages with that nonce and a policy for it, main.velt: then the policy is looked at as well.)
const policy = (process.env.ATTACK_NONCE ?? "") !== "";
const all = texts(Number(seed), Number(many));
const asked = all.map((text, id) => JSON.stringify({ id, text })).join("\n");
const answer = spawnSync(program, [], { input: `${asked}\n`, encoding: "utf8", maxBuffer: 1 << 30 });
if (answer.status !== 0) {
  console.error(`RED  the program ended with ${answer.status ?? answer.signal}: ${answer.stderr.slice(-2000)}`);
  process.exit(1);
}
const pages = new Map();
for (const line of answer.stdout.split("\n")) {
  if (line.startsWith("{")) {
    const { id, status, html } = JSON.parse(line);
    pages.set(id, { status, html });
  }
}

const found = [];
const say = (text, what) => found.push(`${JSON.stringify(text)}: ${what}`);
await withBrowser(".", { path: process.env.BROWSER, flags: process.platform === "linux" ? ["--no-sandbox"] : [], limit: 120000 }, async (tab) => {
  let shape = null;
  // Some at a time, so that no message to the browser is too long for it.
  for (let from = 0; from < all.length; from += 100) {
    const some = [];
    for (let id = from; id < Math.min(all.length, from + 100); id++) {
      const page = pages.get(id);
      if (page === undefined || page.status !== 200) say(all[id], `no page, but ${page?.status}: ${page?.html.slice(0, 300)}`);
      else some.push([all[id], page.html]);
    }
    const code = `(async () => { const out = []; for (const [T, html] of ${JSON.stringify(some)}) out.push(await (${look})(html, T, ${JSON.stringify(shape)}, true, ${policy})); return out; })()`;
    const { result, exceptionDetails: e } = await tab.send("Runtime.evaluate", { expression: code, returnByValue: true, awaitPromise: true });
    if (e) throw new Error(e.exception?.description ?? e.text);
    result.value.forEach((one, i) => {
      shape ??= one.shape;
      for (const what of one.wrong) say(some[i][0], what);
    });
  }
});

// The same fault with many texts is said once, with the shortest of them.
const kinds = new Map();
for (const line of found) {
  const at = line.indexOf(": "), kind = line.slice(at + 2).replace(/ is .*| has .*|(?<!scripts): .*/s, "");
  const had = kinds.get(kind);
  kinds.set(kind, { count: (had?.count ?? 0) + 1, line: had !== undefined && had.line.length <= line.length ? had.line : line });
}
for (const [kind, { count, line }] of kinds) console.log(`RED  ${kind} (${count} texts), as ${line.slice(0, 600)}`);
console.log(`${found.length === 0 ? "ok  " : "RED "} ${all.length} texts, each in every place of a server's page: ${found.length} faults of ${kinds.size} kinds`);
process.exit(found.length === 0 ? 0 : 1);
