// castle-light with the castle that falls by itself (tools/page.sh makes that page), in Chromium: as page-steps.mjs. A ball comes down on the tall tower: the
// stones fly, the page goes on meanwhile, and the button builds all up again.
import { until } from "../../../scripts/web/browser.mjs";

const [W, H, LIMIT] = [480, 270, Number(process.env.LIMIT ?? 60) * 1000];

export default async function real(hand) {
  const { tab } = hand;
  const line = () => tab.evaluate("document.querySelector('div[style*=monospace]').textContent");
  const awake = async () => Number(/(\d+) awake/.exec(await line())?.[1] ?? -1);
  await tab.send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: 1, mobile: false });
  await hand.open("", "#real");
  await until("the castle", async () => (await hand.look(0, 0, 0, 0)).colours > 1000, LIMIT);
  await hand.press(W * 0.36, H * 0.52);
  await until("stones that fly", async () => (await awake()) > 300, LIMIT);
  await hand.keep("real-falls");
  hand.check(`its steps are counted: ${await line()}`, /a step [1-9]/.test(await line()));
  await tab.evaluate("document.querySelector('button').click()");
  await until("all of it again", async () => (await awake()) === 0, LIMIT);
  await hand.keep("real-again");
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
