// web: runs one built Velt module in Chromium: test.mjs <folder> <browser> <seconds>.

import { Cannot, until, withBrowser } from "./browser.mjs";
import { linesOf } from "./heard-lines.mjs";

const [root, path, limitText = "60"] = process.argv.slice(2);
const limit = Number(limitText) * 1000;
const leaves = process.env.VELVET_WEB_LEAVE === "1";
// (A page that is left is gone then, and not kept for Back.)
const flags = leaves ? ["--disable-features=BackForwardCache"] : [];
let failed = false;
/** Servers that a page may meet, by a part of the file's name (files-browser.test.velt). Each asking is counted for the test. */
const asked = [];
/** Answers to addresses with `?held`, until a test lets them go (`Runner.release`). */
const held = [];
function odd(path, body, request, response) {
  // (The page of a packed app, which says which copy it is.)
  const variant = process.env.VELVET_WEB_VARIANT;
  const allows = process.env.VELVET_WEB_ALLOWS ? `<meta name="velvet.allows" content="${process.env.VELVET_WEB_ALLOWS}">` : "";
  if (path === "/" && variant) return void response.writeHead(200, { "content-type": "text/html" }).end(`${body}`.replace("<title>", `<meta name="velvet.variant" content="${variant}">${allows}<title>`)), true;
  // (A server that answers with its first page where there is nothing.)
  if (path === "/assets.json" && process.env.VELVET_WEB_NO_LIST === "1") return void response.writeHead(200, { "content-type": "text/html" }).end("<!doctype html>"), true;
  if (!path.startsWith("/assets/")) return false;
  if (request.url.endsWith("?held")) return void held.push(() => response.writeHead(200).end(body)), true;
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
  await withBrowser(root, { path, flags, odd, limit }, async ({ origin, send, evaluate, on }) => {
    on("Runtime.exceptionThrown", ({ exceptionDetails }) => {
      failed = true;
      console.error(exceptionDetails.exception?.description ?? "uncaught browser exception");
    });
    // What a test asks the browser itself for (`act` in test.velt): real input, another size, a permission. The answer goes back to it.
    on("Runtime.bindingCalled", async ({ payload }) => {
      const { id, method, params } = JSON.parse(payload);
      const own = {
        "Runner.release": async () => {
          // (The browser says that it loads before its question is here.)
          await until("a question that is held", () => held.length > 0, 5000);
          return { result: { value: held.splice(0).map((go) => go()).length } };
        },
        "Runner.asked": async () => ({ result: { value: asked.splice(0).join("; ") } }),
        "Runner.heard": async () => ({ result: { value: linesOf((await send("Accessibility.getFullAXTree")).nodes).join("\n") } }),
      }[method];
      const answer = await (own ? own() : send(method, params)).then((r) => ({ id, ok: true, value: JSON.stringify(r.result?.value ?? null) }),
        (error) => ({ id, ok: false, value: `${error instanceof Cannot ? "left out: " : ""}${error.message}` }));
      // (A page that is left meanwhile takes no answer: `ended` says so.)
      await evaluate(`velvetWebTest.answered(${JSON.stringify(answer)})`).catch(() => {});
    });
    await send("Runtime.enable");
    await send("Runtime.addBinding", { name: "velvetAct" });
    await send("Page.enable");
    await send("Page.bringToFront"); // it has the keyboard, as the tab somebody looks at
    await send("Page.navigate", { url: `${origin}/${process.env.VELVET_WEB_MESSAGES === "1" ? "?messages" : ""}` });
    await (leaves ? left(origin, send, evaluate) : ended(origin, send, evaluate));
  });
} catch (error) {
  console.error(error.stack ?? error);
  process.exitCode = 1;
}

/** The page is left while its program runs, which says so at its end (platform-leave.test.velt). */
async function left(origin, send, evaluate) {
  const said = (what) => until(what, () => evaluate(`sessionStorage.velvetSaid?.includes("${what}")`), limit);
  await said("READY");
  await send("Page.navigate", { url: `${origin}/elsewhere` });
  await until("another page", () => evaluate("location.pathname === '/elsewhere'"), limit);
  await said("LEFT");
  console.log("the page was left, and its program was told\ntest result: 1 passed; 0 failed");
}

/** The program ends by itself, and what it said is told. */
async function ended(origin, send, evaluate) {
  /** When the test's own page began, which tells it from any other, also of the same place. */
  let began = null;
  const how = await until("Velt program", async () => {
    const [at, now, done] = JSON.parse(await evaluate("JSON.stringify([location.origin, performance.timeOrigin, globalThis.velvetWebTest?.done])"));
    if (at === origin) began ??= now;
    return began !== null && now !== began ? "left" : done ? "done" : null;
  }, limit).catch(async (late) => {
    // How far it came. (One that never waits gives no answer to this either.)
    const said = await until("its output", () => evaluate("velvetWebTest.lines.join('')"), 2000).catch(() => "");
    console.log(said);
    throw late;
  });
  if (how === "left") {
    // A test that went back further than it had come, or a link that the browser followed by itself: the program is gone, and would be waited for until the deadline. What it
    // had said is still there for a page of the same place.
    await send("Page.navigate", { url: `${origin}/elsewhere` });
    console.log(await until("its output", () => evaluate("location.pathname === '/elsewhere' && (sessionStorage.velvetSaid || ' ')"), 5000));
    throw new Error("web-test: a test left the page, and its program with it");
  }
  const state = JSON.parse(await evaluate("JSON.stringify({ done: velvetWebTest.done, exit: velvetWebTest.exit, error: velvetWebTest.error, lines: velvetWebTest.lines })"));
  console.log(state.lines.join(""));
  if (process.env.VELVET_TEST_RESULT === "1" && !state.lines.some((line) => line.includes("test result:"))) {
    throw new Error("web-test: no test result");
  }
  if (failed || state.error || state.exit !== 0) process.exitCode = 1;
}
