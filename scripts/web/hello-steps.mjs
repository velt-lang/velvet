// web: apps/hello in a browser (app-test.mjs): it starts, counts by a press, its clock goes on, and what is wrong is said in a sentence.

import { until } from "./browser.mjs";

export default async function hello(hand) {
  await hand.tab.send("Emulation.setDeviceMetricsOverride", { width: 560, height: 340, deviceScaleFactor: 1, mobile: false });
  await hand.open();
  console.log(`first picture after ${await hand.started()} ms`);
  await hand.keep("hello");
  hand.check("the page has the app's title", await hand.tab.evaluate("document.title") === "hello");

  const count = [40, 90, 200, 60];
  const none = await hand.seen(...count);
  await hand.press(ADD, ROW);
  const one = await hand.other(none, ...count);
  hand.check("a press counts", one !== none);
  await hand.press(TAKE, ROW);
  hand.check("and another takes it back, to the very same picture", await hand.other(one, ...count) === none);
  await hand.keep("hello-pressed");

  const clock = [24, 230, 200, 40];
  await hand.other(await hand.seen(...clock), ...clock);
  hand.check("its clock goes on by itself", true);
  await hand.heard('button "Add one"');
  hand.check("a screen reader finds its text and buttons", (await hand.heard('text "0"')).includes('text "Hello from TSX"'));
  await hand.pressHeard("button", "Add one");
  await hand.heard('text "1"');
  hand.check("and presses one, by which it hears what became of it", true);
  // By the keyboard alone, from a button of the page's before the app to one behind it.
  await hand.tab.evaluate(`for (const where of ["prepend", "append"]) { const b = document.createElement("button"); b.textContent = where; b.style.cssText = "position: fixed; left: 0; bottom: 0"; document.body[where](b); }
    document.querySelector("button").focus(); 0`);
  const at = [];
  for (let i = 0; i < 3; i++) {
    for (const type of ["rawKeyDown", "keyUp"]) await hand.tab.send("Input.dispatchKeyEvent", { type, key: "Tab", code: "Tab", windowsVirtualKeyCode: 9 });
    if (i < 2) await hand.heard(`button "${["Take one", "Add one"][i]}" focused`);
    else at.push(await hand.tab.evaluate("document.activeElement.textContent"));
  }
  hand.check(`Tab goes through its buttons, which a reader hears, and out again: to "${at}"`, at[0] === "append");
  await hand.tab.evaluate(`document.querySelectorAll("button").forEach((b) => b.remove())`);
  hand.check(`no fault: ${hand.faults.join("; ") || "none"}`, hand.faults.length === 0);

  // A card that is behind: what it is given isn't done. (Before anything is given to it, gpu.mjs asks how soon a browser says so: at once, on a
  // clock that stands still from the question to the answer, as a slow answer would mean that nothing is held back.)
  await hand.open(`globalThis.behind = []; let [given, still] = [false, false]; const { submit } = GPUQueue.prototype;
    const now = performance.now.bind(performance); let last = 0; performance.now = () => (still ? last : (last = now()));
    GPUQueue.prototype.submit = function (all) { given ||= all.length > 0; if (given) submit.call(this, all); else still = true; };
    GPUQueue.prototype.onSubmittedWorkDone = async function () { if (given) await new Promise((go) => behind.push(go)); else setTimeout(() => (still = false)); };`);
  await hand.started();
  const pictures = async (n) => await until(`${n} pictures`, () => hand.tab.evaluate(`behind.length >= ${n}`), 30000);
  await pictures(2); // (its clock asks for the second)
  await hand.press(ADD, ROW);
  await hand.tab.evaluate("new Promise((go) => { let n = 0; const next = () => ++n > 90 ? go(n) : requestAnimationFrame(next); next(); })");
  hand.check("a card that is behind is given no third picture", await hand.tab.evaluate("behind.length") === 2);
  await hand.tab.evaluate("behind[0](); 0");
  await pictures(3);
  hand.check("and gets it once it is done with one", true);

  await hand.open("Object.defineProperty(Navigator.prototype, 'gpu', { get: () => undefined });");
  const without = await hand.says();
  hand.check(`without WebGPU the page says so: ${without}`, without.includes("draws with WebGPU, which this browser doesn't give"));
  // (Apple's browser comes with the system there, and a new version of it with a new system.)
  hand.check("  and what helps on an iPad", without.includes("iPad has it from version 26 of its system"));
  await hand.keep("hello-no-webgpu");
  await hand.open("const get = globalThis.fetch; globalThis.fetch = (what, ...more) => get(`${what}`.replace('program', 'nothing'), ...more);");
  const broken = await hand.says();
  hand.check(`and when it can't start: ${broken}`, broken.startsWith("This app couldn't start."));
  await hand.open("GPU.prototype.requestAdapter = async () => null; let all = 0; performance.now = () => (all += 20000);");
  const off = await hand.says();
  hand.check(`where the card is switched off it says that: ${off}`, off.includes("graphics or hardware acceleration is switched off"));

  // A card that goes while the app runs. (`later`: so many ms more on the page's clock, as nobody waits a minute here. `dead`: each new one goes before the
  // app has it. `slow`: they come, but not yet. `asked`: how often for one.)
  const watched = `globalThis.devices = []; globalThis.none = false; globalThis.dead = false; globalThis.slow = false; globalThis.later = 0; globalThis.asked = 0;
    const now = performance.now.bind(performance); performance.now = () => now() + later;
    const ask = GPUAdapter.prototype.requestDevice; GPUAdapter.prototype.requestDevice = async function (...all) {
      const one = await ask.apply(this, all); while (slow) await new Promise((go) => setTimeout(go, 20)); devices.push(one); if (dead) { one.destroy(); await one.lost; } return one; };
    const find = GPU.prototype.requestAdapter; GPU.prototype.requestAdapter = async function (...all) { asked += 1; return none ? null : find.apply(this, all); };`;
  const goes = (how = "") => hand.tab.evaluate(`later += 61000; ${how}; devices.at(-1).destroy(); 0`);
  const back = async (what) => {
    const before = await hand.seen(...count);
    await hand.press(ADD, ROW);
    await hand.other(before, ...count);
    hand.check(what, true);
  };
  await hand.open(watched);
  await hand.started();
  await goes();
  await until("another card", () => hand.tab.evaluate("devices.length === 2"), 30000);
  await back("the app goes on with another card after its own went away");
  await goes("dead = true; globalThis.from = [now(), asked]");
  await until("some that go at once", () => hand.tab.evaluate("devices.length >= 6"), 30000);
  const often = await hand.tab.evaluate("(asked - from[1]) / (now() - from[0]) * 1000");
  hand.check(`where each new one goes at once it asks no oftener than five times a second: ${often.toFixed(1)}`, often < 5.5);
  await hand.tab.evaluate("dead = false; 0");
  await back("and goes on with the first that stays");
  const had = await hand.tab.evaluate("devices.length");
  await goes("slow = true");
  await until("the end", () => hand.tab.evaluate("later += 61000; document.querySelector('#app').hidden"), 30000);
  const gone = await hand.says();
  hand.check(`where none comes for a minute the page says so: ${gone}`, gone.includes("went away and didn't come back"));
  await hand.tab.evaluate("slow = false; 0");
  await until("the one that comes too late", () => hand.tab.evaluate(`devices.length > ${had}`), 30000);
  hand.check("and lets go of one that comes after that", await hand.tab.evaluate("Promise.race([devices.at(-1).lost.then((l) => l.reason), new Promise((go) => setTimeout(() => go('kept'), 5000))])") === "destroyed");

  // Each new one goes as soon as the app has drawn with it: after the fourth no other is asked for.
  await hand.open(`${watched} globalThis.had = null; const { submit } = GPUQueue.prototype;
    GPUQueue.prototype.submit = function (all) { submit.call(this, all); const now = devices.at(-1); if (globalThis.falls && all.length > 0 && now.queue === this && had !== now) { had = now; now.destroy(); } };`);
  await hand.started();
  await hand.tab.evaluate("asked = 0; falls = true; 0");
  const fell = await hand.says();
  const [more, all] = await hand.tab.evaluate("new Promise((go) => setTimeout(() => go([asked, devices.length]), 1000))");
  hand.check(`where the fourth goes within a minute no fifth is asked for: ${more} more, ${all} in all; ${fell}`, more === 3 && all === 4 && fell.includes("went away"));

  await hand.open(watched);
  await hand.started();
  await goes("none = true");
  await until("the search for another", () => hand.tab.evaluate("asked >= 3"), 30000);
  await hand.tab.evaluate("requestAnimationFrame = () => { throw new Error('another fault'); }; 0");
  const other = await hand.says();
  hand.check(`another fault meanwhile isn't called that: ${other}`, other.startsWith("This app has stopped because of a fault."));
}

/** The middle of the buttons "Add one" and "Take one", in points. */
const [ADD, TAKE, ROW] = [470, 368, 119];
