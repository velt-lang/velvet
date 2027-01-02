// shop: the way through it in a browser, as somebody goes who has no script: come in, search, put two books into the basket. It starts the shop's
// program on a port of its own. In the shop's folder: velt build -o ./shop-server, then node tools/way.mjs ./shop-server.
// $BROWSER: the Chromium to use. $BROWSER_FLAGS: what it needs besides, where it needs something ("--no-sandbox" in a container that can't have one).

import { spawn } from "node:child_process";
import { createServer } from "node:net";
import { resolve } from "node:path";
import { Cannot, until, withBrowser } from "../../../scripts/web/browser.mjs";

const [program] = process.argv.slice(2);
if (!program) throw new Error("usage: node tools/way.mjs ./shop-server");

/** A port that nobody has now. */
const free = () => new Promise((done) => {
  const asks = createServer().listen(0, "127.0.0.1", () => {
    const { port } = asks.address();
    asks.close(() => done(port));
  });
});
const port = await free(), shop = `http://127.0.0.1:${port}`;
// (By its path: a bare name would be looked for among the system's programs, and not be the one that was just built.)
const server = spawn(resolve(program), [], { env: { ...process.env, PORT: String(port) }, stdio: ["ignore", "ignore", "inherit"] });
let ended = false, red = 0;
server.on("exit", () => { ended = true; });

const must = (seen, wanted, what) => {
  if (JSON.stringify(seen) === JSON.stringify(wanted)) return console.log(`ok   ${what}`);
  red++;
  console.log(`RED  ${what}\n     seen ${JSON.stringify(seen)}, wanted ${JSON.stringify(wanted)}`);
};

try {
  await until("the shop to listen", async () => {
    if (ended) throw new Error("the shop's program has ended");
    return (await fetch(shop)).ok;
  }, 10000);
  // No script of any kind runs in the page, but where it says so: what works here works for everybody. (Some browsers are told that only when they start: so each has its own.)
  const visit = (scripts, go) => withBrowser(".", { path: process.env.BROWSER, flags: (process.env.BROWSER_FLAGS ?? "").split(" ").filter((f) => f !== ""), scripts }, async (tab) => {
    await tab.send("Page.enable");
    const ask = (code) => tab.evaluate(code);
    /** Until the page is at `path` (with its query) and has loaded. */
    const at = (path) => until(`the page ${path}`, () => ask(`document.readyState === "complete" && location.pathname + location.search === ${JSON.stringify(path)}`), 5000);
    const basket = () => ask(`document.querySelector("#basket").textContent`);
    const rows = (of) => ask(`[...document.querySelectorAll(${JSON.stringify(of)})].map((e) => e.textContent.trim().replace(/\\s+/g, " "))`);
    /** A press on what `selector` finds, as a form's button or a link takes it. */
    const press = (selector) => ask(`document.querySelector(${JSON.stringify(selector)}).click()`);

    await go({ tab, ask, at, basket, rows, press });
  });

  await visit(false, async ({ tab, ask, at, basket, rows, press }) => {
    await tab.send("Page.navigate", { url: `${shop}/` });
    await at("/");
    must([(await rows("#books li")).length, await basket()], [5, "Basket (0)"], "come in: five books, and an empty basket");
    // What only the stylesheet does: had the shell lost its link, or the server its file, the frame's head would be a block.
    must(await ask(`getComputedStyle(document.querySelector(".shop > header")).display`), "flex", "the stylesheet has come, and is at work");

    await ask(`document.querySelector("input[name=q]").value = "butler"`);
    await press("form[role=search] button");
    await at("/?q=butler");
    must(await rows("#books li a"), ["Kindred", "Dawn"], "search: the form alone finds two");

    await press("#books li a");
    await at("/books/kindred");
    // What readers said comes after the page, and the few lines that the server sends with it put it in its place: no script of the app.
    // (2027-01-01, a gap, L3: with scripts off it stays where it came, and the page goes on saying "…".)
    must([await rows("#reviews li b"), await rows("#reviews .waits")], [[], ["…"]], "one book, no script at all: the book is there, and what readers said waits");
  });

  await visit(true, async ({ tab, rows }) => {
    await tab.send("Page.navigate", { url: `${shop}/books/kindred` });
    await until("what readers said", async () => (await rows("#reviews li b")).length > 0, 5000);
    must(await rows("#reviews li b"), ["Ann", "<Bo>"], "one book, with the server's own lines: what readers said is in its place");
  });

  await visit(false, async ({ tab, ask, at, basket, rows, press }) => {
    await tab.send("Page.navigate", { url: `${shop}/books/kindred` });
    await until("the book once more", () => ask(`document.readyState === "complete" && document.querySelector("article form button") !== null`), 5000);

    await press("article form button");
    await at("/basket");
    must([await basket(), await rows("#total")], ["Basket (1)", ["Total 12.90"]], "into the basket: the form leads there, and the browser keeps it");

    await tab.send("Page.navigate", { url: `${shop}/books/solaris` });
    await at("/books/solaris");
    await press("article form button");
    await at("/basket");
    await press("#lines li form button[value='1']");
    await until("one more of the first", async () => (await basket()) === "Basket (3)", 5000);
    must([await basket(), await rows("#total"), (await rows("#lines li")).length], ["Basket (3)", ["Total 35.70"], 2], "a second book, and one more of the first: two lines, three books");

    await press("#lines li:nth-child(2) form button[value='-1']");
    await until("the second line to go", async () => (await rows("#lines li")).length === 1, 5000);
    must([await basket(), await rows("#total")], ["Basket (2)", ["Total 25.80"]], "fewer of the second: its line goes with its last");

    // The order, still without a script: a form that is wrong comes back with what was wrong and what was typed; right, it leads to the thanks.
    await press("#to-order");
    await at("/order");
    const fill = (name, text) => ask(`document.querySelector("#order [name=${name}]").value = ${JSON.stringify(text)}`);
    await fill("email", "ann@example.org");
    await fill("city", "Lund");
    await ask(`document.querySelector("#order [name=gift]").checked = true`);
    await press("#order button[type=submit]");
    await until("the order's page again", async () => (await rows("#order .wrong")).length > 0, 5000);
    must([await rows("#order .wrong"), await ask(`[document.querySelector("#order [name=city]").value, document.querySelector("#order [name=gift]").checked]`), await basket()],
      [["A name, please.", "A street, to send it to."], ["Lund", true], "Basket (2)"], "an order with two things missing: said beside their fields, what was typed is there, the basket too");
    await fill("name", "Ann Lee");
    await fill("street", "1 Road");
    await press("#order button[type=submit]");
    await until("the thanks", () => ask(`location.pathname.startsWith("/thanks/") && document.readyState === "complete"`), 5000);
    must([(await rows("#number"))[0].startsWith("Your order is "), await basket()], [true, "Basket (0)"], "the order is taken: thanks with its number, and the basket is empty");

    // On a narrow screen, with the longest title and its two buttons in one line: the line wraps, and nothing is wider than the screen.
    await tab.send("Emulation.setDeviceMetricsOverride", { width: 320, height: 640, deviceScaleFactor: 1, mobile: true });
    await tab.send("Page.navigate", { url: `${shop}/books/the-dispossessed` });
    await at("/books/the-dispossessed");
    await press("article form button");
    await at("/basket");
    must(await ask(`[innerWidth, document.documentElement.scrollWidth <= innerWidth, [...document.querySelectorAll("#lines li")].every((li) => li.getBoundingClientRect().right <= innerWidth)]`), [320, true, true], "a narrow screen: the basket's lines wrap, and nothing reaches past it");
  });
} catch (error) {
  // (Of another browser than Chromium: its driver can't do the rest.)
  if (!(error instanceof Cannot)) throw error;
  console.log(`left out from here on: ${error.message}`);
} finally {
  if (server.pid > 1 && !ended) server.kill();
}
console.log(`the way through the shop: ${red === 0 ? "green" : `${red} red`}`);
process.exit(red === 0 ? 0 : 1);
