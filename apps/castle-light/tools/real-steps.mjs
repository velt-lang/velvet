// castle-light with the castle that falls by itself (tools/page.sh makes that page), in Chromium: as page-steps.mjs. A ball comes down on the tall tower: the
// stones fly, the page goes on meanwhile, and the button builds all up again.
import { until } from "../../../scripts/web/browser.mjs";

const [W, H, LIMIT] = [480, 270, Number(process.env.LIMIT ?? 60) * 1000];

export default async function real(hand) {
  const { tab } = hand;
  const line = () => tab.evaluate("document.querySelector('div[style*=monospace]').textContent");
  const awake = async () => Number(/(\d+) awake/.exec(await line())?.[1] ?? -1);
  await tab.send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: 1, mobile: false });
  // (When each step comes while the ball alone moves: the line in the corner says it too seldom.)
  await hand.open(`globalThis.came = []; const Ordinary = Worker; globalThis.Worker = class extends Ordinary {
    constructor(...all) { super(...all); this.addEventListener("message", ({ data }) => data.awake === 1 && came.push(performance.now())); }
    postMessage(order) { super.postMessage(order); globalThis.pace = order[0] === 3 ? order[1] : globalThis.pace; } };`, "#real");
  await until("the castle", async () => (await hand.look(0, 0, 0, 0)).colours > 1000, LIMIT);
  // Slow motion, while the ball alone is in the air: five times as long from step to step as in life.
  const slow = () => tab.evaluate("document.querySelectorAll('button')[1].click()");
  await slow();
  await until("the worker told of it", () => tab.evaluate("globalThis.pace === 5"), LIMIT);
  await hand.press(W * 0.36, H * 0.52);
  const apart = await until("a ball in slow motion", async () => {
    const all = await tab.evaluate("came");
    return all.length > 8 && all.slice(1).map((ms, i) => ms - all[i]).sort((a, b) => a - b)[all.length >> 1];
  }, LIMIT);
  hand.check(`its steps come ${Math.round(apart)} ms apart`, apart > 75 && apart < 120);
  await slow();
  await until("stones that fly", async () => (await awake()) > 300, LIMIT);
  await hand.keep("real-falls");
  hand.check(`its steps are counted: ${await line()}`, /a step [1-9]/.test(await line()));
  await tab.evaluate("document.querySelector('button').click()");
  await until("all of it again", async () => (await awake()) === 0, LIMIT);
  await hand.keep("real-again");
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
