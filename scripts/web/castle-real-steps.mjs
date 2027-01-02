// web: castle with the castle that falls by itself (scripts/web/castle-page.sh makes that page), in Chromium: as castle-page-steps.mjs. A ball comes down on the tall tower: the
// stones fly, the page goes on meanwhile, and the button builds all up again.
import { until } from "./browser.mjs";
import { far, madeUp, squaresOf, WATCH } from "./castle-watch.mjs";

const [W, H, LIMIT] = [640, 400, Number(process.env.LIMIT ?? 60) * 1000];

export default async function real(hand) {
  const { tab } = hand;
  const line = () => tab.evaluate("document.querySelector('div[style*=monospace]').textContent");
  /** Of the last step that came; the line in the corner is renewed too seldom for that. */
  const awake = () => tab.evaluate("globalThis.awake ?? -1");
  await tab.send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: 1, mobile: false });
  // (When each step comes while the ball alone moves: the line in the corner says it too seldom.)
  await hand.open(`globalThis.came = []; globalThis.steps = 0; globalThis.falls = [[]]; Object.defineProperty(document, "hidden", { get: () => globalThis.away ?? false }); ${WATCH}
    globalThis.castleSaid = (data) => { if (data.threads) return void (globalThis.threads = data.threads);
      steps += 1; if (data.again) falls.push([]); else falls.at(-1).push(data.moved.reduce((n, v) => (n * 31 + v) % 1000003, data.awake));
      globalThis.awake = data.awake; globalThis.most = Math.max(globalThis.most ?? 0, data.awake); if (data.awake === 1) came.push(performance.now()); };
    globalThis.castleOrdered = (order) => { if (order[0] === 3) globalThis.pace = order[1]; };`);
  await until("the castle", async () => (await hand.look(0, 0, 0, 0)).colours > 1000, LIMIT);
  // (VELVET_WEB_THREADS=1: the server sends the headers without which a browser shares no memory among workers.)
  const threads = await until("the program beside the page", () => tab.evaluate("globalThis.threads"), LIMIT);
  const may = process.env.VELVET_WEB_THREADS === "1" ? Math.max(Math.min((await tab.evaluate("navigator.hardwareConcurrency")) - 1, 4), 1) : 1;
  hand.check(`${threads} of ${may} threads take part in a step`, threads === may);
  // (One quality for all of it: with another size of its light the same tower looks a little different.)
  for (let n = 0; n < 2; n++) await tab.evaluate("document.querySelectorAll('button')[2].click()");
  const tower = () => tab.evaluate(squaresOf([0.28, 0.3, 0.16, 0.35]));
  const still = async () => (await line()).startsWith("resting");
  await until("a picture that stays", still, LIMIT * 4);
  const stands = await tower();
  /** The worker has it first. A ball that is thrown before the page shows the tower again goes to what lay there. */
  const restored = () => until("the tower in the picture, as it stood", async () => far(await tower(), stands) < 20, LIMIT);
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
  const lies = far(await tower(), stands);
  hand.check(`one sees that the tower was hit (${lies.toFixed(0)}, over 60)`, lies > 60);
  hand.check(`up to ${await tab.evaluate("most")} were awake, and all comes to rest`, (await tab.evaluate("most")) > 300);
  await tab.evaluate("globalThis.awake = -1");
  await tab.evaluate("document.querySelector('button').click()");
  await until("all of it built up again", async () => (await awake()) === 0, LIMIT);
  await restored();
  await hand.press(...aim);
  await until("stones that fly once more, as the castle stands again", async () => (await awake()) > 300, LIMIT);
  await hand.keep("real-again");
  // The same throw at the same castle is the same fall, step for step; and another where the stones bounce otherwise, from the next castle on.
  const SEEN = 120;
  const fallen = (n) => until(`fall ${n}`, () => tab.evaluate(`(falls[${n}] ?? []).length >= ${SEEN} && falls[${n}].slice(0, ${SEEN})`), LIMIT);
  const [once, twice] = [await fallen(0), await fallen(1)];
  const differs = once.findIndex((n, i) => n !== twice[i]);
  hand.check(`the same throw once more is the same fall${differs < 0 ? "" : `, but for step ${differs}`}`, differs < 0);
  await tab.evaluate("document.querySelectorAll('button')[3].click()");
  await until("one castle for stones that bounce more", async () => (await tab.evaluate("falls.length")) === 3 && (await awake()) === 0, LIMIT);
  await restored();
  await hand.press(...aim);
  const other = await fallen(2);
  hand.check("where the stones bounce more it is another, and the castle was built once for it", other.join() !== once.join() && (await tab.evaluate("falls.length")) === 3);
  await until("stones that fly with another bounce", async () => (await awake()) > 300, LIMIT);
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
  await hand.open(`globalThis.given = 0; const { submit } = GPUQueue.prototype;
    GPUQueue.prototype.submit = function (all) { given += all.length > 0 ? 1 : 0; submit.call(this, all); };
    ${madeUp()}`);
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
  // (The castle is whole in some pictures, and nobody touches anything.)
  const seen = await tab.evaluate("given");
  await until("pictures of the castle that is whole", async () => (await tab.evaluate("given")) >= seen + 4, LIMIT);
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

  // Where it never begins, or ends in the middle, the page says so in plain words, with no buttons over them.
  const says = () => tab.evaluate(`document.querySelector("#says").hidden ? "" : document.querySelector("#says").textContent`);
  const buttons = () => tab.evaluate(`[...document.querySelectorAll("button")].filter((b) => b.getClientRects().length).length`);
  const [MISSING, STOPPED] = [/didn't start in this browser/, /has stopped because of a fault/];
  // (Half a minute is what the page waits for a first word: begin.mjs.)
  const soon = "const wait = setTimeout; globalThis.setTimeout = (f, ms, ...more) => wait(f, ms === 30000 ? 500 : ms, ...more);";
  for (const [what, page, words] of [
    ["whose worker doesn't load", madeUp(false), MISSING],
    ["that can't make a worker", "globalThis.Worker = class { constructor() { throw new Error('no workers here'); } };", MISSING],
    ["that says nothing", `${soon} ${madeUp(false)}`, MISSING],
    ["that ends in the middle", madeUp(true), STOPPED],
  ]) {
    await tab.send("Page.navigate", { url: "about:blank" });
    await hand.open(page);
    if (/load|middle/.test(what)) {
      await until("the castle", async () => (await hand.look(0, 0, 0, 0)).colours > 1000, LIMIT);
      await tab.evaluate("ends(); 0");
    }
    await until("the words", async () => words.test(await says()), LIMIT);
    hand.check(`a second program ${what}: plain words, and no buttons over them`, (await buttons()) === 0);
  }
}
