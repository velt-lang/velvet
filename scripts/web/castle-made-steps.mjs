// web: castle as a page in Chromium, as castle-page-steps.mjs: all that the card needs is made and used in the first pictures, and nothing of it later: not when a
// ball is thrown, lands and raises dust, and not when one comes near to the grass. Else one would see that picture wait.
import { until } from "./browser.mjs";

const [W, H, LIMIT] = [640, 360, Number(process.env.LIMIT ?? 60) * 1000];

export default async function made(hand) {
  const { tab } = hand;
  await tab.send("Emulation.setDeviceMetricsOverride", { width: W, height: H, deviceScaleFactor: 1, mobile: false });
  // Each program that is built, and each when it is used for the first time: a card often does the work only then. And how many pictures there were.
  await hand.open(`globalThis.made = []; globalThis.pictures = 0; globalThis.moved = 0; const Ordinary = Worker;
    globalThis.Worker = class extends Ordinary { constructor(...all) { super(...all); this.addEventListener("message", ({ data }) => { moved = Math.max(moved, data.awake ?? 0); }); } };
    const used = new Set();
    for (const name of ["createShaderModule", "createComputePipeline", "createRenderPipeline", "createComputePipelineAsync", "createRenderPipelineAsync"]) {
      const make = GPUDevice.prototype[name];
      GPUDevice.prototype[name] = function (d) { made.push("made " + d.label); return make.call(this, d); };
    }
    for (const Pass of [GPUComputePassEncoder, GPURenderPassEncoder]) {
      const set = Pass.prototype.setPipeline;
      Pass.prototype.setPipeline = function (p) {
        if (!used.has(p)) made.push("used " + p.label);
        used.add(p);
        if (p.label === "shown") pictures += 1;
        return set.call(this, p);
      };
    }`);
  const pictures = () => tab.evaluate("pictures");
  const after = async (count, what) => {
    const from = await pictures();
    await until(what, async () => (await pictures()) >= from + count, LIMIT);
  };
  // (One quality for all of it: with another size some things are others.)
  for (let n = 0; n < 2; n++) await tab.evaluate("document.querySelectorAll('button')[2].click()");
  await until("the first pictures", async () => (await pictures()) >= 4, LIMIT);
  const begun = await tab.evaluate("made.length");
  hand.check(`all is made at the start: ${begun} things`, begun > 40);
  const later = async (what) => {
    const all = await tab.evaluate(`made.slice(${begun})`);
    hand.check(`nothing is made ${what}: ${all.join(", ") || "none"}`, all.length === 0);
  };
  await hand.press(W * 0.66, H * 0.385);
  await until("stones that fall", async () => (await tab.evaluate("globalThis.moved ?? 0")) > 100, LIMIT);
  await after(4, "the fall and its dust");
  await later("when a ball comes and raises dust");
  await hand.keep("made-dust");
  await hand.wheel(W * 0.35, H * 0.8, -1400);
  await after(4, "the grass from near");
  await later("when one comes near");
  await hand.keep("made-near");
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
