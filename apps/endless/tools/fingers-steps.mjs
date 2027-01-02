// endless: the page under fingers, in Chromium as a tablet: scripts/web/app-test.mjs <the page's folder> <this file> [folder for pictures]. A tap lands, one
// finger looks, two fly; the line of help comes and goes; and the page itself neither scrolls nor grows.
import { until } from "../../../scripts/web/browser.mjs";

const LIMIT = Number(process.env.LIMIT ?? 40) * 1000;

export default async function fingers(hand) {
  const { tab } = hand;
  const touch = (type, ...points) => tab.send("Input.dispatchTouchEvent", { type, touchPoints: points.map(([x, y], id) => ({ id, x, y })) });
  const said = [];
  tab.on("Runtime.consoleAPICalled", ({ args }) => said.push(args.map((a) => a.description ?? a.value).join(" ")));
  const help = () => tab.evaluate(`(() => { const h = document.querySelector("#help"); return [h?.textContent ?? "", h?.style.opacity ?? "", h?.getBoundingClientRect().bottom < innerHeight].join("|"); })()`);
  /** The picture in 96 squares: how bright they are. */
  const squares = () => tab.evaluate(`(() => { const c = document.createElement("canvas"); [c.width, c.height] = [12, 8]; const g = c.getContext("2d");
    g.drawImage(document.querySelector("#app"), 0, 0, 12, 8); const { data } = g.getImageData(0, 0, 12, 8);
    return Array.from({ length: 96 }, (_, i) => (data[i * 4] + data[i * 4 + 1] + data[i * 4 + 2]) / 3); })()`);
  const mean = (a, b) => a.reduce((sum, n, i) => sum + Math.abs(n - b[i]), 0) / a.length;
  const wait = (ms) => new Promise((go) => setTimeout(go, ms));
  /** What `does` changes of it in some seconds has to be far more than what the cars do by themselves. */
  const changes = async (what, does, still = true) => {
    const before = await squares();
    await wait(3000);
    const itself = still ? mean(await squares(), before) : 0;
    const from = await squares();
    await does();
    await until(what, async () => mean(await squares(), from) > 3 + 2 * itself, LIMIT).catch(() => {});
    const much = mean(await squares(), from);
    hand.check(`${what} (${much.toFixed(1)}, by itself ${itself.toFixed(1)})`, much > 3 + 2 * itself);
  };
  await tab.send("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
  await tab.send("Emulation.setDeviceMetricsOverride", { width: 240, height: 160, deviceScaleFactor: 1, mobile: true });
  await hand.open();
  await until("the city", () => said.some((s) => s.includes("the city stands")), LIMIT);
  await until("the help", async () => (await help()).includes("|0.85|"), LIMIT);
  const line = await help();
  hand.check(`the help is for fingers, and above the edge (${line})`, line.startsWith("One finger looks") && line.endsWith("|true"));
  await hand.keep("fingers-flies");
  await changes("a tap lands", async () => {
    await touch("touchStart", [120, 80]);
    await touch("touchEnd");
  }, false);
  await wait(3000);
  await hand.keep("fingers-lands");
  await changes("one finger looks", async () => {
    await touch("touchStart", [60, 80]);
    for (const d of [20, 60, 120]) await touch("touchMove", [60 + d, 80]);
    await touch("touchEnd");
  });
  await hand.keep("fingers-looks");
  // (On the street a car that goes by changes more than anything.)
  await changes("another tap takes off", async () => {
    await touch("touchStart", [120, 80]);
    await touch("touchEnd");
  }, false);
  await wait(3000);
  await changes("two go", async () => {
    await touch("touchStart", [80, 120], [160, 120]);
    for (const d of [20, 60, 100]) await touch("touchMove", [80, 120 - d], [160, 120 - d]);
  });
  await touch("touchEnd");
  await until("the help's end", async () => (await help()).includes("|0|"), LIMIT);
  const page = await tab.evaluate("[scrollX, scrollY, visualViewport.scale, visualViewport.offsetTop].join()");
  hand.check(`the page hasn't moved or grown (${page})`, page === "0,0,1,0");
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
