// web: what a page of ours shows in a browser that has no WebGPU from the start: a sentence, and nothing that doesn't work. (hello-steps.mjs takes it away in a browser that has it.)
// usage: BROWSER=firefox|webkit node scripts/web/no-webgpu.mjs <the page's folder, as scripts/web-app.sh makes it>. On Linux neither has it.

import { until, withBrowser } from "./browser.mjs";

const [folder] = process.argv.slice(2), path = process.env.BROWSER;
if (!folder) throw new Error("usage: no-webgpu.mjs <the page's folder>");
let red = 0;
const check = (what, ok) => { console.log(`${ok ? "ok  " : "RED "} ${what}`); if (!ok) red++; };

await withBrowser(folder, { path, limit: 20000 }, async (tab) => {
  const threw = [];
  tab.on("Runtime.exceptionThrown", ({ exceptionDetails: e }) => threw.push(e.exception?.description ?? e.text));
  await tab.send("Runtime.enable");
  await tab.send("Page.navigate", { url: `${tab.origin}/` });
  await until("a sentence in place of the app", () => tab.evaluate("document.querySelector('#app')?.hidden"), 20000);
  const [gpu, says, role, bar] = await tab.evaluate("[typeof navigator.gpu, document.querySelector('#says').innerText, document.querySelector('#says').getAttribute('role'), document.querySelector('#loaded')?.offsetWidth ?? 0]");
  check("this browser has none", gpu === "undefined");
  check(`the page says so: ${says}`, says.includes("draws with WebGPU, which this browser doesn't give it"));
  check("  and what helps on an iPad", says.includes("iPad has it from version 26 of its system"));
  check("  where a screen reader hears it", role === "status" || role === "alert");
  check("  and nothing goes on loading", bar === 0);
  check(`nothing was thrown past it: ${threw.join("; ") || "none"}`, threw.length === 0);
});
process.exit(red === 0 ? 0 : 1);
