// web: apps/valley in a browser, its round of disc golf played from the first mat to the last basket by a mouse (app-test.mjs). The moves are those of
// apps/valley/tests/golf_player.velt, and the window's title says how each throw ends: as in the tests on the desktop, or the page plays another game.

import { readFileSync } from "node:fs";
import { until } from "./browser.mjs";

// In points; drawn with half as many pixels each way, as a card in software takes its time for each.
const [WIDTH, HEIGHT] = [480, 300];
const LIMIT = Number(process.env.LIMIT ?? 600) * 1000;
const PLAYER = new URL("../../apps/valley/tests/golf_player.velt", import.meta.url);
const ENDS = [["Shore", 3], ["Cabin", 3], ["Home", 4]];

/** The same table as the tests read: a list for each hole, and in it each throw. */
function round() {
  const text = readFileSync(PLAYER, "utf8");
  const table = text.slice(text.indexOf("= [", text.indexOf("export const ROUND")) + 2, text.lastIndexOf("];") + 1);
  return new Function(`return ${table}`)();
}

/** Where the driver is seen low in the middle of the picture, in points: the middle of all that has its pink. Null: nowhere. (The card has a dot of
 * the same pink, at its left end.) */
const DISC = `(() => { const c = document.querySelector("#app"); const s = devicePixelRatio; const [left, top] = [c.width >> 2, c.height >> 1];
  const wide = c.width >> 1;
  const { data } = c.getContext("2d").getImageData(left, top, wide, c.height - top); let [n, x, y] = [0, 0, 0];
  for (let i = 0; i < data.length; i += 4) if (data[i] > 190 && data[i + 1] < 110 && data[i + 2] > 80) {
    n++; x += left + ((i / 4) % wide); y += top + Math.floor(i / 4 / wide); }
  return n < 20 ? null : [x / n / s, y / n / s]; })()`;

/** $LATE=1: only the first throw, by who opens the page behind another one and comes to it with a click. */
const LATE = process.env.LATE === "1";
const AWAY = `{ let away = true; const has = document.hasFocus.bind(document); document.hasFocus = () => !away && has();
  addEventListener("pointerdown", () => { if (away) { away = false; document.activeElement.dispatchEvent(new FocusEvent("focusin", { bubbles: true })); } }, true); }`;

export default async function valley(hand) {
  const { tab } = hand;
  const title = () => tab.evaluate("document.title");
  /** As `until`, and over at once when the page has a fault: its title says nothing more then. */
  const wait = async (what, ask) => {
    const got = await until(what, async () => (hand.faults.length > 0 ? { fault: hand.faults.join("; ") } : await ask()), LIMIT);
    if (got.fault) throw new Error(`waiting for ${what}: ${got.fault}`);
    return got;
  };
  const says = (what, has) => wait(what, async () => {
    const now = await title();
    return has(now) && now;
  });
  const key = async (key, code) => {
    await tab.send("Input.dispatchKeyEvent", { type: "keyDown", key, code });
    await tab.send("Input.dispatchKeyEvent", { type: "keyUp", key, code });
  };
  let at = [WIDTH / 2, HEIGHT / 2];
  const mouse = (type, button = "none", buttons = 0) =>
    tab.send("Input.dispatchMouseEvent", { type, x: at[0], y: at[1], button, buttons, clickCount: type === "mouseMoved" ? 0 : 1 });
  /** From where nobody counts it: the pointer leaves, and comes back elsewhere. */
  const begin = async (x, y) => {
    await tab.evaluate(`document.querySelector("#app").dispatchEvent(new PointerEvent("pointerleave", { pointerType: "mouse" }))`);
    at = [x, y];
    await mouse("mouseMoved");
  };
  const by = async (x, y, buttons = 0) => {
    at = [at[0] + x, at[1] + y];
    await mouse("mouseMoved", buttons === 1 ? "left" : buttons === 2 ? "right" : "none", buttons);
  };
  await tab.send("Emulation.setDeviceMetricsOverride", { width: WIDTH, height: HEIGHT, deviceScaleFactor: 0.5, mobile: false });
  // (Without the lock of the pointer, which a browser may refuse at any time: the free one has to do. A held one counts every movement, also those to
  // where the next begins.)
  await hand.open(`Element.prototype.requestPointerLock = () => Promise.reject(new Error('refused')); ${LATE ? AWAY : ""}`);
  console.log(`first picture after ${await hand.started()} ms`);
  const all = round();
  hand.check("the table of throws has three holes", all.length === 3);
  // (It loads behind a curtain, and hears no key meanwhile: each press that changes nothing is done again.)
  await wait("the game", async () => {
    await key("p", "KeyP");
    for (let waits = 0; waits < 20; waits++) {
      if (hand.faults.length > 0) return false;
      if ((await title()).includes("Shore")) return true;
      await new Promise((done) => setTimeout(done, 1000));
    }
    return false;
  });
  if (LATE) {
    // (Until the game has given up greeting: a second of its pictures, however long they take.)
    await tab.evaluate("new Promise((go) => { let n = 0; const next = () => ++n > 90 ? go(n) : requestAnimationFrame(next); next(); })");
    await begin(WIDTH / 2, HEIGHT / 2);
    await mouse("mousePressed", "left", 1);
    await mouse("mouseReleased", "left");
  }
  // ($FINGERS=only: without the round, which takes long on a card in software.)
  for (const [i, throws] of process.env.FINGERS === "only" ? [] : all.entries()) {
    const [name, par] = ENDS[i];
    for (const [n, s] of throws.entries()) {
      await says(`${name}'s throw ${n + 1}`, (now) => now.includes(`${name}: throw ${n + 1}, `));
      await begin(s.x > 0 ? 20 : WIDTH - 20, s.y > 0 ? 20 : HEIGHT - 20);
      await key(`${s.disc + 1}`, `Digit${s.disc + 1}`);
      await by(s.x, s.y);
      if (s.tilt !== 0) {
        await begin(s.tilt > 0 ? 20 : WIDTH - 20, HEIGHT / 2);
        await mouse("mousePressed", "right", 2);
        await by(s.tilt, 0, 2);
        await mouse("mouseReleased", "right");
      }
      await begin(WIDTH / 2, 20);
      if (n === 0) await hand.keep(`valley-${i + 1}-tee`);
      await mouse("mousePressed", "left", 1);
      await by(0, s.pull, 1);
      await mouse("mouseReleased", "left");
      const last = n === throws.length - 1;
      const end = await says(`the end of ${name}'s throw ${n + 1}`, (now) => /lies|in after|out of bounds/.test(now));
      hand.check(`${end}`, last ? end.includes(`${name}: in after ${n + 1}, par ${par}`) : end.includes(`throw ${n + 1} lies`));
      if (last) await hand.keep(`valley-${i + 1}-card`);
      if (process.exitCode || LATE) return;
      if (!last || i < all.length - 1) await key("Enter", "Enter");
    }
  }
  // Another round, by finger: a tap beside the disc shows that there are fingers, and the view goes down; then the disc is pulled back and let go.
  if (process.env.FINGERS !== "only") await key("Enter", "Enter");
  await says("the first tee again", (now) => now.includes("Shore: throw 1, "));
  const finger = (type, x, y) => tab.send("Input.dispatchTouchEvent", { type, touchPoints: type === "touchEnd" ? [] : [{ x, y, id: 1 }] });
  await tab.send("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
  await finger("touchStart", 60, 200);
  await finger("touchEnd");
  // (The view is still on its way from the last basket: a finger that comes down before the disc is there turns the aim.)
  let last = null;
  const disc = await wait("the disc before the finger", async () => {
    const was = last;
    last = await tab.evaluate(DISC);
    return was !== null && last !== null && Math.hypot(last[0] - was[0], last[1] - was[1]) < 2 && last;
  });
  await hand.keep("valley-finger");
  await finger("touchStart", ...disc);
  for (let down = 10; down <= 60; down += 10) await finger("touchMove", disc[0], disc[1] + down);
  hand.check("nothing flies while the finger is down", (await title()).includes("throw 1, "));
  await finger("touchEnd");
  const flies = await says("a throw by finger", (now) => now.includes("throw 1 in the air") || now.includes("throw 1 lies"));
  hand.check(`by finger: ${flies}`, true);
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);
}
