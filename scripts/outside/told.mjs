// outside: told.mjs <an installed app's folder> <file>: writes what a coming Velt tells a package's command that it starts (`VELT_TOOL_INFO`,
// packages/app/src/installed.velt), from the lock and the record that `velt install` leaves: which packages there are, where each lies and who asks for it.
// It goes once the pinned Velt starts such commands itself.
import { execFileSync } from "node:child_process";
import { readdirSync, readFileSync, writeFileSync } from "node:fs";
import { join, resolve } from "node:path";

const [app, file] = process.argv.slice(2).map((path) => resolve(path));
const built = join(app, "target/velt");
const record = readdirSync(built).find((name) => /^install-.*\.json$/.test(name));
const { packages } = JSON.parse(readFileSync(join(built, record), "utf8"));
const locked = JSON.parse(readFileSync(join(app, "velt.lock.json"), "utf8")).packages;
const manifest = readFileSync(join(app, "package.velt"), "utf8");
/** The names in the record `field` of package.velt, which has no braces of its own here. */
const named = (field) => [...(new RegExp(`\\b${field}: \\{([^}]*)\\}`).exec(manifest)?.[1] ?? "").matchAll(/"([^"]+)":/g)].map(([, name]) => name);
const [needed, tests] = [named("dependencies"), named("devDependencies")];
const all = locked.map(({ name }) => ({
  name,
  dir: resolve(app, packages.find((one) => one.name === name).root),
  direct: needed.includes(name) || tests.includes(name),
  dev: !needed.includes(name) && tests.includes(name),
  through: locked.filter((one) => one.dependencies?.includes(name)).map((one) => one.name),
}));
// (Git Bash names it by a path of its own, which nothing but a shell of its kind can start.)
const velt = execFileSync("bash", ["-c", 'v=$(command -v velt); cygpath -m "$v" 2> /dev/null || echo "$v"'], { encoding: "utf8" }).trim();
writeFileSync(file, JSON.stringify({ format: 1, velt, project: app, packages: all }, null, 2));
