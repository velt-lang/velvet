// castle-light as a page in Chromium: scripts/web/app-test.mjs <the page's folder, as scripts/web-app.sh says it> apps/castle-light/tools/page-steps.mjs
// [a folder for pictures]. The castle stands; a press drops a ball that breaks the wall there and nothing far from it; the page's button builds it up
// again; a drag goes around it, and the wheel comes nearer.
import { until } from "../../../scripts/web/browser.mjs";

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
  await hand.open();
  let before = new Array(64).fill(0);
  await until("the castle, in a light that stays", async () => {
    const now = (await there()) ? await squares(HIT) : before.map(() => 0);
    const still = now[0] > 0 && far(now, before) < 4;
    before = now;
    await new Promise((done) => setTimeout(done, 500));
    return still;
  }, LIMIT);
  await hand.keep("castle-stands");
  const [hit, elsewhere] = [await squares(HIT), await squares(ELSEWHERE)];
  const button = (n) => tab.evaluate(`document.querySelectorAll("button")[${n}].click()`);
  await hand.press(W * 0.66, H * 0.385);
  await until("a hole where the ball came down", async () => (await there()) && far(await squares(HIT), hit) > 60, LIMIT);
  await hand.keep("castle-hit");
  const other = far(await squares(ELSEWHERE), elsewhere);
  hand.check(`what is far from it stands (${other.toFixed(0)} of 60)`, other < 60);
  await button(0);
  await until("all of it again", async () => (await there()) && far(await squares(HIT), hit) < 20, LIMIT);
  await mouse("mousePressed", 300, 200, 1);
  for (const x of [320, 380, 440]) await mouse("mouseMoved", x, 180, 1);
  await mouse("mouseReleased", 440, 180, 0);
  await until("another side of it", async () => (await there()) && far(await squares(ELSEWHERE), elsewhere) > 60, LIMIT);
  await hand.keep("castle-around");
  const around = await squares([0, 0, 1, 1]);
  await hand.wheel(W * 0.35, H * 0.36, -900);
  await until("it from nearer", async () => (await there()) && far(await squares([0, 0, 1, 1]), around) > 60, LIMIT);
  await hand.keep("castle-near");
  const corner = (begins) => until(`"${begins}" in the corner`, () => tab.evaluate(`[...document.querySelectorAll("div")].some((d) => d.textContent.startsWith("${begins}"))`), LIMIT);
  await corner("resting");
  await hand.wheel(W * 0.35, H * 0.36, 300);
  await until("no rest after a touch", () => tab.evaluate(`[...document.querySelectorAll("div")].every((d) => !d.textContent.startsWith("resting"))`), LIMIT);
  hand.check("the castle stands, breaks where it is hit, is built up again, and is seen from around and near", true);
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
