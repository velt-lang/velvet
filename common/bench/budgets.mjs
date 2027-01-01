// common: reads what the measurements print (lines of JSON) and says what is over ../budgets.txt. usage: … | node budgets.mjs

import { readFileSync } from "node:fs";

const seen = Object.assign({}, ...readFileSync(0, "utf8").split("\n").filter((l) => l.startsWith("{")).map((l) => JSON.parse(l)));
let red = 0;
const show = (n) => (n >= 1000 ? Math.round(n).toLocaleString("en") : String(Math.round(n * 100) / 100));
for (const line of readFileSync(new URL("../budgets.txt", import.meta.url), "utf8").split("\n")) {
  if (line === "" || line.startsWith("#")) continue;
  const [what, most, aim, unit] = line.split(" | "), got = seen[what];
  if (got === undefined) continue;
  delete seen[what];
  // (What it is compared with is the same by hand, or what the third one says.)
  const [ours, hand, than = "by hand"] = got;
  // A gain: to be more, not less. Where the same by hand gains little either, the machine was busy or has too few cores, and it says nothing of ours.
  const least = /^at least x ([\d.]+)$/.exec(most);
  if (least) {
    const limit = least[1] * hand, said = `${show(ours)}, at least ${show(limit)}; by hand ${show(hand)}, ${unit}`;
    if (hand < 2.5) console.log(`LEFT OUT ${what}: not measured, the machine is busy or has too few cores (${said})`);
    else {
      if (ours < limit) red++;
      console.log(`${ours < limit ? "RED " : "ok  "} ${what.padEnd(33)} ${said}`);
    }
    continue;
  }
  const worth = (text) => {
    const m = /^x ([\d.]+)(?: \+ ([\d.]+))?$/.exec(text), n = m ? m[1] * hand + Number(m[2] ?? 0) : Number(text);
    if (Number.isNaN(n)) throw new Error(`budgets.txt: what is "${text}"?`);
    return n;
  };
  const limit = worth(most), goal = aim.trim() === "" ? "" : ours > worth(aim) ? `, for 0.7.0 ${show(worth(aim))}: not yet` : ", as wanted for 0.7.0";
  const over = ours > limit;
  if (over) red++;
  console.log(`${over ? "RED " : "ok  "} ${what.padEnd(33)} ${show(ours).padStart(11)} of ${show(limit).padStart(11)}  ${hand === null ? "" : `${(ours / hand).toFixed(2)} times ${than}, `}${unit}${goal}`);
}
for (const what of Object.keys(seen)) {
  red++;
  console.log(`RED  ${what}: measured, and not in common/budgets.txt`);
}
process.exit(red === 0 ? 0 : 1);
