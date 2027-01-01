// web: apps/game in a browser at a phone's size, lying, played by fingers (app-test.mjs): its controls come with the first finger, the stick is
// under the thumb, the round at the top rests it and a tap goes on, and a key takes the controls away.

import { until } from "./browser.mjs";

const [WIDTH, HEIGHT] = [844, 390];
// Lamplight's `Feel`: the jump's round from the lower right corner, the pause's from the upper right one.
const JUMP = { x: WIDTH - 84, y: HEIGHT - 96, radius: 36 };
const PAUSE = { x: WIDTH - 38, y: 38 };
const LIMIT = Number(process.env.LIMIT ?? 30) * 1000;

/** How light a part of the picture is, 0 to 255, in points. */
async function light(hand, x, y, width, height) {
  return await hand.tab.evaluate(`(() => { const c = document.querySelector("#app"); const s = devicePixelRatio;
    const { data } = c.getContext("2d").getImageData(${x} * s, ${y} * s, ${width} * s, ${height} * s);
    let sum = 0; for (let i = 0; i < data.length; i += 4) sum += data[i] + data[i + 1] + data[i + 2];
    return sum / (data.length / 4 * 3); })()`);
}

/** The fingers that are down, as the browser is told of them; none ends them all. */
async function fingers(hand, type, points) {
  const touchPoints = points.map(([id, x, y]) => ({ id, x, y }));
  await hand.tab.send("Input.dispatchTouchEvent", { type, touchPoints });
}

export default async function lamplight(hand) {
  const { tab } = hand;
  await tab.send("Emulation.setDeviceMetricsOverride", { width: WIDTH, height: HEIGHT, deviceScaleFactor: 1, mobile: true });
  await tab.send("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
  await hand.open();
  console.log(`first picture after ${await hand.started()} ms`);
  // How much lighter the edge of the jump's round is than what lies just outside it: nothing without the controls, whatever is behind.
  const edge = async () =>
    (await light(hand, JUMP.x + JUMP.radius - 3, JUMP.y - 2, 2, 4)) - (await light(hand, JUMP.x + JUMP.radius + 3, JUMP.y - 2, 2, 4));
  const all = [0, 0, WIDTH, HEIGHT];
  const day = await light(hand, ...all);
  hand.check("played with keys it shows no controls", Math.abs(await edge()) < 10);
  await hand.keep("lamplight-keys");

  // The left thumb lands: the controls are there, and the stick's knob under it.
  const thumb = [120, 270];
  const under = [thumb[0] - 6, thumb[1] - 6, 12, 12];
  const ground = await light(hand, ...under);
  await fingers(hand, "touchStart", [[1, ...thumb]]);
  await until("the controls", async () => (await edge()) > 25, LIMIT);
  hand.check("the controls come with the first finger", true);
  hand.check("the stick's knob is under the thumb", (await light(hand, ...under)) > ground + 30);
  await fingers(hand, "touchMove", [[1, thumb[0] + 15, thumb[1] - 45]]);
  await new Promise((done) => setTimeout(done, 3000));
  await hand.keep("lamplight-walks");

  // The right thumb turns the camera, then jumps, while the left one walks on.
  await fingers(hand, "touchStart", [[1, thumb[0] + 15, thumb[1] - 45], [2, 600, 120]]);
  for (const x of [570, 540, 510, 480]) await fingers(hand, "touchMove", [[1, thumb[0] + 15, thumb[1] - 45], [2, x, 120]]);
  await fingers(hand, "touchEnd", [[1, thumb[0] + 15, thumb[1] - 45]]);
  await fingers(hand, "touchStart", [[1, thumb[0] + 15, thumb[1] - 45], [3, JUMP.x, JUMP.y]]);
  await new Promise((done) => setTimeout(done, 1500));
  await hand.keep("lamplight-jumps");
  await fingers(hand, "touchEnd", []);

  // The round at the top rests it: a game that rests is dark. A tap anywhere goes on.
  await fingers(hand, "touchStart", [[4, PAUSE.x, PAUSE.y]]);
  await fingers(hand, "touchEnd", []);
  await until("a dark picture", async () => (await light(hand, ...all)) < day * 0.7, LIMIT);
  hand.check("the round at the top rests the game", true);
  await hand.keep("lamplight-rests");
  await fingers(hand, "touchStart", [[5, 400, 200]]);
  await fingers(hand, "touchEnd", []);
  await until("a light picture", async () => (await light(hand, ...all)) > day * 0.85, LIMIT);
  hand.check("a tap goes on", true);

  // A key: the controls are gone.
  await tab.send("Input.dispatchKeyEvent", { type: "keyDown", key: "a", code: "KeyA" });
  await tab.send("Input.dispatchKeyEvent", { type: "keyUp", key: "a", code: "KeyA" });
  await until("no controls", async () => Math.abs(await edge()) < 10, LIMIT);
  hand.check("a key takes the controls away", true);
  hand.check("nothing went wrong in the page", hand.faults.length === 0);
  if (hand.faults.length > 0) console.log(hand.faults.join("\n"));
}
