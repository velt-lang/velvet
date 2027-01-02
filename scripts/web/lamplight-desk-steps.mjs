// web: apps/game in a browser at a desk, played with keys, a mouse that it holds, and a gamepad (app-test.mjs). It is silent until the first press, as a
// browser wants it, and rests when the browser takes the mouse back.

import { until } from "./browser.mjs";
import { apart, light, looking } from "./pictures-seen.mjs";

const [WIDTH, HEIGHT] = [960, 540];
const MOVED = 6;
/** Less than this where the camera is nearly back, and where it is. */
const [NEAR, BACK] = [15, 4];
const LIMIT = Number(process.env.LIMIT ?? 30) * 1000;
const { fields, still } = looking(WIDTH, HEIGHT, LIMIT);

/** In the page before its own code: the sound's state can be asked, and there may be a pad, which no browser lets a robot play. */
const WATCHED = `globalThis.sounds = []; globalThis.AudioContext = class extends AudioContext { constructor(...all) { super(...all); sounds.push(this); } };
  globalThis.pads = []; navigator.getGamepads = () => pads.map((pad) => pad && { ...pad, buttons: pad.buttons.map((b) => ({ ...b })), axes: [...pad.axes] });
  globalThis.plug = () => { pads[0] = { index: 0, id: "Xbox 360 Controller (STANDARD GAMEPAD Vendor: 045e Product: 028e)", connected: true, mapping: "standard", axes: [0, 0, 0, 0],
    buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })) }; dispatchEvent(new Event("gamepadconnected")); };`;

export default async function lamplight(hand) {
  const { tab } = hand;
  const key = (type, name, code, number) => tab.send("Input.dispatchKeyEvent", { type, key: name, code, windowsVirtualKeyCode: number, text: type === "keyDown" && name.length === 1 ? name : undefined });
  const mouse = (type, x, y, more = {}) => tab.send("Input.dispatchMouseEvent", { type, x, y, ...more });
  const click = async () => {
    await mouse("mousePressed", 400, 200, { button: "left", buttons: 1, clickCount: 1 });
    await mouse("mouseReleased", 400, 200, { button: "left", clickCount: 1 });
  };
  const holds = () => tab.evaluate(`document.pointerLockElement === document.querySelector("#app")`);
  const sound = () => tab.evaluate("sounds.map((s) => s.state).join()");
  const all = [0, 0, WIDTH, HEIGHT];

  await tab.send("Emulation.setDeviceMetricsOverride", { width: WIDTH, height: HEIGHT, deviceScaleFactor: 1, mobile: false });
  await hand.open(WATCHED);
  console.log(`first picture after ${await hand.started()} ms`);
  const day = await light(hand, ...all);
  const begun = await still(hand);
  hand.check(`it is silent until somebody presses something: ${(await sound()) || "no sound yet"}`, !/running/.test(await sound()));

  await key("keyDown", "w", "KeyW", 87);
  await until("another view, as it walks", async () => apart(begun, await fields(hand)) > MOVED, LIMIT);
  hand.check("W walks", true);
  await until("the sound", async () => /^running$/.test(await sound()), LIMIT);
  hand.check("and brings the sound", true);
  await key("keyUp", "w", "KeyW", 87);
  await still(hand);
  await hand.keep("desk-walks");

  await click();
  await until("the mouse", holds, LIMIT);
  hand.check("a click gives it the mouse", true);
  const stands = await still(hand);
  for (let x = 400; x < 700; x += 30) await mouse("mouseMoved", x, 200);
  await until("another view, as it turns", async () => apart(stands, await fields(hand)) > MOVED, LIMIT);
  hand.check("which turns the camera", true);
  await still(hand);

  // (As at Escape, which a browser keeps for itself and a robot can't press that way.)
  await tab.evaluate("document.exitPointerLock(); 0");
  await until("a dark picture", async () => (await light(hand, ...all)) < day * 0.7, LIMIT);
  hand.check("it rests when the browser takes the mouse back", !(await holds()));
  await hand.keep("desk-rests");
  await click();
  await until("a light picture", async () => (await light(hand, ...all)) > day * 0.8, LIMIT);
  await until("the mouse again", holds, LIMIT);
  hand.check("a click goes on, and takes the mouse again", true);

  const before = await still(hand);
  await tab.evaluate("plug(); pads[0].axes[1] = -1; 0");
  await until("another view, as it walks by the pad", async () => apart(before, await fields(hand)) > MOVED, LIMIT);
  hand.check("a pad's left stick walks", true);
  await tab.evaluate("pads[0].axes[1] = 0; 0");
  const rests = await still(hand);
  await tab.evaluate("pads[0].axes[2] = 1; 0");
  await until("another view, as it turns by the pad", async () => apart(rests, await fields(hand)) > MOVED, LIMIT);
  hand.check("and its right one turns the camera", true);
  await tab.evaluate("pads[0].axes[2] = 0; 0");
  await still(hand);
  await hand.keep("desk-pad");
  // (Whoever had walked instead would never see the same picture by turning.) From where it was pressed, in small steps once it is near.
  let [x, off] = [400, 255];
  await until("the view from before, by the mouse", async () => {
    await mouse("mouseMoved", (x -= off < NEAR ? 5 : 20), 200);
    off = apart(rests, await still(hand));
    return off < BACK;
  }, LIMIT);
  hand.check(`which only turned it: the mouse brings the same view back (${off.toFixed(1)})`, true);
  hand.check(`nothing went wrong in the page: ${hand.faults.join("; ") || "nothing"}`, hand.faults.length === 0);
}
