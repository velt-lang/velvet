// web: runs one built Velt module in Chromium: test.mjs <folder> <browser> <seconds>.

import { until, withBrowser } from "./browser.mjs";

const [root, path, limitText = "60"] = process.argv.slice(2);
const limit = Number(limitText) * 1000;
const leaves = process.env.VELVET_WEB_LEAVE === "1";
// (A page that is left is gone then, and not kept for Back.)
const flags = leaves ? ["--disable-features=BackForwardCache"] : [];
let failed = false;
/** Servers that a page may meet, by a part of the file's name (files-browser.test.velt). Each asking is counted for the test. */
const asked = [];
function odd(path, body, request, response) {
  // (A server that answers with its first page where there is nothing.)
  if (path === "/assets.json" && process.env.VELVET_WEB_NO_LIST === "1") return void response.writeHead(200, { "content-type": "text/html" }).end("<!doctype html>"), true;
  if (!path.startsWith("/assets/")) return false;
  asked.push(`${path.slice(8)} ${request.headers.range ?? "whole"}`);
  if (path.includes("no-pieces") && !path.includes("grown")) return void response.writeHead(200).end(body), true;
  if (path.includes("slow")) return void setTimeout(() => response.writeHead(200).end(body), 300), true;
  if (path.includes("refused")) return void response.writeHead(403).end(), true;
  if (path.includes("broken")) return void response.writeHead(500).end(), true;
  if (path.includes("grown")) {
    const now = Buffer.concat([Buffer.from("new "), body]);
    const [, from, to] = /^bytes=(\d+)-(\d+)$/.exec(path.includes("no-pieces") ? "" : request.headers.range ?? "") ?? [];
    if (from === undefined) return void response.writeHead(200).end(now), true;
    return void response.writeHead(206, { "content-range": `bytes ${from}-${to}/${now.length}` }).end(now.subarray(Number(from), Number(to) + 1)), true;
  }
  if (path.includes("shrunk")) return void response.writeHead(416, { "content-range": "bytes */10" }).end(), true;
  if (path.includes("cut")) {
    response.writeHead(200, { "content-length": body.length });
    response.write(body.subarray(0, 10), () => response.destroy());
    return true;
  }
  return false;
}

try {
  await withBrowser(root, { path, flags, odd }, async ({ origin, send, evaluate, on }) => {
    on("Runtime.exceptionThrown", ({ exceptionDetails }) => {
      failed = true;
      console.error(exceptionDetails.exception?.description ?? "uncaught browser exception");
    });
    // What a test asks the browser itself for (`act` in test.velt): real input, another size, a permission. The answer goes back to it.
    on("Runtime.bindingCalled", async ({ payload }) => {
      const { id, method, params } = JSON.parse(payload);
      const answer = await (method === "Runner.asked" ? Promise.resolve({ result: { value: asked.splice(0).join("; ") } }) : send(method, params)).then((r) => ({ id, ok: true, value: JSON.stringify(r.result?.value ?? null) }),
        (error) => ({ id, ok: false, value: `${error.message}` }));
      await evaluate(`velvetWebTest.answered(${JSON.stringify(answer)})`);
    });
    await send("Runtime.enable");
    await send("Runtime.addBinding", { name: "velvetAct" });
    await send("Page.enable");
    await send("Page.bringToFront"); // it has the keyboard, as the tab somebody looks at
    await send("Page.navigate", { url: `${origin}/${process.env.VELVET_WEB_MODE ? `?${process.env.VELVET_WEB_MODE}` : ""}` });
    await (leaves ? left(origin, send, evaluate) : ended(evaluate));
  });
} catch (error) {
  console.error(error.stack ?? error);
  process.exitCode = 1;
}

/** The page is left while its program runs, which says so at its end (platform-leave.test.velt), or said what is to be kept then (core-leave.test.velt). */
async function left(origin, send, evaluate) {
  const said = (what) => until(what, () => evaluate(`sessionStorage.velvetSaid?.includes("${what}")`), limit);
  await said("READY");
  await send("Page.navigate", { url: `${origin}/elsewhere` });
  await until("another page", () => evaluate("location.pathname === '/elsewhere'"), limit);
  const wants = await evaluate(`/^WANTS (.*)$/m.exec(sessionStorage.velvetSaid)?.[1]`);
  if (wants === undefined) await said("LEFT");
  else await until(`${wants} in the page's storage`, () => evaluate(`Object.values(localStorage).some((text) => text.includes(${JSON.stringify(wants)}))`), 3000);
  console.log("the page was left, and its program was told\ntest result: 1 passed; 0 failed");
}

/** The program ends by itself, and what it said is told. */
async function ended(evaluate) {
  await until("Velt program", async () => evaluate("globalThis.velvetWebTest?.done"), limit).catch(async (late) => {
    // How far it came. (One that never waits gives no answer to this either.)
    const said = await until("its output", () => evaluate("velvetWebTest.lines.join('')"), 2000).catch(() => "");
    console.log(said);
    throw late;
  });
  const state = JSON.parse(await evaluate("JSON.stringify({ done: velvetWebTest.done, exit: velvetWebTest.exit, error: velvetWebTest.error, lines: velvetWebTest.lines })"));
  console.log(state.lines.join(""));
  if (process.env.VELVET_TEST_RESULT === "1" && !state.lines.some((line) => line.includes("test result:"))) {
    throw new Error("web-test: no test result");
  }
  if (failed || state.error || state.exit !== 0) process.exitCode = 1;
}
