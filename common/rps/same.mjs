// common/rps: whether the three servers give the same page: Velt's two byte for byte, React's the same tree when a browser has read it. usage: node same.mjs <folder>
import { spawn } from "node:child_process";
import { until, withBrowser } from "../../scripts/web/browser.mjs";

const at = process.argv[2], PORT = 18095;
async function page(path, command, ...args) {
  const server = spawn(command, args, { env: { ...process.env, VELT_THREADS: "1" }, stdio: "ignore" });
  const get = () => fetch(`http://127.0.0.1:${PORT}${path}`).then((r) => (r.ok ? r.text() : ""), () => "");
  let text = "";
  try {
    await until("a page", async () => (text = await get()) !== "", 5000);
  } finally {
    server.kill();
    await new Promise((done) => server.on("exit", done));
  }
  return text;
}
/** In the browser: every element with its attributes, and every text. */
const trees = (pages) => pages.map((html) => {
  const out = [], walk = (n) => {
    let text = "";
    for (const c of [...n.childNodes, null]) {
      if (c?.nodeType === 3) text += c.data;
      if (c?.nodeType === 1 || c === null) { if (text !== "") out.push(text); text = ""; }
      if (c?.nodeType === 1) { out.push(`<${c.localName}${[...c.attributes].map((a) => ` ${a.name}=${a.value}`).sort().join("")}`); walk(c); out.push(">"); }
    }
  };
  walk(new DOMParser().parseFromString(html, "text/html"));
  return out;
});
for (const path of ["/", "/?q=%3Cb%3E%22"]) {
  const [shop, hand, react] = [await page(path, `${at}/shop`, PORT), await page(path, `${at}/hand`, PORT), await page(path, "node", `${at}/react.mjs`, PORT, "1")];
  if (shop !== hand) throw new Error(`${path}: by hand it is another page`);
  await withBrowser(at, { path: process.env.BROWSER, flags: ["--no-sandbox"] }, async (tab) => {
    const { result } = await tab.send("Runtime.evaluate", { expression: `(${trees})(${JSON.stringify([shop, react])})`, returnByValue: true });
    const [a, b] = result.value, i = a.findIndex((x, i) => x !== b[i]);
    if (i >= 0 || a.length !== b.length || a.length < 100) throw new Error(`${path}: React's is another page: ${b[i]} for ${a[i]}`);
    console.log(`${path}: the same page, ${a.length} elements, ends and texts; ${Buffer.byteLength(shop)} bytes, React's ${Buffer.byteLength(react)}`);
  });
}
process.exit(0);
