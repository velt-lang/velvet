// castle-light's page under fingers, in Chromium as a tablet: scripts/web/app-test.mjs <the page's folder> apps/castle-light/tools/fingers-steps.mjs
// [a folder for pictures]. Upright and lying: one finger turns the castle, two come nearer and shift it, a short touch throws a ball; the page itself
// neither scrolls nor grows; and the buttons are large enough and clear of the edges.
import { until } from "../../../scripts/web/browser.mjs";

const LIMIT = Number(process.env.LIMIT ?? 40) * 1000;
/** A tablet's page in points, and a smaller one of the same shape, as a card in software is slow. */
const TABLET = [820, 1180];
const SMALL = [330, 475];

export default async function fingers(hand) {
  const { tab } = hand;
  const screen = (width, height) => tab.send("Emulation.setDeviceMetricsOverride", { width, height, deviceScaleFactor: 1, mobile: true });
  const touch = (type, ...points) => tab.send("Input.dispatchTouchEvent", { type, touchPoints: points.map(([x, y], id) => ({ id, x, y })) });
  /** The castle in 256 squares: how bright they are. */
  const squares = () => tab.evaluate(`(() => { const c = document.querySelector("#app"); const [w, h] = [c.width, c.height];
    const { data } = c.getContext("2d").getImageData(0, 0, w, h); const all = new Array(256).fill(0);
    for (let i = 0; i < w * h; i++) all[Math.floor((i % w) * 16 / w) + 16 * Math.floor(Math.floor(i / w) * 16 / h)] += (data[i * 4] + data[i * 4 + 1] + data[i * 4 + 2]) * 256 / (w * h);
    return all; })()`);
  /** How much they change in the mean, and that one which changes most. */
  const mean = (a, b) => a.reduce((sum, n, i) => sum + Math.abs(n - b[i]), 0) / a.length;
  const most = (a, b) => Math.max(...a.map((n, i) => Math.abs(n - b[i])));
  const rests = async () => await until("rest", () => tab.evaluate(`[...document.querySelectorAll("div")].some((d) => d.textContent.startsWith("resting"))`), LIMIT * 5);
  /** What `does` changes of the picture, once that rests. */
  const changes = async (what, does, far, least) => {
    await rests();
    const before = await squares();
    await tab.evaluate("new Promise((go) => setTimeout(go, 300))");
    const itself = far(await squares(), before); // (The flames and the water go on.)
    await does();
    await until(what, async () => far(await squares(), before) > least, LIMIT).catch(() => {});
    const much = far(await squares(), before);
    hand.check(`${what} (${much.toFixed(1)} of ${least}, by itself ${itself.toFixed(1)})`, much > least && itself < least / 2);
  };
  const still = () => tab.evaluate("[scrollX, scrollY, document.documentElement.scrollTop, visualViewport.scale, visualViewport.offsetTop].join()");

  await tab.send("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
  for (const [name, turned] of [["upright", false], ["lying", true]]) {
    const shape = ([a, b]) => (turned ? [b, a] : [a, b]);
    await screen(...shape(TABLET));
    await hand.open();
    await until("the page's buttons", () => tab.evaluate(`document.querySelectorAll("button").length >= 3`), LIMIT);
    const boxes = await tab.evaluate(`[...document.querySelectorAll("button")].map((b) => { const r = b.getBoundingClientRect();
      return [r.left, innerWidth - r.right, innerHeight - r.bottom, r.height, r.width]; })`);
    hand.check(`${name}: each button is 48 points high and wide at least, and 12 from every edge`,
      boxes.every(([left, right, low, high, wide]) => Math.min(left, right, low) >= 12 && Math.min(high, wide) >= 48));

    const [w, h] = shape(SMALL);
    await screen(w, h);
    await until("the picture", () => tab.evaluate("globalThis.velvetFirst"), LIMIT);
    await rests();
    await hand.keep(`fingers-${name}`);
    const [x, y] = [w / 2, h / 2];
    await changes(`${name}: one finger turns it`, async () => {
      await touch("touchStart", [x, y]);
      for (const d of [20, 50, 90]) await touch("touchMove", [x + d, y]);
      await touch("touchEnd");
    }, mean, 8);
    await changes(`${name}: two fingers come nearer`, async () => {
      await touch("touchStart", [x - 30, y], [x + 30, y]);
      for (const d of [40, 55, 75]) await touch("touchMove", [x - d, y], [x + d, y]);
      await touch("touchEnd");
    }, mean, 8);
    await changes(`${name}: two fingers shift it`, async () => {
      await touch("touchStart", [x - 40, y], [x + 40, y]);
      for (const d of [15, 40, 70]) await touch("touchMove", [x - 40, y - d], [x + 40, y - d]);
      await touch("touchEnd");
    }, mean, 8);
    await changes(`${name}: a short touch throws a ball`, async () => {
      await touch("touchStart", [x, y]);
      await touch("touchEnd");
    }, most, 60);
    await hand.keep(`fingers-${name}-ball`);
    const page = await still();
    hand.check(`${name}: the page hasn't moved or grown (${page})`, page === "0,0,0,1,0");
  }
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
