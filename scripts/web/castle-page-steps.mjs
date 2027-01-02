// web: castle as a page in Chromium: scripts/web/app-test.mjs <the page's folder, as scripts/web/castle-page.sh says it> scripts/web/castle-page-steps.mjs
// [a folder for pictures]. The castle stands; a press throws a ball that breaks the wall there and nothing far from it; the page's button builds it up
// again; a drag goes around it, and the wheel comes nearer.
import { until } from "./browser.mjs";
import { WATCH } from "./castle-watch.mjs";

const [W, H, LIMIT] = [480, 270, Number(process.env.LIMIT ?? 40) * 1000];
/** Parts of the picture, as shares of it: the far wall, where the ball falls; and the near corner at the right. */
const [HIT, ELSEWHERE] = [[0.6, 0.3, 0.12, 0.16], [0.67, 0.75, 0.1, 0.2]];

export default async function castle(hand) {
  const { tab } = hand;
  /** Each part in 64 squares: how bright they are. */
  const squares = ([x, y, w, h]) => tab.evaluate(`(() => { const c = document.querySelector("#app");
    const [w, h] = [Math.floor(c.width * ${w}), Math.floor(c.height * ${h})];
    const { data } = c.getContext("2d").getImageData(c.width * ${x}, c.height * ${y}, w, h);
    const all = new Array(64).fill(0);
    for (let i = 0; i < w * h; i++) all[Math.floor((i % w) * 8 / w) + 8 * Math.floor(Math.floor(i / w) * 8 / h)] += (data[i * 4] + data[i * 4 + 1] + data[i * 4 + 2]) * 64 / (w * h);
    return all; })()`);
  const far = (a, b) => Math.max(...a.map((n, i) => Math.abs(n - b[i])));
  /** An empty canvas has nothing in it. */
  const there = async () => (await hand.look(0, 0, 0, 0)).colours > 1000;
  const mouse = (type, x, y, buttons) => tab.send("Input.dispatchMouseEvent", { type, x, y, button: "left", buttons, clickCount: 1 });
  await tab.send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: 1, mobile: false });
  // (What the program beside the page says of the stones: the picture alone can't tell a hole from a ball that is right before it.)
  await hand.open(`globalThis.awake = -1; globalThis.most = 0; ${WATCH}
    globalThis.castleSaid = (data) => { if (!data.threads) { awake = data.awake; most = Math.max(most, data.awake); } };`);
  const button = (n) => tab.evaluate(`document.querySelectorAll("button")[${n}].click()`);
  // (One quality for all of it: with another size of its light the same castle looks a little different.)
  for (let n = 0; n < 2; n++) await button(2);
  // (Forty pictures after the last change, or after another size: a card in software takes its time.)
  const rests = () => tab.evaluate(`[...document.querySelectorAll("div")].some((d) => d.textContent.startsWith("resting"))`);
  await until("the castle, in a light that stays", async () => (await there()) && (await rests()), LIMIT * 4);
  await hand.keep("castle-stands");
  const [hit, elsewhere] = [await squares(HIT), await squares(ELSEWHERE)];
  await hand.press(W * 0.66, H * 0.385);
  await until("stones that fell, and all at rest again", () => tab.evaluate("most > 100 && awake === 0"), LIMIT * 4);
  await until("the picture at rest", async () => (await there()) && (await rests()), LIMIT * 4);
  await hand.keep("castle-hit");
  const [there1, there2] = [far(await squares(HIT), hit), far(await squares(ELSEWHERE), elsewhere)];
  hand.check(`a hole is left where it was hit (${there1.toFixed(0)}, over 60), and far from it all is as before (${there2.toFixed(0)}, under 60)`, there1 > 60 && there2 < 60);
  await button(0);
  await until("all of it again", async () => (await there()) && far(await squares(HIT), hit) < 20, LIMIT);
  await mouse("mousePressed", 300, 120, 1);
  for (const x of [320, 380, 440]) await mouse("mouseMoved", x, 100, 1);
  await mouse("mouseReleased", 440, 100, 0);
  await until("another side of it", async () => (await there()) && far(await squares(ELSEWHERE), elsewhere) > 60, LIMIT);
  await hand.keep("castle-around");
  const around = await squares([0, 0, 1, 1]);
  await hand.wheel(W * 0.35, H * 0.36, -900);
  await until("it from nearer", async () => (await there()) && far(await squares([0, 0, 1, 1]), around) > 60, LIMIT);
  await hand.keep("castle-near");
  await until("rest, as the corner says", rests, LIMIT * 4);
  await hand.wheel(W * 0.35, H * 0.36, 300);
  await until("no rest after a touch", async () => !(await rests()), LIMIT);
  const turns = (n) => tab.evaluate(`new Promise((go) => { let n = ${n}; const next = () => (n-- > 0 ? requestAnimationFrame(next) : go(0)); next(); })`);
  const look = (is) => tab.evaluate(`globalThis.away = ${!is}; document.dispatchEvent(new Event("visibilitychange")); 0`);
  await hand.open(`globalThis.away = true; Object.defineProperty(document, "hidden", { get: () => globalThis.away });
    globalThis.given = 0; const { submit } = GPUQueue.prototype;
    GPUQueue.prototype.submit = function (all) { globalThis.given += all.length > 0 ? 1 : 0; submit.call(this, all); };`);
  await until("the page's buttons", () => tab.evaluate(`document.querySelectorAll("button").length >= 3`), LIMIT);
  await turns(120);
  hand.check("a page that is hidden from the start draws nothing", !(await tab.evaluate("globalThis.velvetFirst")));
  await look(true);
  await hand.started();
  await look(false);
  await turns(5); // (What was on its way.)
  const given = await tab.evaluate("given");
  await turns(60);
  hand.check("nor does one that is hidden later", given > 0 && (await tab.evaluate("given")) === given);
  await look(true);
  await until("pictures again", async () => (await tab.evaluate("given")) > given, LIMIT);
  hand.check("the castle stands, breaks where it is hit, is built up again, and is seen from around and near", true);
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
