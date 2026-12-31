// common: talks to a server's program, which writes the common apps as HTML. It is told lines and answers with lines, both JSON, so that it needs no
// network:   {"do":"page","id":1,"app":"late"}   {"do":"answer","id":1,"key":"book-1","text":"…"}   {"do":"refuse", …}
// It says    {"id":1,"part":"<div id=\"app\">…"}  as often as it has something, {"id":1,"said":[…]} once the first part is out, {"id":1,"end":true}, and before
// that {"id":1,"failed":"…"} when the page could not be written.

import { spawn } from "node:child_process";
import { createInterface } from "node:readline";

/** Starts `program`. */
export async function startServer(program) {
  const child = spawn(program, [], { stdio: ["pipe", "pipe", "inherit"] });
  const pages = new Map(), newest = new Map();
  let next = 0;
  createInterface({ input: child.stdout }).on("line", (line) => {
    if (!line.startsWith("{")) return console.error(`the server's program says: ${line}`);
    const { id, part, said, open, failed, end } = JSON.parse(line), p = pages.get(id);
    if (p === undefined) return;
    if (failed !== undefined) p.write(`<div id="app">the server failed: ${failed.replace(/</g, "&lt;")}</div>`);
    if (part !== undefined) p.write(part);
    if (said !== undefined) p.said.push(...said);
    if (open !== undefined) p.open = new Set(open);
    if (end) {
      p.ended = true;
      p.done();
    }
  });
  const tell = (line) => child.stdin.write(`${JSON.stringify(line)}\n`);
  return {
    /** Asks for the page of `app`: `write` gets its parts, `done` is called at its end. */
    page(app, write, done) {
      const id = ++next;
      pages.set(id, { write, done, said: [], open: new Set(), ended: false });
      newest.set(app, id);
      tell({ do: "page", id, app });
    },
    /** What the newest page of `app` said since it was asked last. */
    said: (app) => pages.get(newest.get(app))?.said.splice(0) ?? [],
    /** Whether that page still waits for this question, which is answered then. */
    answer(app, { verb, id: key, text }) {
      const id = newest.get(app), p = pages.get(id);
      if (p === undefined || p.ended || !p.open.delete(key)) return false;
      tell({ do: verb, id, key, text });
      return true;
    },
    stop: () => child.kill(),
  };
}
