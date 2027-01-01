// web: shelf-script.mjs <folder to fill>: the files that apps/shelf hands out, with the page's script among them: its stylesheet as it is, and shelf.js made
// of page/start.ts by the stand-in for what Velt will make of the same sources (common/page/bundle.mjs). $COMMON_NODE: as there. Says the script's size, also as a line for scripts/budgets.sh.

import { copyFileSync, mkdirSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { bundle } from "../../common/page/bundle.mjs";

const to = resolve(process.argv[2]);
const app = fileURLToPath(new URL("../../apps/shelf/", import.meta.url));
const ui = fileURLToPath(new URL("../../packages/web/browser", import.meta.url));
mkdirSync(to, { recursive: true });
copyFileSync(`${app}public/shelf.css`, `${to}/shelf.css`);
// (What somebody typed before the script came is kept by "ui/begun", which a page's script has first.)
const { bytes, gzip } = await bundle({ contents: 'import "ui/begun"; import "./start.ts";', folder: `${app}page`, ui, outfile: `${to}/shelf.js` });
console.log(`the shelf's script: ${bytes} bytes, ${gzip} with gzip`);
// (For common/bench/budgets.mjs, which reads lines of JSON.)
console.log(JSON.stringify({ "shelf script KB": [gzip / 1000, null] }));
