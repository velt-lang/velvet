// web: cabins-script.mjs <folder to fill>: the files that apps/cabins hands out, with the page's script among them, made by the stand-in for what Velt will make
// of the same sources (common/page/bundle.mjs). $COMMON_NODE: as there. Says the script's size.

import { cpSync, mkdirSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { bundle } from "../../common/page/bundle.mjs";

const to = resolve(process.argv[2]);
const app = fileURLToPath(new URL("../../apps/cabins/", import.meta.url));
const ui = fileURLToPath(new URL("../../packages/web/browser", import.meta.url));
mkdirSync(to, { recursive: true });
cpSync(`${app}public`, to, { recursive: true });
const { bytes, gzip } = await bundle({ contents: 'import "ui/begun"; import "./start.ts";', folder: `${app}page`, ui, outfile: `${to}/cabins.js` });
console.log(`the cabins' script: ${bytes} bytes, ${gzip} with gzip`);
