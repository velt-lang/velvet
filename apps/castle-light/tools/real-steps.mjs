// castle-light with the castle that falls by itself (tools/page.sh makes that page), in Chromium: as page-steps.mjs. A ball comes down on the tall tower: the
// stones fly, the page goes on meanwhile, and the button builds all up again.
import { until } from "../../../scripts/web/browser.mjs";

const [W, H, LIMIT] = [640, 400, Number(process.env.LIMIT ?? 60) * 1000];

export default async function real(hand) {
  const { tab } = hand;
  const line = () => tab.evaluate("document.querySelector('div[style*=monospace]').textContent");
  /** Of the last step that came; the line in the corner is renewed too seldom for that. */
  const awake = () => tab.evaluate("globalThis.awake ?? -1");
  await tab.send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: 1, mobile: false });
  // (When each step comes while the ball alone moves: the line in the corner says it too seldom.)
  await hand.open(`globalThis.came = []; globalThis.steps = 0; Object.defineProperty(document, "hidden", { get: () => globalThis.away ?? false }); const Ordinary = Worker; globalThis.Worker = class extends Ordinary {
    constructor(...all) { super(...all); this.addEventListener("message", ({ data }) => data.threads ? void (globalThis.threads = data.threads) : (steps += 1, globalThis.awake = data.awake, globalThis.most = Math.max(globalThis.most ?? 0, data.awake), data.awake === 1 && came.push(performance.now()))); }
    postMessage(order) { super.postMessage(order); globalThis.pace = order[0] === 3 ? order[1] : globalThis.pace; } };`);
  await until("the castle", async () => (await hand.look(0, 0, 0, 0)).colours > 1000, LIMIT);
  // (VELVET_WEB_THREADS=1: the server sends the headers without which a browser shares no memory among workers.)
  const threads = await until("the program beside the page", () => tab.evaluate("globalThis.threads"), LIMIT);
  const may = process.env.VELVET_WEB_THREADS === "1" ? Math.max(Math.min((await tab.evaluate("navigator.hardwareConcurrency")) - 1, 4), 1) : 1;
  hand.check(`${threads} of ${may} threads take part in a step`, threads === may);
  // Slow motion, while the ball alone is in the air: five times as long from step to step as in life.
  const aim = [W * 0.36, H * 0.5];
  hand.check("no button is where the ball is thrown", await tab.evaluate(`document.elementFromPoint(${aim}).tagName === "CANVAS"`));
  const slow = () => tab.evaluate("document.querySelectorAll('button')[1].click()");
  await slow();
  await until("the worker told of it", () => tab.evaluate("globalThis.pace === 5"), LIMIT);
  await hand.press(...aim);
  const apart = await until("a ball in slow motion", async () => {
    const all = await tab.evaluate("came");
    return all.length > 8 && all.slice(1).map((ms, i) => ms - all[i]).sort((a, b) => a - b)[all.length >> 1];
  }, LIMIT);
  hand.check(`its steps come ${Math.round(apart)} ms apart`, apart > 75 && apart < 120);
  await slow();
  await until("stones that fly", async () => (await awake()) > 100, LIMIT);
  await hand.keep("real-falls");
  await until("all at rest", async () => (await awake()) === 0, LIMIT);
  await until("the page at rest", async () => (await line()).startsWith("resting"), LIMIT);
  await hand.keep("real-rests");
  hand.check(`up to ${await tab.evaluate("most")} were awake, and all comes to rest`, (await tab.evaluate("most")) > 300);
  await tab.evaluate("globalThis.awake = -1");
  await tab.evaluate("document.querySelector('button').click()");
  await until("all of it built up again", async () => (await awake()) === 0, LIMIT);
  await hand.press(...aim);
  await until("stones that fly once more, as the castle stands again", async () => (await awake()) > 300, LIMIT);
  await hand.keep("real-again");
  // While nobody looks no step is done: each says only what it moved, so the page would have to keep them all.
  const look = (is) => tab.evaluate(`globalThis.away = ${!is}; document.dispatchEvent(new Event("visibilitychange")); 0`);
  const steps = () => tab.evaluate("globalThis.steps");
  await look(false);
  await new Promise((done) => setTimeout(done, 500));
  const before = await steps();
  await new Promise((done) => setTimeout(done, 2000));
  hand.check(`none of its steps while the page is hidden: ${(await steps()) - before}`, (await steps()) === before && (await awake()) > 0);
  await look(true);
  await until("steps again", async () => (await steps()) > before + 5, LIMIT);
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);

  // A ball that is thrown before the castle is whole again, with a program that answers only when it is told to.
  await tab.send("Page.navigate", { url: "about:blank" });
  await hand.open(`globalThis.orders = []; globalThis.Worker = class extends EventTarget {
    constructor() { super(); globalThis.tell = (data) => this.onmessage({ data: { moved: new Uint8Array(0), balls: [], ms: 1, rest: 0, awake: 0, ...data } }); setTimeout(() => this.onmessage({ data: { threads: 1 } })); }
    postMessage(order) { orders.push(order[0]); } };`);
  await until("the castle with no ball", async () => (await line()).startsWith("resting"), LIMIT * 4);
  /** How bright the middle of the picture is in the mean. */
  const middle = () => tab.evaluate(`(() => { const c = document.querySelector("#app"); const { data } = c.getContext("2d").getImageData(c.width * 0.47, c.height * 0.45, 24, 24);
    return data.reduce((n, v, i) => n + (i % 4 < 3 ? v : 0), 0) / (24 * 24 * 3); })()`);
  const whole = await middle();
  await tab.evaluate("document.querySelector('button').click()");
  await until("the order to build", () => tab.evaluate("orders.includes(2)"), LIMIT);
  await hand.press(...aim);
  await until("the order for a ball", () => tab.evaluate("orders.includes(1)"), LIMIT);
  await tab.evaluate("tell({ again: 1, taken: 1 }); 0");
  // (Some pictures later, and nobody touches anything.)
  await new Promise((done) => setTimeout(done, 4000));
  await tab.evaluate("tell({ again: 0, taken: 2, balls: [11.5, 41.5, 29.3, 0] }); 0");
  await until("the ball in the picture", async () => Math.abs((await middle()) - whole) > 8, LIMIT);
  await hand.keep("real-ball-late");
  hand.check(`a ball thrown before the castle was whole is seen (${whole.toFixed(0)}, then ${(await middle()).toFixed(0)})`, true);

  // Its last step and the whole castle in one picture: no ball is left.
  await tab.evaluate("document.querySelector('button').click()");
  await until("the order to build once more", () => tab.evaluate("orders.filter((what) => what === 2).length === 2"), LIMIT);
  await tab.evaluate("tell({ again: 0, taken: 2, balls: [11.5, 41.5, 29.3, 0] }); tell({ again: 1, taken: 3 }); 0");
  await until("no ball", async () => Math.abs((await middle()) - whole) < 4, LIMIT);
  hand.check("no ball is left where the castle is whole right after a step", true);

  // A second program that never begins: the page goes on as the one with `#laid`, and says why in the console alone.
  await tab.send("Page.navigate", { url: "about:blank" });
  await hand.open(`globalThis.Worker = class { constructor() { setTimeout(() => this.onerror({ message: "not there" })); } postMessage() {} };`);
  await until("the page that goes on without it", () => tab.evaluate("location.hash === '#laid'"), LIMIT);
  await until("its castle", async () => (await hand.look(0, 0, 0, 0)).colours > 1000, LIMIT);
  hand.check("without its second program the page goes on by the formula", !(await line()).includes("thread"));

  // With `#laid` the ways are reckoned, and no second program is started. (Another address first: the same one with another ending isn't loaded anew.)
  await tab.send("Page.navigate", { url: "about:blank" });
  await hand.open("globalThis.workers = 0; const Ordinary = Worker; globalThis.Worker = class extends Ordinary { constructor(...all) { super(...all); workers += 1; } };", "#laid");
  await until("the castle that is laid", async () => (await hand.look(0, 0, 0, 0)).colours > 1000, LIMIT);
  await until("it at rest", async () => (await line()).startsWith("resting"), LIMIT);
  await hand.press(...aim);
  await until("it falls", async () => !(await line()).startsWith("resting"), LIMIT);
  await hand.keep("laid-falls");
  hand.check("with #laid it falls without a second program", (await tab.evaluate("workers")) === 0);
  hand.check(`no fault there: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
