// common: every step of every app as it is read by steps.mjs, one line of JSON each, to be compared with dump.velt.
import { readdirSync, readFileSync } from "node:fs";
import { steps } from "./steps.mjs";
const folder = new URL("../apps/", import.meta.url);
for (const f of readdirSync(folder).filter((f) => f.endsWith(".steps")).sort()) for (const s of steps(readFileSync(new URL(f, folder), "utf8"), f)) {
  console.log(JSON.stringify([f, s.at, s.words, s.deeds.map((d) => [d.verb, d.id ?? "", d.text ?? ""]), s.tree, s.said.map((x) => [x.sign, x.line]), s.last]));
}
