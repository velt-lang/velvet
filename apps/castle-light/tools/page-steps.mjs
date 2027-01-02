// castle-light as a page in Chromium: scripts/web/app-test.mjs <the page's folder, as scripts/web-app.sh says it> apps/castle-light/tools/page-steps.mjs
// [a folder for pictures]. The wall stands, a press drops a ball that breaks it, a second one breaks more, the page's button builds it
// up again, a drag goes around it.
import { until } from "../../../scripts/web/browser.mjs";

const [W, H, LIMIT] = [480, 270, Number(process.env.LIMIT ?? 30) * 1000];

export default async function castle(hand) {
  const { tab } = hand;
  const mouse = (type, x, buttons) => tab.send("Input.dispatchMouseEvent", { type, x, y: H / 2, button: "left", buttons, clickCount: 1 });
  /** How many colours the sky's part of the picture has: one where no stone stands before it. */
  const sky = async () => (await hand.look(0, 40, W, 40)).colours;
  await tab.send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: 1, mobile: false });
  await hand.open();
  await until("the wall, lit", async () => (await sky()) > 200, LIMIT);
  await hand.keep("castle-stands");
  await hand.press(W / 2, H / 2);
  await until("a gap where the ball came down", async () => (await hand.look(W / 2 - 20, 60, 20, 30)).colours < 4, LIMIT);
  await hand.keep("castle-fallen");
  const once = await hand.seen(W * 0.7, 40, 60, 60);
  await hand.press(W * 0.78, H / 2);
  await hand.other(once, W * 0.7, 40, 60, 60);
  await hand.keep("castle-twice");
  await tab.evaluate("document.querySelector('button').click()");
  await until("the wall again", async () => (await hand.look(W / 2 - 20, 60, 20, 30)).colours > 100, LIMIT);
  await hand.keep("castle-again");
  const before = await hand.seen(0, 0, W, 20);
  await mouse("mousePressed", 200, 1);
  for (const x of [240, 300, 360]) await mouse("mouseMoved", x, 1);
  await mouse("mouseReleased", 360, 0);
  await hand.other(before, 0, 0, W, 20);
  await hand.keep("castle-around");
  hand.check("the wall stands, falls and stands again, and one goes around it", true);
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
