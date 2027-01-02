// castle-light: the page where there is no graphics card, or none any more: plain words and no buttons over them where the browser has no WebGPU or it is
// switched off, and where the card goes while the castle is there, the castle comes back by itself. For scripts/web/app-test.mjs, by hand:
//   node scripts/web/app-test.mjs <the page's folder> apps/castle-light/tools/lost-steps.mjs [folder for the pictures]

import assert from "node:assert/strict";
import { until } from "../../../scripts/web/browser.mjs";

const LIMIT = 90000;

/** What the browser is made to answer, and what the page then says. */
const WITHOUT = [
  ["no WebGPU", "Object.defineProperty(Navigator.prototype, 'gpu', { get: () => undefined });", /draws with WebGPU, which this browser doesn't give it.*Try a new version/],
  ["switched off", "GPU.prototype.requestAdapter = async () => null;", /graphics or hardware acceleration is switched off/],
  ["no device", "GPUAdapter.prototype.requestDevice = async () => { throw new Error('off'); };", /graphics or hardware acceleration is switched off/],
];

/** Keeps the page's devices, so that one can be taken away, and counts the pictures given to each: the passes that draw. */
const WATCHED = `globalThis.devices = []; globalThis.pictures = new Map();
  const ask = GPUAdapter.prototype.requestDevice;
  GPUAdapter.prototype.requestDevice = async function (...a) { const d = await ask.apply(this, a); devices.push(d); return d; };
  const submit = GPUQueue.prototype.submit;
  GPUQueue.prototype.submit = function (...a) { pictures.set(this, (pictures.get(this) ?? 0) + 1); return submit.apply(this, a); };`;

export default async function (hand) {
  const { tab } = hand;
  // (Small, as the card of such a browser is the processor.)
  await tab.send("Emulation.setDeviceMetricsOverride", { width: 480, height: 270, deviceScaleFactor: 1, mobile: false });
  const says = () => tab.evaluate(`document.querySelector("#says").hidden ? "" : document.querySelector("#says").textContent`);
  const buttons = () => tab.evaluate(`[...document.querySelectorAll("button")].filter((b) => b.getClientRects().length).length`);

  for (const [name, code, words] of WITHOUT) {
    await hand.open(code);
    await until(`${name}: the page says so`, async () => words.test(await says()), LIMIT);
    assert.equal(await buttons(), 0, `${name}: no buttons over the words`);
    hand.check(`${name}: plain words, and no buttons over them`, true);
    await hand.keep(name.replace(" ", "-"));
  }

  // (The first thing that is ever given to the card is the last: nothing of the castle is made yet.)
  await hand.open(`${WATCHED}
    const first = GPUQueue.prototype.submit;
    GPUQueue.prototype.submit = function (...a) { if (devices[0]?.queue === this) devices[0].destroy(); return first.apply(this, a); };`);
  await until("the castle by the second device", async () => (await hand.look(0, 0, 0, 0)).colours > 100, LIMIT);
  assert.equal(await says(), "", "the page doesn't say that it has stopped");
  hand.check("the castle comes where the card goes right at the start", true);

  await hand.open(WATCHED);
  // (The very first picture is black: its programs for the card are still being made.)
  await until("the castle", async () => (await hand.look(0, 0, 0, 0)).colours > 100, LIMIT);
  await until("the buttons are there with the castle", async () => (await buttons()) === 3, LIMIT);
  const drawn = (k) => tab.evaluate(`pictures.get(devices[${k}]?.queue) ?? 0`);
  for (const k of [0, 1]) {
    await until(`pictures by device ${k}`, async () => (await drawn(k)) > 20, LIMIT);
    await tab.evaluate(`devices[${k}].destroy(); 0`);
  }
  await until("pictures by the third device", async () => (await drawn(2)) > 20, LIMIT);
  await until("the castle again", async () => (await hand.look(0, 0, 0, 0)).colours > 100, LIMIT);
  assert.equal(await says(), "", "the page doesn't say that it has stopped");
  assert.equal(await buttons(), 3);
  assert.equal(await tab.evaluate("devices.length"), 3, "one new device for each that went");
  hand.check("the castle comes back after its card went, twice", true);
  await hand.keep("back");
  hand.check(`no fault: ${hand.faults.join("; ").slice(0, 300) || "none"}`, hand.faults.length === 0);
}
