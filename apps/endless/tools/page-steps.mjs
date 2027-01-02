// endless: the city in a browser (scripts/web/app-test.mjs <the page's folder> <this file> [folder for pictures]): it is there, it flies, and the course runs to its end.

import { until } from "../../../scripts/web/browser.mjs";

const LIMIT = Number(process.env.LIMIT ?? 60) * 1000;

export default async function endless(hand) {
  const { tab } = hand;
  await tab.send("Emulation.setDeviceMetricsOverride", { width: 480, height: 300, deviceScaleFactor: 1, mobile: false });
  const said = [];
  tab.on("Runtime.consoleAPICalled", ({ args }) => {
    said.push(args.map((a) => a.description ?? a.value).join(" "));
    console.log(`the page: ${said.at(-1)}`);
  });
  await hand.open();
  console.log(`first picture after ${await hand.started()} ms`);
  const first = await hand.seen(0, 0, 480, 300);
  await hand.other(first, 0, 0, 480, 300);
  await hand.keep("city");
  // (A card in software takes a second for a picture of that size; and the course goes on by a twelfth of one in each.)
  await tab.send("Emulation.setDeviceMetricsOverride", { width: 160, height: 100, deviceScaleFactor: 1, mobile: false });
  for (const type of ["keyDown", "keyUp"]) await tab.send("Input.dispatchKeyEvent", { type, key: "m", code: "KeyM", windowsVirtualKeyCode: 77 });
  await until("the course's figures", async () => said.some((s) => s.includes("the ten dearest")), LIMIT * 4);
  await hand.keep("after");
  hand.check("nothing went wrong in the page", hand.faults.length === 0);
  if (hand.faults.length > 0) console.log(hand.faults.join("\n"));
}
