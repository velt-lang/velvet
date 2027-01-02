// web: what a robot sees of a game's picture in a browser (lamplight-steps.mjs, lamplight-desk-steps.mjs; app-test.mjs paints each picture on a plain canvas).

import { until } from "./browser.mjs";

/** How light a part of the picture is, 0 to 255, in points. */
export async function light(hand, x, y, width, height) {
  return await hand.tab.evaluate(`(() => { const c = document.querySelector("#app"); const s = devicePixelRatio;
    const { data } = c.getContext("2d").getImageData(${x} * s, ${y} * s, ${width} * s, ${height} * s);
    let sum = 0; for (let i = 0; i < data.length; i += 4) sum += data[i] + data[i + 1] + data[i + 2];
    return sum / (data.length / 4 * 3); })()`);
}

/** How far two pictures' fields are apart on the average. */
export const apart = (a, b) => a.reduce((sum, v, i) => sum + Math.abs(v - b[i]), 0) / a.length;
/** Less than this where nothing moves. */
const STILL = 0.6;

/** For a page of this size in points; `limit`: ms for each wait. */
export function looking(wide, high, limit) {
  /** A part of the picture in 24 by 12 fields, how light each is: what is only a lamp that flickers changes little in it. */
  async function fields(hand, x = 0, y = 0, width = wide, height = high) {
    return await hand.tab.evaluate(`(() => { const s = devicePixelRatio; const small = new OffscreenCanvas(24, 12).getContext("2d");
      small.imageSmoothingQuality = "high";
      small.drawImage(document.querySelector("#app"), ${x} * s, ${y} * s, ${width} * s, ${height} * s, 0, 0, 24, 12);
      const { data } = small.getImageData(0, 0, 24, 12); const all = [];
      for (let i = 0; i < data.length; i += 4) all.push((data[i] + data[i + 1] + data[i + 2]) / 3);
      return all; })()`);
  }
  /** Waits until one picture is as the one before it: a robot that walks takes the camera along. (Something flickers in each: the same one is no new one.) */
  async function still(hand) {
    const all = [0, 0, wide, high];
    let [was, before] = [await hand.seen(...all), await fields(hand)];
    await until("a picture that stands still", async () => {
      was = await hand.other(was, ...all);
      const now = await fields(hand);
      const rests = apart(before, now) < STILL;
      before = now;
      return rests;
    }, limit);
    return before;
  }
  return { fields, still };
}
