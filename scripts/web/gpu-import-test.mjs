// Compare the browser native adapter's exported C-shaped imports with gpu.h.
import { readFileSync } from "node:fs";
import { join } from "node:path";

const root = process.argv[2] ?? process.cwd();
const header = readFileSync(join(root, "packages/gpu/native/gpu.h"), "utf8")
  .replace(/\/\*[\s\S]*?\*\//g, "").replace(/\/\/.*$/gm, "");
const web = readFileSync(join(root, "packages/gpu/src/native_web.velt"), "utf8");
const c = new Map(functions(header, /\b(vgpu_[A-Za-z0-9_]+)\s*\(([\s\S]*?)\)\s*;/g).map(({ name, args }) => [name, args]));
const browser = functions(web, /export\s+unsafe\s+function\s+(vgpu_[A-Za-z0-9_]+(?:\$[A-Za-z0-9_]+)?)\s*\(([\s\S]*?)\)\s*[:{]/g);
const leftOut = new Map([
  ["vgpu_pipeline_new", "browser uses the supported asynchronous job path"],
  ["vgpu_test_remove", "native-only device removal test hook"],
]);
const errors = [];
if (c.size < 80) errors.push(`gpu.h: only found ${c.size} functions`);
for (const [name, args] of c) {
  if (leftOut.has(name)) continue;
  const found = browser.filter((entry) => entry.name === name || entry.name.startsWith(`${name}$`));
  if (found.length === 0) errors.push(`${name}: missing from native_web.velt`);
  else if (!found.some((entry) => entry.args === args)) errors.push(`${name}: expected ${args} arguments, got ${found.map((entry) => entry.args).join(", ")}`);
}
for (const entry of browser) if (!c.has(entry.name) && !c.has(entry.name.replace(/\$[^$]+$/, ""))) {
  errors.push(`${entry.name}: not declared by gpu.h`);
}
const host = [...web.matchAll(/declare\s+host\("velvet:gpu"\)\s+(?:async\s+)?function\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(([\s\S]*?)\)/g)]
  .map((match) => match[1]);
const js = readFileSync(join(root, "packages/gpu/src/web/gpu.mjs"), "utf8");
const imports = new Set([...js.matchAll(/^ {4}(?! )(?:async\s+)?([A-Za-z_][A-Za-z0-9_]*)\s*(?::|\()/gm)].map((match) => match[1]));
for (const name of ["if", "set", "into", "read", "compare", "shows"]) imports.delete(name);
for (const name of ["gpu_test_layer", "gpu_test_least", "gpu_test_ghost", "gpu_test_ghost_read", "gpu_test_opaque", "gpu_test_gives_up"]) imports.add(name);
for (const name of host) if (!imports.has(name)) errors.push(`${name}: missing from gpu.mjs imports`);
for (const name of imports) if (!host.includes(name)) errors.push(`${name}: not requested by native_web.velt`);
if (errors.length) {
  console.error(errors.join("\n"));
  process.exitCode = 1;
} else console.log(`gpu import contract: ${c.size - leftOut.size} header names, ${browser.length} exports, ${host.length} host calls, ${leftOut.size} left out`);

function functions(source, pattern) {
  const found = [];
  for (const match of source.matchAll(pattern)) found.push({ name: match[1], args: count(match[2]) });
  return found;
}

function count(args) {
  return args.trim() === "" || args.trim() === "void" ? 0 : args.split(",").filter((part) => part.trim() !== "").length;
}
