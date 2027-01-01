// common: the two sizes of a page's script that have a budget, in bytes with gzip, without the minute of times that page.mjs takes: for somebody who trims
// a file that a page shares. usage: COMMON_NODE=target/common/node node sizes.mjs <folder of the framework's half for a page> <a folder to work in>

import { resolve } from "node:path";
import { bundle } from "../page/bundle.mjs";
import { fileURLToPath } from "node:url";

const [ui, work] = process.argv.slice(2).map((p) => resolve(p));
const folder = fileURLToPath(new URL("./", import.meta.url));
const start = (from) => `import { start } from "velvet"; import { App } from "${from}"; start(App, document.getElementById("app"));`;
const size = async (from, name) => (await bundle({ contents: start(from), folder, ui, outfile: `${work}/${name}.js` })).gzip;
const [counter, routed, unrouted] = await Promise.all([size("../apps/counter.tsx", "hello"), size("./routed.tsx", "routed"), size("./unrouted.tsx", "unrouted")]);
console.log(`page script ${counter}, router script ${routed - unrouted}`);
