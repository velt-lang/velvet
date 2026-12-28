// Compare the browser native adapter's exported C-shaped imports with gpu.h.
import { readFileSync } from "node:fs";
import { join } from "node:path";

const root = process.argv[2] ?? process.cwd();
const header = readFileSync(join(root, "packages/gpu/native/gpu.h"), "utf8")
  .replace(/\/\*[\s\S]*?\*\//g, "").replace(/\/\/.*$/gm, "");
const web = readFileSync(join(root, "packages/gpu/src/native_web.velt"), "utf8");
const c = functions(header, /\b(vgpu_[A-Za-z0-9_]+)\s*\(([\s\S]*?)\)\s*;/g);
const browser = functions(web, /export\s+unsafe\s+function\s+(vgpu_[A-Za-z0-9_]+(?:\$[A-Za-z0-9_]+)?)\s*\(([\s\S]*?)\)\s*[:{]/g);
const leftOut = new Set(["vgpu_pipeline_new", "vgpu_test_remove"]);
const errors = [];
for (const [name, args] of c) {
  if (leftOut.has(name)) continue;
  if (!browser.has(name)) errors.push(`${name}: missing from native_web.velt`);
  else if (browser.get(name) !== args) errors.push(`${name}: expected ${args} arguments, got ${browser.get(name)}`);
}
for (const name of browser.keys()) if (!c.has(name)) errors.push(`${name}: not declared by gpu.h`);
if (errors.length) {
  console.error(errors.join("\n"));
  process.exitCode = 1;
} else console.log(`gpu import contract: ${c.size - leftOut.size} names, ${leftOut.size} left out`);

function functions(source, pattern) {
  const found = new Map();
  for (const match of source.matchAll(pattern)) {
    const name = match[1].replace(/\$[^$]+$/, "");
    found.set(name, count(match[2]));
  }
  return found;
}

function count(args) {
  return args.trim() === "" || args.trim() === "void" ? 0 : args.split(",").filter((part) => part.trim() !== "").length;
}
