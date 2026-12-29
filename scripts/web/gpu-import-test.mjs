// Compare the browser native adapter's exported C-shaped imports with gpu.h.
import { readFileSync } from "node:fs";
import { join } from "node:path";

const root = process.argv[2] ?? process.cwd();
const header = readFileSync(join(root, "packages/gpu/native/gpu.h"), "utf8")
  .replace(/\/\*[\s\S]*?\*\//g, "").replace(/\/\/.*$/gm, "");
// The file that gpu imports in a browser, and the parts that it hands on: what it doesn't name counts as missing.
const folder = join(root, "packages/gpu/src");
const whole = readFileSync(join(folder, "native_web.velt"), "utf8");
const parts = [...whole.matchAll(/^export .* from "(\.\/web\/[a-z]+)";$/gm)].map((match) => match[1]);
const web = [whole, ...parts.map((part) => readFileSync(join(folder, `${part}.velt`), "utf8"))].join("\n");
const c = new Map(functions(header, /\b(vgpu_[A-Za-z0-9_]+)\s*\(([\s\S]*?)\)\s*;/g).map(({ name, args }) => [name, args]));
const browser = functions(web, /export\s+unsafe\s+function\s+(vgpu_[A-Za-z0-9_]+(?:\$[A-Za-z0-9_]+)?)\s*\(([\s\S]*?)\)\s*[:{]/g);
const leftOut = new Map([
  ["vgpu_pipeline_new", "browser uses the supported asynchronous job path"],
  ["vgpu_test_remove", "native-only device removal test hook"],
  ["vgpu_test_no_adapter", "browser-only adapter failure test hook"],
  ["vgpu_test_held", "browser-only memory accounting test hook"],
  ["vgpu_test_surface", "browser-only canvas test hook"],
]);
const errors = [];
if (c.size < 80) errors.push(`gpu.h: only found ${c.size} functions`);
for (const [name, args] of c) {
  if (leftOut.has(name)) continue;
  const found = browser.filter((entry) => entry.name === name || entry.name.startsWith(`${name}$`));
  if (found.length === 0) errors.push(`${name}: missing from native_web.velt and its parts`);
  else if (!found.some((entry) => entry.args === args)) errors.push(`${name}: expected ${args} arguments, got ${found.map((entry) => entry.args).join(", ")}`);
}
for (const entry of browser) if (!leftOut.has(entry.name) && !c.has(entry.name) && !c.has(entry.name.replace(/\$[^$]+$/, ""))) {
  errors.push(`${entry.name}: not declared by gpu.h`);
}
const host = [...web.matchAll(/declare\s+host\("velvet:gpu"\)\s+(?:async\s+)?function\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(([\s\S]*?)\)/g)]
  .map((match) => match[1]);
const js = readFileSync(join(root, "packages/gpu/src/web/gpu.mjs"), "utf8");
const imports = new Set(host.filter((name) => new RegExp(`\\b${name}\\s*(?::|\\()`).test(js)));
for (const match of js.matchAll(/gpu_test_[A-Za-z0-9_]+/g)) imports.add(match[0]);
for (const name of host) if (!imports.has(name)) errors.push(`${name}: missing from gpu.mjs imports`);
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
