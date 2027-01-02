// castle-fall: the entry of the worker: starts the program that lies beside it. (A page does that for an app with a canvas: velvet/wasm's page.mjs.)

import { Deferred, loadVelt } from "./velt_web.mjs";
import { modules } from "./velt_modules.mjs";

let rt = null;
const host = { port: self, Deferred, memory: () => rt.memory };
const imports = Object.fromEntries(Object.entries(modules).map(([name, make]) => [name, make(host)]));
const code = await WebAssembly.compileStreaming(fetch(new URL("program.wasm", import.meta.url)));
rt = await loadVelt(code, { imports });
rt.enter(() => rt.exports.velt_start());
