// web: apps/game in a browser at a phone's size, lying, played by fingers (app-test.mjs): its controls come with the first finger, the stick is
// under the thumb, the round at the top rests it and a tap goes on, and a key takes the controls away.

import { until } from "./browser.mjs";
import { apart, light, looking } from "./pictures-seen.mjs";

const [WIDTH, HEIGHT] = [844, 390];
// Lamplight's `Feel`: the jump's round from the lower right corner, the pause's from the upper right one.
const JUMP = { x: WIDTH - 84, y: HEIGHT - 96, radius: 36 };
const PAUSE = { x: WIDTH - 38, y: 38 };
/** How far two pictures' fields are apart on the average, at least, where the camera has moved. */
const MOVED = 6;
const LIMIT = Number(process.env.LIMIT ?? 30) * 1000;
const { fields, still } = looking(WIDTH, HEIGHT, LIMIT);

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
  const begun = await fields(hand);
  await fingers(hand, "touchMove", [[1, thumb[0] + 15, thumb[1] - 45]]);
  await until("another view, as it walks", async () => apart(begun, await fields(hand)) > MOVED, LIMIT);
  hand.check("the thumb on the left walks", true);
  await hand.keep("lamplight-walks");

  // It stands when the thumb is lifted; the right one turns the camera.
  await fingers(hand, "touchEnd", []);
  const stands = await still(hand);
  hand.check("it stands when the thumb is lifted", true);
  await fingers(hand, "touchStart", [[2, 600, 120]]);
  for (const x of [570, 540, 510, 480]) await fingers(hand, "touchMove", [[2, x, 120]]);
  await until("another view, as it turns", async () => apart(stands, await fields(hand)) > MOVED, LIMIT);
  hand.check("the thumb on the right turns the camera", true);
  await fingers(hand, "touchEnd", []);
  // The robot is in the middle, a little below: there it leaves the ground.
  await still(hand);
  const robot = [WIDTH / 2 - 40, HEIGHT / 2, 80, 100];
  const before = await fields(hand, ...robot);
  await fingers(hand, "touchStart", [[3, JUMP.x, JUMP.y]]);
  await until("the robot in the air", async () => apart(before, await fields(hand, ...robot)) > MOVED, LIMIT);
  hand.check("the round on the right jumps", true);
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
