// web: apps/game in a browser at a phone's size, lying, played by fingers (app-test.mjs): its controls come with the first finger, the stick is
// under the thumb, the round at the top rests it and a tap goes on, and a key takes the controls away.

import { until } from "./browser.mjs";

const [WIDTH, HEIGHT] = [844, 390];
// Lamplight's `Feel`: the jump's round from the lower right corner, the pause's from the upper right one.
const JUMP = { x: WIDTH - 84, y: HEIGHT - 96, radius: 36 };
const PAUSE = { x: WIDTH - 38, y: 38 };
/** How far two pictures' fields are apart on the average: less than the one where nothing moves, more than the other where the camera has. */
const [STILL, MOVED] = [0.6, 6];
const LIMIT = Number(process.env.LIMIT ?? 30) * 1000;

/** How light a part of the picture is, 0 to 255, in points. */
async function light(hand, x, y, width, height) {
  return await hand.tab.evaluate(`(() => { const c = document.querySelector("#app"); const s = devicePixelRatio;
    const { data } = c.getContext("2d").getImageData(${x} * s, ${y} * s, ${width} * s, ${height} * s);
    let sum = 0; for (let i = 0; i < data.length; i += 4) sum += data[i] + data[i + 1] + data[i + 2];
    return sum / (data.length / 4 * 3); })()`);
}

/** A part of the picture in 24 by 12 fields, how light each is: what is only a lamp that flickers changes little in it. */
async function fields(hand, x = 0, y = 0, width = WIDTH, height = HEIGHT) {
  return await hand.tab.evaluate(`(() => { const s = devicePixelRatio; const small = new OffscreenCanvas(24, 12).getContext("2d");
    small.imageSmoothingQuality = "high";
    small.drawImage(document.querySelector("#app"), ${x} * s, ${y} * s, ${width} * s, ${height} * s, 0, 0, 24, 12);
    const { data } = small.getImageData(0, 0, 24, 12); const all = [];
    for (let i = 0; i < data.length; i += 4) all.push((data[i] + data[i + 1] + data[i + 2]) / 3);
    return all; })()`);
}
const apart = (a, b) => a.reduce((sum, v, i) => sum + Math.abs(v - b[i]), 0) / a.length;

/** Waits until one picture is as the one before it: a robot that walks takes the camera along. (Something flickers in each: the same one is no new one.) */
async function still(hand) {
  const all = [0, 0, WIDTH, HEIGHT];
  let [was, before] = [await hand.seen(...all), await fields(hand)];
  await until("a picture that stands still", async () => {
    was = await hand.other(was, ...all);
    const now = await fields(hand);
    const rests = apart(before, now) < STILL;
    before = now;
    return rests;
  }, LIMIT);
  return before;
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
